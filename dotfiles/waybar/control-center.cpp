// Standalone GTK layer-shell popup, launched on demand by Waybar.
#include "status-panel.hpp"

namespace {

void activate(GtkApplication* app) {
    auto panel = make_panel(app, "waybar-control-center", "System Status", 72);
    if (!panel) return;

    g_autoptr(GError) error = nullptr;
    g_autofree char* script = g_build_filename(g_get_home_dir(), ".config", "waybar", "scripts", "control-center.sh", nullptr);
    char* command[] = {script, nullptr};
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
    auto grid = gtk_grid_new();
    gtk_grid_set_column_homogeneous(GTK_GRID(grid), true);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    auto attach = [&](int column, int row, int width, const char* title, const char* text) {
        auto card = metric_card(title, text);
        if (row == 0) gtk_style_context_add_class(gtk_widget_get_style_context(card), "highlight");
        gtk_widget_set_hexpand(card, true);
        gtk_grid_attach(GTK_GRID(grid), card, column, row, width, 1);
    };
    attach(0, 0, 1, "CPU usage", value(0));
    attach(1, 0, 1, "CPU temperature", value(4));
    attach(0, 1, 1, "Memory", value(1));
    attach(1, 1, 1, "Swap", value(2));
    attach(0, 2, 2, "Home disk", value(3));
    gtk_container_add(GTK_CONTAINER(panel), grid);

    show_panel(panel);
}

} // namespace

int main(int argc, char** argv) {
    g_autoptr(GtkApplication) app = gtk_application_new("io.github.peakyet.WaybarControlCenter", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), nullptr);
    return g_application_run(G_APPLICATION(app), argc, argv);
}
