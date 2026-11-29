// Standalone GTK layer-shell popup, launched on demand by Waybar.
#include <gtk-layer-shell.h>
#include <gtk/gtk.h>

#include <initializer_list>

namespace {

GtkWidget* label(const char* text, const char* style) {
    auto widget = gtk_label_new(text);
    gtk_style_context_add_class(gtk_widget_get_style_context(widget), style);
    return widget;
}

void add_metric(GtkWidget* panel, const char* title, const char* value) {
    auto row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_style_context_add_class(gtk_widget_get_style_context(row), "metric");
    gtk_box_pack_start(GTK_BOX(row), label(title, "key"), false, false, 0);
    gtk_box_pack_end(GTK_BOX(row), label(value, "value"), false, false, 0);
    gtk_container_add(GTK_CONTAINER(panel), row);
}

void show_dismiss_layer(GtkWidget* popup) {
    auto backdrop = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_widget_set_name(backdrop, "control-center-popup");
    gtk_widget_set_visual(backdrop, gdk_screen_get_rgba_visual(gtk_widget_get_screen(backdrop)));
    auto layer = GTK_WINDOW(backdrop);
    gtk_layer_init_for_window(layer);
    gtk_layer_set_namespace(layer, "waybar-control-center-dismiss");
    // Cover the output, including the bar, without reserving space.
    gtk_layer_set_layer(layer, GTK_LAYER_SHELL_LAYER_TOP);
    gtk_layer_set_exclusive_zone(layer, -1);
    for (auto edge : {GTK_LAYER_SHELL_EDGE_TOP, GTK_LAYER_SHELL_EDGE_BOTTOM,
                      GTK_LAYER_SHELL_EDGE_LEFT, GTK_LAYER_SHELL_EDGE_RIGHT}) {
        gtk_layer_set_anchor(layer, edge, true);
    }
    gtk_widget_add_events(backdrop, GDK_BUTTON_PRESS_MASK);
    g_signal_connect(backdrop, "button-press-event", G_CALLBACK(+[](GtkWidget*, GdkEventButton*, GtkWidget* popup) -> gboolean {
        gtk_widget_destroy(popup);
        return true;
    }), popup);
    g_signal_connect_object(popup, "destroy", G_CALLBACK(gtk_widget_destroy), backdrop, G_CONNECT_SWAPPED);
    gtk_widget_show(backdrop);
}

void activate(GtkApplication* app) {
    if (auto window = gtk_application_get_active_window(app)) {
        gtk_widget_destroy(GTK_WIDGET(window));
        return;
    }
    if (!gtk_layer_is_supported()) {
        g_printerr("Control Center needs a Wayland layer-shell compositor.\n");
        return;
    }

    g_autoptr(GtkCssProvider) css = gtk_css_provider_new();
    g_autofree char* css_path = g_build_filename(g_get_home_dir(), ".config", "waybar", "themes", "control-center.css", nullptr);
    g_autoptr(GError) error = nullptr;
    if (!gtk_css_provider_load_from_path(css, css_path, &error)) {
        g_printerr("%s\n", error->message);
        return;
    }
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css),
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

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

    auto window = gtk_application_window_new(app);
    auto layer = GTK_WINDOW(window);
    gtk_window_set_decorated(layer, false);
    gtk_window_set_resizable(layer, false);
    gtk_widget_set_name(window, "control-center-popup");
    gtk_widget_set_visual(window, gdk_screen_get_rgba_visual(gtk_widget_get_screen(window)));
    gtk_layer_init_for_window(layer);
    gtk_layer_set_namespace(layer, "waybar-control-center");
    gtk_layer_set_layer(layer, GTK_LAYER_SHELL_LAYER_OVERLAY);
    gtk_layer_set_anchor(layer, GTK_LAYER_SHELL_EDGE_TOP, true);
    gtk_layer_set_anchor(layer, GTK_LAYER_SHELL_EDGE_RIGHT, true);
    gtk_layer_set_margin(layer, GTK_LAYER_SHELL_EDGE_RIGHT, 72);
    gtk_layer_set_keyboard_mode(layer, GTK_LAYER_SHELL_KEYBOARD_MODE_ON_DEMAND);
    g_signal_connect(window, "key-press-event", G_CALLBACK(+[](GtkWidget* widget, GdkEventKey* event, gpointer) -> gboolean {
        if (event->keyval != GDK_KEY_Escape) return false;
        gtk_widget_destroy(widget);
        return true;
    }), nullptr);

    auto panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_size_request(panel, 356, -1);
    gtk_widget_set_name(panel, "control-center-panel");
    auto update_input_region = +[](GtkWidget* panel, GtkAllocation* size, GtkWidget* popup) {
        // Let clicks on the transparent margin reach the dismiss layer.
        auto context = gtk_widget_get_style_context(panel);
        GtkBorder margin;
        gtk_style_context_get_margin(context, gtk_style_context_get_state(context), &margin);
        cairo_rectangle_int_t bounds = {size->x + margin.left, size->y + margin.top,
            size->width - margin.left - margin.right, size->height - margin.top - margin.bottom};
        auto region = cairo_region_create_rectangle(&bounds);
        gtk_widget_input_shape_combine_region(popup, region);
        cairo_region_destroy(region);
    };
    g_signal_connect(panel, "size-allocate", G_CALLBACK(update_input_region), window);
    gtk_container_add(GTK_CONTAINER(window), panel);

    auto header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(header), label("System Status", "title"), false, false, 0);
    auto close = gtk_button_new_from_icon_name("window-close-symbolic", GTK_ICON_SIZE_MENU);
    gtk_style_context_add_class(gtk_widget_get_style_context(close), "close");
    atk_object_set_name(gtk_widget_get_accessible(close), "Close System Status");
    g_signal_connect_swapped(close, "clicked", G_CALLBACK(gtk_widget_destroy), window);
    gtk_box_pack_end(GTK_BOX(header), close, false, false, 0);
    gtk_container_add(GTK_CONTAINER(panel), header);

    auto value = [&](gsize i) { return snapshot && *values[i] ? values[i] : "Unavailable"; };
    auto metrics = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    add_metric(metrics, "CPU usage", value(0));
    add_metric(metrics, "Memory", value(1));
    add_metric(metrics, "Swap", value(2));
    add_metric(metrics, "Home disk", value(3));
    add_metric(metrics, "CPU temperature", value(4));
    gtk_container_add(GTK_CONTAINER(panel), metrics);

    show_dismiss_layer(window);
    // The size-allocation handler needs a GDK surface to set its input region.
    gtk_widget_realize(window);
    gtk_widget_show_all(window);
}

} // namespace

int main(int argc, char** argv) {
    g_autoptr(GtkApplication) app = gtk_application_new("io.github.peakyet.WaybarControlCenter", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), nullptr);
    return g_application_run(G_APPLICATION(app), argc, argv);
}
