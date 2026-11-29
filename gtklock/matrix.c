/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Seasonal backdrop; gtklock owns input, authentication, and session locking */
#include <gtk/gtk.h>
#include <pwd.h>
#include <string.h>
#include <unistd.h>

#include "vendor/window.h"

struct GtkLock;
G_MODULE_EXPORT guint module_major_version = 5;
G_MODULE_EXPORT guint module_minor_version = 0;

#define CELL_WIDTH 24
#define CELL_HEIGHT 24
#define FRAME_TIME 150000
#define MAX_FLAKES 48

typedef struct {
    const char *name, *greeting;
    const char *colors[4];
    const char *decorations[2];
} Palette;

static const Palette palettes[] = {
    {"retro", "", {"#d70000", "#ff5f00", "#ffaf00", "#875f00"}, {NULL, NULL}},
    {"xmas", "Happy Xmas", {"#d70000", "#008700", "#ffd700", "#ffffff"}, {"🎅", "🎁"}},
    {"st_patricks", "Happy St. Patrick's Day", {"#169b62", "#ff883e", "#ffffff", "#ffd700"}, {"🍀", NULL}},
    {"easter", "Happy Easter", {"#ffafcc", "#bdb2ff", "#a2d2ff", "#caffbf"}, {"🥚", NULL}},
    {"halloween", "Happy Halloween", {"#ff7518", "#7b2cbf", "#39a845", "#ffbf00"}, {"🦇", "🧛"}},
};

typedef struct {
    int column, row, speed, color;
    const char *character;
} Flake;

typedef struct {
    int columns, rows, count;
    guint frame, cleared, generated;
    Flake flakes[MAX_FLAKES];
    Flake *cells;
    int *clearing;
    gint64 last_frame;
    PangoLayout *layout;
    const Palette *palette;
    GdkRGBA colors[4];
} Rain;

static const Palette *select_palette(const char *name, int month) {
    for (guint i = 0; name && i < G_N_ELEMENTS(palettes); i++) {
        if (g_str_equal(name, palettes[i].name)) return &palettes[i];
    }
    int index = month == 3 ? 2 : month == 4 ? 3 : month == 10 ? 4 : month == 12 || month == 1 ? 1 : 0;
    return &palettes[index];
}

static void load_colors(Rain *rain) {
    GDateTime *now = g_date_time_new_now_local();
    rain->palette = select_palette(g_getenv("MIEL_SEASON"), g_date_time_get_month(now));
    g_date_time_unref(now);
    for (int i = 0; i < 4; i++) gdk_rgba_parse(&rain->colors[i], rain->palette->colors[i]);
}

static void reset_flake(Rain *rain, Flake *flake) {
    flake->column = g_random_int_range(0, rain->columns);
    flake->row = -g_random_int_range(0, rain->rows + 1);
    flake->color = g_random_int_range(0, 4);
    flake->character = "#";
    if (rain->palette->decorations[0] && g_random_int_range(0, 12) == 0) {
        int count = rain->palette->decorations[1] ? 2 : 1;
        flake->character = rain->palette->decorations[g_random_int_range(0, count)];
    }
}

static void resize_rain(GtkWidget *widget, GtkAllocation *allocation, gpointer data) {
    (void)widget;
    Rain *rain = data;
    int columns = MAX(1, allocation->width / CELL_WIDTH);
    int rows = MAX(1, allocation->height / CELL_HEIGHT);
    if (columns == rain->columns && rows == rain->rows) return;
    g_free(rain->cells);
    g_free(rain->clearing);
    rain->columns = columns;
    rain->rows = rows;
    rain->cells = g_new0(Flake, (gsize)columns * rows);
    rain->clearing = g_new0(int, rows);
    rain->count = CLAMP(columns * rows / 120, 18, MAX_FLAKES);
    rain->generated += rain->count;
    for (int i = 0; i < rain->count; i++) {
        rain->flakes[i].speed = g_random_int_range(1, 4);
        reset_flake(rain, &rain->flakes[i]);
    }
}

