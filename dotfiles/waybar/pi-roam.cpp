// On-demand server controls. Dismissing the panel never interrupts an action.
#include "status-panel.hpp"
#include "pi-roam-monitor.hpp"

namespace {
int failure(const char* message) {
    g_autoptr(GSubprocess) notification = g_subprocess_new(G_SUBPROCESS_FLAGS_NONE, nullptr,
        "notify-send", "Pi Roam", message, nullptr);
    return 1;
}

int change(bool start) {
    int fd = open_lock(O_RDWR);
    if (fd < 0 || flock(fd, LOCK_EX | LOCK_NB)) return failure("Could not acquire the server control lock.");
    // Hold the lock until process exit. Never reverse an already completed action.
    if (pwrite(fd, start ? "start" : "stop ", 5, 0) != 5) return failure("Could not record the server action.");
    auto current = query().state;
    if (current == State::Unknown) return failure("Could not verify the server status.");
    if (current == (start ? State::Running : State::Stopped)) return 0;
    // The supervisor must outlive waybar.service. Suppress private sign-in links.
    auto quiet = GSubprocessFlags(G_SUBPROCESS_FLAGS_STDOUT_SILENCE | G_SUBPROCESS_FLAGS_STDERR_SILENCE);
    g_autoptr(GSubprocess) child = start
        ? g_subprocess_new(quiet, nullptr, "timeout", "-k", "2", "20", "systemd-run", "--user", "--scope", "--quiet", "pi-roam", "start", nullptr)
        : g_subprocess_new(quiet, nullptr, "timeout", "-k", "2", "20", "pi-roam", "stop", nullptr);
    if (child && g_subprocess_wait_check(child, nullptr, nullptr)) return 0;
    if (child && g_subprocess_get_if_exited(child) && g_subprocess_get_exit_status(child) == 124)
        return failure("Server action timed out. Check the current status before retrying.");
    return failure(start ? "Could not start the server." : "Could not stop the server.");
}

string uptime(gint64 minutes) {
    if (minutes < 1) return "Less than a minute";
    if (minutes < 60) return std::to_string(minutes) + " min";
    auto hours = minutes / 60;
    if (hours < 24) return std::to_string(hours) + " h " + std::to_string(minutes % 60) + " min";
    return std::to_string(hours / 24) + " d " + std::to_string(hours % 24) + " h";
}

struct Panel {
    GCancellable* cancel = g_cancellable_new();
    ~Panel() { g_object_unref(cancel); }
    GtkWidget *indicator, *toggle, *details, *port, *pid, *version, *started, *note;
    guint timer = 0;
    gint64 since = 0;
    gulong handler;
    bool closed = false;

    void update_uptime() {
        auto minutes = (g_get_real_time() / G_USEC_PER_SEC - since) / 60;
        gtk_label_set_text(GTK_LABEL(started), uptime(minutes).c_str());
    }

