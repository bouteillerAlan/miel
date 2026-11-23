/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Non-locking layout and animation preview; no PAM or session-lock connection */
#include <gtk/gtk.h>
#include <gmodule.h>
#include "vendor/window.h"

struct GtkLock;
typedef void (*CreateWindow)(struct GtkLock *, struct Window *);

static gboolean finish_check(gpointer data) {
    gtk_widget_destroy(GTK_WIDGET(data));
    return G_SOURCE_REMOVE;
}

static gboolean resize_preview(gpointer data) {
    gtk_window_resize(GTK_WINDOW(data), 800, 600);
    return G_SOURCE_REMOVE;
}

int main(int argc, char **argv) {
    gboolean check = argc == 2 && g_str_equal(argv[1], "--check");
    gtk_init(&argc, &argv);
    GtkCssProvider *css = gtk_css_provider_new();
    GError *error = NULL;
    if (!gtk_css_provider_load_from_path(css, "layout.css", &error)) g_error("%s", error->message);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css),
                                              GTK_STYLE_PROVIDER_PRIORITY_USER);
    g_object_unref(css);
    GtkBuilder *builder = gtk_builder_new();
    if (!gtk_builder_add_from_file(builder, "layout.ui", &error)) g_error("%s", error->message);
    const char *required[] = {
        "window-box", "body-revealer", "body-grid", "input-label", "input-field",
        "message-revealer", "message-scrolled-window", "message-box", "unlock-button",
        "error-label", "warning-label", "info-box", "time-box", "clock-label", "date-label"
    };
    for (guint i = 0; i < G_N_ELEMENTS(required); i++) {
        if (!gtk_builder_get_object(builder, required[i])) g_error("Missing widget: %s", required[i]);
    }
    struct Window win = {0};
    win.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win.window), "Miel preview — NOT a lock screen");
    gtk_window_set_default_size(GTK_WINDOW(win.window), 1024, 768);
    win.overlay = gtk_overlay_new();
    win.window_box = GTK_WIDGET(gtk_builder_get_object(builder, "window-box"));
    win.info_box = GTK_WIDGET(gtk_builder_get_object(builder, "info-box"));
    gtk_container_add(GTK_CONTAINER(win.window), win.overlay);
    gtk_container_add(GTK_CONTAINER(win.overlay), win.window_box);
    gtk_label_set_text(GTK_LABEL(gtk_builder_get_object(builder, "clock-label")), "14:32");
    gtk_label_set_text(GTK_LABEL(gtk_builder_get_object(builder, "date-label")), "Tuesday, 27 October");
    gtk_revealer_set_reveal_child(GTK_REVEALER(gtk_builder_get_object(builder, "body-revealer")), TRUE);
    /* Never collect credentials in a preview */
    gtk_widget_set_sensitive(GTK_WIDGET(gtk_builder_get_object(builder, "input-field")), FALSE);
    gtk_widget_set_sensitive(GTK_WIDGET(gtk_builder_get_object(builder, "unlock-button")), FALSE);
    GModule *module = g_module_open("./matrix.so", G_MODULE_BIND_LOCAL);
    if (!module) g_error("%s", g_module_error());
    guint *major = NULL, *minor = NULL;
    CreateWindow create_window = NULL;
    if (!g_module_symbol(module, "module_major_version", (gpointer *)&major) || *major != 4 ||
        !g_module_symbol(module, "module_minor_version", (gpointer *)&minor) || *minor != 0 ||
        !g_module_symbol(module, "on_window_create", (gpointer *)&create_window)) {
        g_error("Invalid gtklock v4.0 module ABI");
    }
    create_window(NULL, &win);
    g_signal_connect(win.window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    gtk_widget_show_all(win.window);
    g_object_unref(builder);
    if (check) {
        g_timeout_add(1000, resize_preview, win.window);
        g_timeout_add(2500, finish_check, win.window);
    }
    gtk_main();
    return 0;
}