static void step_rain(Rain *rain) {
    rain->frame++;
    for (int i = 0; i < rain->count; i++) {
        Flake *flake = &rain->flakes[i];
        if (rain->frame % flake->speed) continue;
        int next = flake->row + 1;
        if (next >= rain->rows || (next >= 0 && rain->cells[next * rain->columns + flake->column].character)) {
            if (flake->row >= 0) rain->cells[flake->row * rain->columns + flake->column] = *flake;
            reset_flake(rain, flake);
            rain->generated++;
        } else {
            flake->row = next;
        }
    }
    int delete_row = -1;
    for (int y = 0; y < rain->rows; y++) {
        gboolean full = TRUE;
        for (int x = 0; x < rain->columns; x++) {
            if (!rain->cells[y * rain->columns + x].character) full = FALSE;
        }
        if (full && !rain->clearing[y]) rain->clearing[y] = 8;
        if (rain->clearing[y] > 1) rain->clearing[y]--;
        if (rain->clearing[y] == 1) delete_row = y;
    }
    if (delete_row >= 0) {
        /* Shift the rows above the cleared line, as on the dashboard */
        memmove(rain->cells + rain->columns, rain->cells,
                (gsize)delete_row * rain->columns * sizeof(Flake));
        memset(rain->cells, 0, rain->columns * sizeof(Flake));
        memmove(rain->clearing + 1, rain->clearing, delete_row * sizeof(int));
        rain->clearing[0] = 0;
        rain->cleared++;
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

static void draw_text(Rain *rain, cairo_t *cr, const char *text, int color, int x, int y) {
    gdk_cairo_set_source_rgba(cr, &rain->colors[color]);
    pango_layout_set_text(rain->layout, text, -1);
    cairo_move_to(cr, x, y);
    pango_cairo_show_layout(cr, rain->layout);
}

static gboolean draw_rain(GtkWidget *widget, cairo_t *cr, gpointer data) {
    Rain *rain = data;
    cairo_set_source_rgb(cr, 12.0 / 255, 14.0 / 255, 19.0 / 255);
    cairo_paint(cr);
    for (int y = 0; y < rain->rows; y++) {
        if (rain->clearing[y] % 2) continue;
        for (int x = 0; x < rain->columns; x++) {
            Flake *flake = &rain->cells[y * rain->columns + x];
            if (flake->character) draw_text(rain, cr, flake->character, flake->color, x * CELL_WIDTH, y * CELL_HEIGHT);
        }
    }
    for (int i = 0; i < rain->count; i++) {
        Flake *flake = &rain->flakes[i];
        if (flake->row >= 0) {
            draw_text(rain, cr, flake->character, flake->color, flake->column * CELL_WIDTH, flake->row * CELL_HEIGHT);
        }
    }
    /* Reserve an opaque top strip for the animated greeting and counters */
    cairo_set_source_rgb(cr, 12.0 / 255, 14.0 / 255, 19.0 / 255);
    cairo_rectangle(cr, 0, 0, gtk_widget_get_allocated_width(widget), CELL_HEIGHT * 2);
    cairo_fill(cr);
    draw_text(rain, cr, rain->palette->greeting, (4 - rain->frame % 4) % 4, 12, 12);
    char *counter = g_strdup_printf("l:%u f:%u", rain->cleared, rain->generated);
    pango_layout_set_text(rain->layout, counter, -1);
    int width;
    pango_layout_get_pixel_size(rain->layout, &width, NULL);
    draw_text(rain, cr, counter, 2, MAX(0, gtk_widget_get_allocated_width(widget) - width - 12), 12);
    g_free(counter);
    return FALSE;
}

static void free_rain(gpointer data) {
    Rain *rain = data;
    g_clear_object(&rain->layout);
    g_free(rain->cells);
    g_free(rain->clearing);
    g_free(rain);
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
    pango_font_description_set_absolute_size(font, 18 * PANGO_SCALE);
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
