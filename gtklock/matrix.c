/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Miel Matrix backdrop; gtklock owns input, authentication, and session locking */
#include <gtk/gtk.h>
#include <json-glib/json-glib.h>
#include <math.h>
#include <pwd.h>
#include <unistd.h>

#include "vendor/window.h"

struct GtkLock;
G_MODULE_EXPORT guint module_major_version = 4;
G_MODULE_EXPORT guint module_minor_version = 0;

#define CELL_WIDTH 10
#define CELL_HEIGHT 20
#define FRAME_TIME 33333

static const char glyphs[] =
    "ｦｧｨｩｪｫｬｭｮｯｰｱｲｳｴｵｶｷｸｹｺｻｼｽｾｿﾀﾁﾂﾃﾄﾅﾆﾇﾈﾉﾊﾋﾌﾍﾎﾏﾐﾑﾒﾓﾔﾕﾖﾗﾘﾙﾚﾛﾜﾝ"
    "0123456789*+=%#$&@/\\|<>?";

typedef struct {
    double head, speed;
    int length, cooldown;
} Column;

typedef struct {
    gunichar glyph;
    int age;
} Cell;

typedef struct {
    int columns, rows;
    Column *streams;
    Cell *cells;
    gint64 last_frame;
    PangoLayout *layout;
    GdkRGBA colors[4];
} Rain;

static gunichar random_glyph(void) {
    int index = g_random_int_range(0, (int)g_utf8_strlen(glyphs, -1));
    return g_utf8_get_char(g_utf8_offset_to_pointer(glyphs, index));
}

static void start_stream(Column *stream, int rows, gboolean initial) {
    stream->head = g_random_double_range(-MAX(rows, 1), initial ? MAX(rows, 1) : 0);
    stream->speed = g_random_double_range(0.30, 1.10);
    stream->length = g_random_int_range(6, 19);
    stream->cooldown = 0;
}

static void resize_rain(GtkWidget *widget, GtkAllocation *allocation, gpointer data) {
    (void)widget;
    Rain *rain = data;
    int columns = MAX(1, (allocation->width + CELL_WIDTH - 1) / CELL_WIDTH);
    int rows = MAX(1, (allocation->height + CELL_HEIGHT - 1) / CELL_HEIGHT);
    if (columns == rain->columns && rows == rain->rows) return;
    g_free(rain->streams);
    g_free(rain->cells);
    rain->columns = columns;
    rain->rows = rows;
    rain->streams = g_new0(Column, columns);
    rain->cells = g_new0(Cell, (gsize)columns * rows);
    for (int x = 0; x < columns; x++) start_stream(&rain->streams[x], rows, TRUE);
}

static void step_rain(Rain *rain) {
    for (int x = 0; x < rain->columns; x++) {
        Column *stream = &rain->streams[x];
        for (int y = 0; y < rain->rows; y++) {
            Cell *cell = &rain->cells[y * rain->columns + x];
            if (!cell->age) continue;
            if (++cell->age > stream->length) cell->age = 0;
            else if (g_random_double() < 0.02) cell->glyph = random_glyph();
        }
        if (stream->cooldown) {
            if (--stream->cooldown == 0) start_stream(stream, rain->rows, FALSE);
            continue;
        }
        int previous = (int)floor(stream->head);
        stream->head += stream->speed;
        int next = (int)floor(stream->head);
        for (int y = MAX(previous + 1, 0); y <= next && y < rain->rows; y++) {
            Cell *cell = &rain->cells[y * rain->columns + x];
            cell->glyph = random_glyph();
            cell->age = 1;
        }
        if (next >= rain->rows + stream->length) stream->cooldown = g_random_int_range(2, 21);
    }
}

static gboolean tick_rain(GtkWidget *widget, GdkFrameClock *clock, gpointer data) {
    Rain *rain = data;
    gint64 now = gdk_frame_clock_get_frame_time(clock);
    if (now - rain->last_frame < FRAME_TIME) return G_SOURCE_CONTINUE;
    rain->last_frame = now;
    step_rain(rain);
    gtk_widget_queue_draw(widget);
    return G_SOURCE_CONTINUE;
}

