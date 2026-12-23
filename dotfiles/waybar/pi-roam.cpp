// On-demand server controls. Dismissing the panel never interrupts an action.
#include "status-panel.hpp"
#include "pi-roam-monitor.hpp"

namespace {
int change(bool start) {
    int fd = open_lock(O_RDWR);
    if (fd < 0 || flock(fd, LOCK_EX | LOCK_NB)) return 1;
    // Hold the lock until process exit. Never reverse an already completed action.
    if (pwrite(fd, start ? "start" : "stop ", 5, 0) != 5) return 1;
    if (query().state != (start ? State::Stopped : State::Running)) return 1;
    // The supervisor must outlive waybar.service. Suppress private sign-in links.
    auto quiet = GSubprocessFlags(G_SUBPROCESS_FLAGS_STDOUT_SILENCE | G_SUBPROCESS_FLAGS_STDERR_SILENCE);
    g_autoptr(GSubprocess) child = start
        ? g_subprocess_new(quiet, nullptr, "systemd-run", "--user", "--scope", "--quiet", "pi-roam", "start", nullptr)
        : g_subprocess_new(quiet, nullptr, "pi-roam", "stop", nullptr);
    if (child && g_subprocess_wait_check(child, nullptr, nullptr)) return 0;
    g_spawn_command_line_async(start ? "notify-send 'Pi Roam' 'Could not start the server'"
                                    : "notify-send 'Pi Roam' 'Could not stop the server'", nullptr);
    return 1;
}

string local_time(const string& iso) {
    g_autoptr(GDateTime) date = g_date_time_new_from_iso8601(iso.c_str(), nullptr);
    if (!date) return "—";
    g_autoptr(GDateTime) local = g_date_time_to_local(date);
    g_autofree char* text = g_date_time_format(local, "%b %d, %H:%M:%S");
    return text;
}

struct Panel {
    GCancellable* cancel = g_cancellable_new();
    ~Panel() { g_object_unref(cancel); }
    GtkWidget *indicator, *toggle, *port, *pid, *version, *started, *note;
    gulong handler;
    bool closed = false;

    void render(const Status& s) {
        auto view = look(s.state);
        g_autofree char* markup = g_strdup_printf("<span foreground='%s'>●</span>  %s", view.colour, view.title);
        gtk_label_set_markup(GTK_LABEL(indicator), markup);
        gtk_label_set_text(GTK_LABEL(note), view.note);
        gtk_label_set_text(GTK_LABEL(port), s.port.c_str());
        gtk_label_set_text(GTK_LABEL(pid), s.pid.c_str());
        gtk_label_set_text(GTK_LABEL(version), s.version.c_str());
        gtk_label_set_text(GTK_LABEL(started), local_time(s.started).c_str());
        bool enabled = s.state == State::Running || s.state == State::Stopped;
        gtk_widget_set_sensitive(toggle, enabled);
        if (enabled) {
            g_signal_handler_block(toggle, handler);
            gtk_switch_set_state(GTK_SWITCH(toggle), s.state == State::Running);
            gtk_switch_set_active(GTK_SWITCH(toggle), s.state == State::Running);
            g_signal_handler_unblock(toggle, handler);
        }
    }
};

gboolean request(GtkSwitch*, gboolean start, Panel* ui) {
    g_autoptr(GSubprocess) child = g_subprocess_new(G_SUBPROCESS_FLAGS_NONE, nullptr,
                                                    "/proc/self/exe", start ? "start" : "stop", nullptr);
    ui->render({child ? (start ? State::Starting : State::Stopping) : State::Unknown});
    return true;
}

// Keep CLI calls off the GTK thread. A pending update owns a reference to
// the box, and only touches its children while the popup is still open.
struct Update {
    GtkWidget* box;
    Status status;
};

void observe(GTask* task, gpointer source, gpointer, GCancellable* cancel) {
    auto box = GTK_WIDGET(source);
    int fd = g_cancellable_get_fd(cancel);
    Monitor monitor;
    while (!g_cancellable_is_cancelled(cancel)) {
        auto status = monitor.sample();
        auto update = new Update{box, status};
        g_object_ref(box);
        g_idle_add(+[](gpointer data) -> gboolean {
            auto update = static_cast<Update*>(data);
            auto ui = static_cast<Panel*>(g_object_get_data(G_OBJECT(update->box), "panel"));
            if (!ui->closed) ui->render(update->status);
            g_object_unref(update->box);
            delete update;
            return G_SOURCE_REMOVE;
        }, update);
        if (fd < 0 || !monitor.wait(status.state, fd)) break;
    }
    if (fd >= 0) g_cancellable_release_fd(cancel);
    g_task_return_boolean(task, true);
}

void activate(GtkApplication* app) {
    g_autofree char* icon = g_build_filename(g_get_home_dir(), ".config", "waybar", "icons", "pi-roam.svg", nullptr);
    auto box = make_panel(app, "pi-roam-panel", "Pi Roam", 290, icon);
    if (!box) return;
    auto& ui = *new Panel{};
    g_object_set_data_full(G_OBJECT(box), "panel", &ui, [](gpointer p) { delete static_cast<Panel*>(p); });
    auto row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_style_context_add_class(gtk_widget_get_style_context(row), "metric");
    ui.indicator = label("Checking…", "key");
    gtk_container_add(GTK_CONTAINER(row), ui.indicator);
    ui.toggle = gtk_switch_new();
    gtk_widget_set_sensitive(ui.toggle, false);
    gtk_widget_set_valign(ui.toggle, GTK_ALIGN_CENTER);
    atk_object_set_name(gtk_widget_get_accessible(ui.toggle), "Pi Roam server");
    ui.handler = g_signal_connect(ui.toggle, "state-set", G_CALLBACK(request), &ui);
    gtk_box_pack_end(GTK_BOX(row), ui.toggle, false, false, 0);
    gtk_container_add(GTK_CONTAINER(box), row);
    ui.port = add_metric(box, "Port", "—");
    ui.pid = add_metric(box, "Process ID", "—");
    ui.version = add_metric(box, "Version", "—");
    ui.started = add_metric(box, "Started", "—");
    ui.note = label("", "value");
    gtk_container_add(GTK_CONTAINER(box), ui.note);
    g_signal_connect(box, "destroy", G_CALLBACK(+[](GtkWidget*, Panel* ui) {
        ui->closed = true;
        g_cancellable_cancel(ui->cancel);
    }), &ui);
    show_panel(box);
    g_autoptr(GTask) task = g_task_new(box, ui.cancel, nullptr, nullptr);
    g_task_run_in_thread(task, observe);
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    string mode = argv[1];
    if (mode == "start" || mode == "stop") return change(mode == "start");
    if (mode != "panel") return 2;
    g_autoptr(GtkApplication) app = gtk_application_new("io.github.peakyet.WaybarPiRoam", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), nullptr);
    return g_application_run(G_APPLICATION(app), 1, argv);
}
