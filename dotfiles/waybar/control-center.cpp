// Standalone GTK layer-shell popup, launched on demand by Waybar.
#include "status-panel.hpp"

#include <string>
#include <vector>

namespace {

struct GpuStatus {
    std::string label;
    std::string model;
    std::string usage;
    std::string temperature;
    std::string memory;
    std::string state;
};

void add_style(GtkWidget* widget, const char* name) {
    gtk_style_context_add_class(gtk_widget_get_style_context(widget), name);
}

GtkWidget* gpu_metric(const char* title, const std::string& value) {
    auto column = gtk_box_new(GTK_ORIENTATION_VERTICAL, 1);
    add_style(column, "gpu-metric");
    auto key = label(title, "key");
    gtk_label_set_xalign(GTK_LABEL(key), 0);
    auto field = label(value.empty() ? "Unavailable" : value.c_str(), "value");
    gtk_label_set_xalign(GTK_LABEL(field), 0);
    gtk_label_set_ellipsize(GTK_LABEL(field), PANGO_ELLIPSIZE_END);
    gtk_container_add(GTK_CONTAINER(column), key);
    gtk_container_add(GTK_CONTAINER(column), field);
    return column;
}

GtkWidget* gpu_card(const GpuStatus& gpu) {
    auto card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    add_style(card, "metric");
    add_style(card, "card");
    add_style(card, "gpu-card");

    auto name = gpu.label.empty() ? std::string("GPU") : gpu.label;
    name += " · ";
    name += gpu.model.empty() ? "Unavailable" : gpu.model;
    auto heading = label(name.c_str(), "key");
    gtk_label_set_xalign(GTK_LABEL(heading), 0);
    gtk_label_set_ellipsize(GTK_LABEL(heading), PANGO_ELLIPSIZE_END);
    gtk_container_add(GTK_CONTAINER(card), heading);

    if (gpu.state == "suspended") {
        auto note = label("Suspended · metrics not sampled", "gpu-note");
        gtk_label_set_xalign(GTK_LABEL(note), 0);
        gtk_container_add(GTK_CONTAINER(card), note);
        return card;
    }

    auto metrics = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    add_style(metrics, "gpu-metrics");
    gtk_box_pack_start(GTK_BOX(metrics), gpu_metric("Usage", gpu.usage), false, false, 0);
    gtk_box_pack_start(GTK_BOX(metrics), gpu_metric("Temperature", gpu.temperature), false, false, 0);
    gtk_box_pack_start(GTK_BOX(metrics), gpu_metric("VRAM", gpu.memory), false, false, 0);
    gtk_container_add(GTK_CONTAINER(card), metrics);
    return card;
}

std::vector<GpuStatus> parse_gpus(char** lines, guint count) {
    std::vector<GpuStatus> gpus;
    for (guint i = 5; i < count; ++i) {
        if (!lines[i] || !*lines[i]) continue;
        g_auto(GStrv) fields = g_strsplit(lines[i], "\t", -1);
        if (g_strv_length(fields) != 7 || g_strcmp0(fields[0], "gpu") != 0) continue;
        gpus.push_back({fields[1], fields[2], fields[3], fields[4], fields[5], fields[6]});
    }
    return gpus;
}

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
    // Five display values, then one gpu line per detected GPU.
    const guint line_count = values ? g_strv_length(values) : 0;
    auto snapshot = values && line_count >= 5;
    auto value = [&](gsize i) { return snapshot && values[i] && *values[i] ? values[i] : "Unavailable"; };
    auto gpus = snapshot ? parse_gpus(values, line_count) : std::vector<GpuStatus>{};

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
    if (!snapshot) {
        attach(0, 3, 2, "GPU", "Unavailable");
    } else if (gpus.empty()) {
        attach(0, 3, 2, "GPU", "No GPU detected");
    } else {
        int row = 3;
        for (const auto& gpu : gpus) {
            auto card = gpu_card(gpu);
            gtk_widget_set_hexpand(card, true);
            gtk_grid_attach(GTK_GRID(grid), card, 0, row++, 2, 1);
        }
    }
    gtk_container_add(GTK_CONTAINER(panel), grid);

    show_panel(panel);
}

} // namespace

int main(int argc, char** argv) {
    g_autoptr(GtkApplication) app = gtk_application_new("io.github.peakyet.WaybarControlCenter", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), nullptr);
    return g_application_run(G_APPLICATION(app), argc, argv);
}
