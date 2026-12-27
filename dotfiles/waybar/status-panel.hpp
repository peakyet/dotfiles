#pragma once
#include <gtk-layer-shell.h>
#include <gtk/gtk.h>

#include <initializer_list>

namespace {

GtkWidget* label(const char* text, const char* style) {
    auto widget = gtk_label_new(text);
    gtk_style_context_add_class(gtk_widget_get_style_context(widget), style);
    return widget;
}

inline GtkWidget* metric_card(const char* title, const char* value, GtkWidget** field_out = nullptr) {
    auto card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_style_context_add_class(gtk_widget_get_style_context(card), "metric");
    gtk_style_context_add_class(gtk_widget_get_style_context(card), "card");
    auto key = label(title, "key");
    gtk_label_set_xalign(GTK_LABEL(key), 0);
    auto field = label(value, "value");
    gtk_label_set_xalign(GTK_LABEL(field), 0);
    gtk_label_set_ellipsize(GTK_LABEL(field), PANGO_ELLIPSIZE_END);
    gtk_container_add(GTK_CONTAINER(card), key);
    gtk_container_add(GTK_CONTAINER(card), field);
    if (field_out) *field_out = field;
    return card;
}

inline GtkWidget* add_metric(GtkWidget* panel, const char* title, const char* value) {
    auto row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_style_context_add_class(gtk_widget_get_style_context(row), "metric");
    gtk_box_pack_start(GTK_BOX(row), label(title, "key"), false, false, 0);
    auto field = label(value, "value");
    gtk_box_pack_end(GTK_BOX(row), field, false, false, 0);
    gtk_container_add(GTK_CONTAINER(panel), row);
    return field;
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

GtkWidget* make_panel(GtkApplication* app, const char* name, const char* title,
                      int margin, const char* icon = nullptr, GtkWidget** header_out = nullptr) {
    if (auto window = gtk_application_get_active_window(app)) {
        gtk_widget_destroy(GTK_WIDGET(window));
        return nullptr;
    }
    if (!gtk_layer_is_supported()) {
        g_printerr("Control Center needs a Wayland layer-shell compositor.\n");
        return nullptr;
    }

    g_autoptr(GtkCssProvider) css = gtk_css_provider_new();
    g_autofree char* css_path = g_build_filename(g_get_home_dir(), ".config", "waybar", "themes", "control-center.css", nullptr);
    g_autoptr(GError) error = nullptr;
    if (!gtk_css_provider_load_from_path(css, css_path, &error)) {
        g_printerr("%s\n", error->message);
        return nullptr;
    }
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css),
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    auto window = gtk_application_window_new(app);
    auto layer = GTK_WINDOW(window);
    gtk_window_set_decorated(layer, false);
    gtk_window_set_resizable(layer, false);
    gtk_widget_set_name(window, "control-center-popup");
    gtk_widget_set_visual(window, gdk_screen_get_rgba_visual(gtk_widget_get_screen(window)));
    gtk_layer_init_for_window(layer);
    gtk_layer_set_namespace(layer, name);
    gtk_layer_set_layer(layer, GTK_LAYER_SHELL_LAYER_OVERLAY);
    gtk_layer_set_anchor(layer, GTK_LAYER_SHELL_EDGE_TOP, true);
    gtk_layer_set_anchor(layer, GTK_LAYER_SHELL_EDGE_RIGHT, true);
    gtk_layer_set_margin(layer, GTK_LAYER_SHELL_EDGE_RIGHT, margin);
    gtk_layer_set_keyboard_mode(layer, GTK_LAYER_SHELL_KEYBOARD_MODE_ON_DEMAND);
    g_signal_connect(window, "key-press-event", G_CALLBACK(+[](GtkWidget* widget, GdkEventKey* event, gpointer) -> gboolean {
        if (event->keyval != GDK_KEY_Escape) return false;
        gtk_widget_destroy(widget);
        return true;
    }), nullptr);

    auto panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_size_request(panel, 356, -1);
    gtk_style_context_add_class(gtk_widget_get_style_context(panel), "quick-panel");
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
    if (icon) {
        g_autoptr(GdkPixbuf) logo = gdk_pixbuf_new_from_file_at_scale(icon, 24, 24, true, nullptr);
        gtk_container_add(GTK_CONTAINER(header), gtk_image_new_from_pixbuf(logo));
    }
    gtk_box_pack_start(GTK_BOX(header), label(title, "title"), false, false, 0);
    auto close = gtk_button_new_from_icon_name("window-close-symbolic", GTK_ICON_SIZE_MENU);
    gtk_style_context_add_class(gtk_widget_get_style_context(close), "close");
    g_autofree char* description = g_strdup_printf("Close %s", title);
    atk_object_set_name(gtk_widget_get_accessible(close), description);
    g_signal_connect_swapped(close, "clicked", G_CALLBACK(gtk_widget_destroy), window);
    gtk_box_pack_end(GTK_BOX(header), close, false, false, 0);
    gtk_container_add(GTK_CONTAINER(panel), header);
    if (header_out) *header_out = header;
    return panel;
}

void show_panel(GtkWidget* panel) {
    auto window = gtk_widget_get_toplevel(panel);
    show_dismiss_layer(window);
    // The size-allocation handler needs a GDK surface to set its input region.
    gtk_widget_realize(window);
    gtk_widget_show_all(window);
}

} // namespace
