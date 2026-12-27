// Waybar CFFI v2. Only the bar knows the icon's position before the click.
#include <gtk/gtk.h>
#include <json/json.h>

extern "C" {
extern const size_t wbcffi_version = 2;
struct wbcffi_init_info {
    void* obj;
    const char* waybar_version;
    GtkContainer* (*get_root_widget)(void*);
    void (*queue_update)(void*);
};
struct wbcffi_config_entry;
}

namespace {
gboolean open_panel(GtkWidget* icon, GdkEventButton* event, gpointer) {
    if (event->button != 1 || event->type != GDK_BUTTON_PRESS) return false;
    auto bar = gtk_widget_get_toplevel(icon);
    int x, y;
    if (!gtk_widget_translate_coordinates(icon, bar, gtk_widget_get_allocated_width(icon) / 2, 0, &x, &y))
        return false;

    // The top bar has equal left and right insets. Keep all distances in
    // logical pixels, including on fractionally scaled outputs.
    auto display = gtk_widget_get_display(bar);
    auto monitor = gdk_display_get_monitor_at_window(display, gtk_widget_get_window(bar));
    GdkRectangle bounds;
    gdk_monitor_get_geometry(monitor, &bounds);
    x += (bounds.width - gtk_widget_get_allocated_width(bar)) / 2;
    g_autofree char* center = g_strdup_printf("%d", x);
    g_autofree char* width = g_strdup_printf("%d", bounds.width);
    g_autofree char* path = g_build_filename(g_get_home_dir(), ".config/waybar/build/pi-roam", nullptr);
    g_autoptr(GSubprocess) panel = g_subprocess_new(G_SUBPROCESS_FLAGS_NONE, nullptr, path, "panel", center, width, nullptr);
    return panel != nullptr;
}

struct Indicator {
    GtkWidget* label = gtk_label_new("!");
    guint source = 0;

    void render(const char* text, const char* style, const char* tooltip) {
        auto context = gtk_widget_get_style_context(label);
        for (auto name : {"running", "stopped", "busy", "error"}) gtk_style_context_remove_class(context, name);
        gtk_style_context_add_class(context, style);
        gtk_label_set_text(GTK_LABEL(label), text);
        gtk_widget_set_tooltip_text(gtk_widget_get_parent(label), tooltip);
    }

    void reconnect() {
        render("!", "error", "Pi Roam · Status unavailable");
        source = g_timeout_add_seconds(3, +[](gpointer data) -> gboolean {
            static_cast<Indicator*>(data)->connect();
            return G_SOURCE_REMOVE;
        }, this);
    }

    void connect() {
        g_autofree char* path = g_build_filename(g_get_home_dir(), ".config/waybar/build/pi-roam-watch", nullptr);
        char* argv[] = {path, nullptr};
        int fd;
        if (!g_spawn_async_with_pipes(nullptr, argv, nullptr, G_SPAWN_DEFAULT, nullptr, nullptr,
                                      nullptr, nullptr, &fd, nullptr, nullptr)) return reconnect();
        // Removing the watch closes the pipe, which also stops the watcher.
        g_autoptr(GIOChannel) channel = g_io_channel_unix_new(fd);
        g_io_channel_set_close_on_unref(channel, true);
        g_io_channel_set_flags(channel, G_IO_FLAG_NONBLOCK, nullptr);
        source = g_io_add_watch(channel, GIOCondition(G_IO_IN | G_IO_HUP | G_IO_ERR),
            +[](GIOChannel* channel, GIOCondition condition, gpointer data) -> gboolean {
                auto self = static_cast<Indicator*>(data);
                GIOStatus status;
                char* line;
                while ((status = g_io_channel_read_line(channel, &line, nullptr, nullptr, nullptr)) == G_IO_STATUS_NORMAL) {
                    Json::Value value;
                    if (Json::Reader().parse(line, value))
                        self->render(value["text"].asCString(), value["class"].asCString(), value["tooltip"].asCString());
                    g_free(line);
                }
                if (status == G_IO_STATUS_AGAIN && !(condition & (G_IO_HUP | G_IO_ERR))) return G_SOURCE_CONTINUE;
                self->reconnect();
                return G_SOURCE_REMOVE;
            }, this);
    }
};
} // namespace

extern "C" {
void* wbcffi_init(const wbcffi_init_info* info, const wbcffi_config_entry*, size_t) {
    auto indicator = new Indicator;
    auto icon = gtk_event_box_new();
    gtk_widget_set_name(indicator->label, "custom-pi-roam");
    gtk_container_add(GTK_CONTAINER(icon), indicator->label);
    gtk_container_add(info->get_root_widget(info->obj), icon);
    g_signal_connect(icon, "button-press-event", G_CALLBACK(open_panel), nullptr);
    gtk_widget_show_all(icon);
    indicator->connect();
    return indicator;
}
void wbcffi_deinit(void* instance) {
    auto indicator = static_cast<Indicator*>(instance);
    g_source_remove(indicator->source);
    delete indicator;
}
void wbcffi_update(void*) {}
void wbcffi_refresh(void*, int) {}
void wbcffi_doaction(void*, const char*) {}
}