static gboolean draw_rain(GtkWidget *widget, cairo_t *cr, gpointer data) {
    (void)widget;
    Rain *rain = data;
    gdk_cairo_set_source_rgba(cr, &rain->colors[3]);
    cairo_paint(cr);
    for (int y = 0; y < rain->rows; y++) {
        for (int x = 0; x < rain->columns; x++) {
            Cell *cell = &rain->cells[y * rain->columns + x];
            if (!cell->age) continue;
            int band = cell->age == 1 ? 0 : (cell->age * 3 <= rain->streams[x].length ? 1 : 2);
            gdk_cairo_set_source_rgba(cr, &rain->colors[band]);
            char text[7] = {0};
            g_unichar_to_utf8(cell->glyph, text);
            pango_layout_set_text(rain->layout, text, -1);
            cairo_move_to(cr, x * CELL_WIDTH, y * CELL_HEIGHT);
            pango_cairo_show_layout(cr, rain->layout);
        }
    }
    return FALSE;
}

static void free_rain(gpointer data) {
    Rain *rain = data;
    g_clear_object(&rain->layout);
    g_free(rain->streams);
    g_free(rain->cells);
    g_free(rain);
}

static void load_colors(Rain *rain) {
    const char *fallback[] = {"#FFF1CC", "#FFC857", "#6F552C", "#0C0E13"};
    const char *keys[] = {"cream", "hot_gold", "dim_gold", "bg"};
    for (guint i = 0; i < G_N_ELEMENTS(keys); i++) gdk_rgba_parse(&rain->colors[i], fallback[i]);
    const char *path = g_getenv("MIEL_PALETTE");
    if (!path) return;
    JsonParser *parser = json_parser_new();
    if (json_parser_load_from_file(parser, path, NULL)) {
        JsonNode *root = json_parser_get_root(parser);
        if (root && JSON_NODE_HOLDS_OBJECT(root)) {
            JsonNode *node = json_object_get_member(json_node_get_object(root), "colors");
            if (node && JSON_NODE_HOLDS_OBJECT(node)) {
                JsonObject *colors = json_node_get_object(node);
                for (guint i = 0; i < G_N_ELEMENTS(keys); i++) {
                    JsonNode *value = json_object_get_member(colors, keys[i]);
                    if (!value || json_node_get_value_type(value) != G_TYPE_STRING) continue;
                    GdkRGBA color;
                    if (gdk_rgba_parse(&color, json_node_get_string(value))) rain->colors[i] = color;
                }
            }
        }
    }
    g_object_unref(parser);
}

G_MODULE_EXPORT void on_window_create(struct GtkLock *gtklock, struct Window *win) {
    (void)gtklock;
    Rain *rain = g_new0(Rain, 1);
    load_colors(rain);
    GtkWidget *drawing = gtk_drawing_area_new();
    gtk_widget_set_can_focus(drawing, FALSE);
    gtk_widget_set_hexpand(drawing, TRUE);
    gtk_widget_set_vexpand(drawing, TRUE);
    rain->layout = gtk_widget_create_pango_layout(drawing, NULL);
    PangoFontDescription *font = pango_font_description_from_string("monospace");
    pango_font_description_set_absolute_size(font, 14 * PANGO_SCALE);
    pango_layout_set_font_description(rain->layout, font);
    pango_font_description_free(font);
    g_object_set_data_full(G_OBJECT(drawing), "miel-rain", rain, free_rain);
    g_signal_connect(drawing, "size-allocate", G_CALLBACK(resize_rain), rain);
    g_signal_connect(drawing, "draw", G_CALLBACK(draw_rain), rain);
    gtk_widget_add_tick_callback(drawing, tick_rain, rain, NULL);

    /* Make the rain the background, keeping gtklock's existing form above it */
    g_object_ref(win->window_box);
    gtk_container_remove(GTK_CONTAINER(win->overlay), win->window_box);
    gtk_container_add(GTK_CONTAINER(win->overlay), drawing);
    gtk_overlay_add_overlay(GTK_OVERLAY(win->overlay), win->window_box);
    g_object_unref(win->window_box);

    struct passwd *user = getpwuid(getuid());
    char *text = g_strdup_printf("User: %s  |  Session locked", user ? user->pw_name : "current user");
    GtkWidget *label = gtk_label_new(text);
    g_free(text);
    gtk_widget_set_name(label, "session-label");
    gtk_box_pack_end(GTK_BOX(win->info_box), label, FALSE, FALSE, 0);
    gtk_widget_show_all(drawing);
}
