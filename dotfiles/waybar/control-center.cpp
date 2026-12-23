// Standalone GTK layer-shell popup, launched on demand by Waybar.
#include "status-panel.hpp"

namespace {

void activate(GtkApplication* app) {
    auto panel = make_panel(app, "waybar-control-center", "System Status", 72);
    if (!panel) return;

    g_autoptr(GError) error = nullptr;
    g_autofree char* script = g_build_filename(g_get_home_dir(), ".config", "waybar", "scripts", "control-center.sh", nullptr);
    char snapshot_arg[] = "snapshot";
    char* command[] = {script, snapshot_arg, nullptr};
    g_autofree char* output = nullptr;
    int status;
    g_auto(GStrv) values = nullptr;
    if (g_spawn_sync(nullptr, command, nullptr, G_SPAWN_DEFAULT, nullptr, nullptr, &output, nullptr, &status, &error) &&
        g_spawn_check_wait_status(status, &error)) {
        values = g_strsplit(output, "\n", -1);
    }
    if (error) g_printerr("Control Center: %s\n", error->message);
    // Five display values, plus the empty field after the trailing newline.
    auto snapshot = values && g_strv_length(values) == 6;

    auto value = [&](gsize i) { return snapshot && *values[i] ? values[i] : "Unavailable"; };
    auto metrics = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    add_metric(metrics, "CPU usage", value(0));
    add_metric(metrics, "Memory", value(1));
    add_metric(metrics, "Swap", value(2));
    add_metric(metrics, "Home disk", value(3));
    add_metric(metrics, "CPU temperature", value(4));
    gtk_container_add(GTK_CONTAINER(panel), metrics);

    show_panel(panel);
}

} // namespace

int main(int argc, char** argv) {
    g_autoptr(GtkApplication) app = gtk_application_new("io.github.peakyet.WaybarControlCenter", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), nullptr);
    return g_application_run(G_APPLICATION(app), argc, argv);
}