    void render(const Status& s) {
        auto view = look(s.state);
        g_autofree char* markup = g_strdup_printf("<span foreground='%s'>●</span>  %s", view.colour, view.title);
        gtk_label_set_markup(GTK_LABEL(indicator), markup);
        gtk_label_set_text(GTK_LABEL(note), view.note);
        gtk_label_set_text(GTK_LABEL(port), s.port.c_str());
        gtk_label_set_text(GTK_LABEL(pid), s.pid.c_str());
        gtk_label_set_text(GTK_LABEL(version), s.version.c_str());
        gtk_widget_set_visible(details, s.state == State::Running);
        if (timer) g_source_remove(timer);
        timer = 0;
        g_autoptr(GDateTime) date = g_date_time_new_from_iso8601(s.started.c_str(), nullptr);
        if (date) {
            g_autoptr(GDateTime) local = g_date_time_to_local(date);
            g_autofree char* text = g_date_time_format(local, "Started %b %d, %Y at %H:%M:%S %Z");
            gtk_widget_set_tooltip_text(started, text);
            since = g_date_time_to_unix(date);
            update_uptime();
            timer = g_timeout_add_seconds(60, +[](gpointer p) -> gboolean {
                static_cast<Panel*>(p)->update_uptime();
                return G_SOURCE_CONTINUE;
            }, this);
        } else {
            gtk_label_set_text(GTK_LABEL(started), "—");
            gtk_widget_set_tooltip_text(started, nullptr);
        }
        bool enabled = s.state == State::Running || s.state == State::Stopped;
        gtk_widget_set_sensitive(toggle, enabled);
        bool on = s.state == State::Running || s.state == State::Starting;
        g_signal_handler_block(toggle, handler);
        gtk_switch_set_state(GTK_SWITCH(toggle), on);
        gtk_switch_set_active(GTK_SWITCH(toggle), on);
        g_signal_handler_unblock(toggle, handler);
    }
};

gboolean request(GtkSwitch* toggle, gboolean start, Panel* ui) {
    // Only the observer commits a change. If the helper cannot even open the
    // lock there is no event, so leave the previous state usable.
    g_signal_handler_block(toggle, ui->handler);
    gtk_switch_set_active(toggle, !start);
    g_signal_handler_unblock(toggle, ui->handler);
    g_autoptr(GSubprocess) child = g_subprocess_new(G_SUBPROCESS_FLAGS_NONE, nullptr,
                                                    "/proc/self/exe", start ? "start" : "stop", nullptr);
    if (!child) failure("Could not launch the server control.");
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
    auto post = [box](const Status& status) {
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
    };

    Snapshot snapshot(O_RDONLY);
    int changes = inotify_init1(IN_CLOEXEC | IN_NONBLOCK);
    if (fd >= 0 && snapshot.fd >= 0 && inotify_add_watch(changes, snapshot.path.c_str(), IN_MODIFY | IN_CLOSE_WRITE) >= 0) {
        Status s;
        pollfd fds[] = {{changes, POLLIN, 0}, {fd, POLLIN, 0}};
        while (snapshot.read_live(s)) {
            post(s);
            char events[4096];
            if (poll(fds, 2, -1) < 0 || fds[1].revents || read(changes, events, sizeof events) <= 0) break;
        }
    }
    if (changes >= 0) close(changes);
    // Standalone launch or watcher exit: monitor directly until dismissal.
    if (!g_cancellable_is_cancelled(cancel)) {
        Monitor monitor;
        do {
            auto status = monitor.sample();
            post(status);
            if (fd < 0 || !monitor.wait(status.state, fd)) break;
        } while (!g_cancellable_is_cancelled(cancel));
    }
    if (fd >= 0) g_cancellable_release_fd(cancel);
    g_task_return_boolean(task, true);
}

struct Anchor {
    int center, width;
};

void activate(GtkApplication* app, Anchor* anchor) {
    g_autofree char* icon = g_build_filename(g_get_home_dir(), ".config", "waybar", "icons", "pi-roam.svg", nullptr);
    auto box = make_panel(app, "pi-roam-panel", "Pi Roam", 0, icon);
    if (!box) return;
    gtk_style_context_add_class(gtk_widget_get_style_context(box), "roam");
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
    ui.details = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_style_context_add_class(gtk_widget_get_style_context(ui.details), "details");
    gtk_container_add(GTK_CONTAINER(box), ui.details);
    ui.port = add_metric(ui.details, "Port", "—");
    ui.started = add_metric(ui.details, "Uptime", "—");
    ui.version = add_metric(ui.details, "Version", "—");
    ui.pid = add_metric(ui.details, "Process ID", "—");
    gtk_widget_show_all(ui.details);
    gtk_widget_set_no_show_all(ui.details, true);
    gtk_widget_hide(ui.details);
    ui.note = label("", "note");
    gtk_container_add(GTK_CONTAINER(box), ui.note);
    g_signal_connect(box, "destroy", G_CALLBACK(+[](GtkWidget*, Panel* ui) {
        ui->closed = true;
        if (ui->timer) g_source_remove(ui->timer);
        g_cancellable_cancel(ui->cancel);
    }), &ui);
    if (anchor->width > 0) {
        gtk_widget_show_all(box);
        int width;
        gtk_widget_get_preferred_width(box, nullptr, &width);
        int right = CLAMP(anchor->width - anchor->center - width / 2, 0, MAX(0, anchor->width - width));
        gtk_layer_set_margin(GTK_WINDOW(gtk_widget_get_toplevel(box)), GTK_LAYER_SHELL_EDGE_RIGHT, right);
    }
    show_panel(box);
    g_autoptr(GTask) task = g_task_new(box, ui.cancel, nullptr, nullptr);
    g_task_run_in_thread(task, observe);
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2 && argc != 4) return 2;
    string mode = argv[1];
    if (argc == 2 && (mode == "start" || mode == "stop")) return change(mode == "start");
    if (mode != "panel") return 2;
    Anchor anchor{};
    if (argc == 4) {
        anchor = {atoi(argv[2]), atoi(argv[3])};
        if (anchor.center < 0 || anchor.center > anchor.width) return 2;
    }
    g_autoptr(GtkApplication) app = gtk_application_new("io.github.peakyet.WaybarPiRoam", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), &anchor);
    return g_application_run(G_APPLICATION(app), 1, argv);
}
