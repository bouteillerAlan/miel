/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Include the implementation to test animation state without a display or locker */
#include "matrix.c"

static void test_animation(void) {
    Rain *rain = g_new0(Rain, 1);
    load_colors(rain);
    GtkAllocation allocation = {0, 0, 320, 240};
    g_random_set_seed(42);
    resize_rain(NULL, &allocation, rain);
    g_assert_cmpint(rain->columns, ==, 13);
    g_assert_cmpint(rain->rows, ==, 10);
    for (int frame = 0; frame < 500; frame++) {
        step_rain(rain);
        for (int i = 0; i < rain->count; i++) {
            Flake *flake = &rain->flakes[i];
            g_assert_cmpint(flake->row, <, rain->rows);
            g_assert_cmpint(flake->column, >=, 0);
            g_assert_cmpint(flake->column, <, rain->columns);
            g_assert_true(g_utf8_validate(flake->character, -1, NULL));
        }
    }
    g_assert_cmpuint(rain->generated, >, (guint)rain->count);
    allocation.width = 1920;
    allocation.height = 1080;
    resize_rain(NULL, &allocation, rain);
    g_assert_cmpint(rain->columns, ==, 80);
    g_assert_cmpint(rain->rows, ==, 45);
    step_rain(rain);
    allocation.width = allocation.height = 0;
    resize_rain(NULL, &allocation, rain);
    step_rain(rain);
    free_rain(rain);
}

static void test_palette(void) {
    const char *expected[] = {"xmas", "retro", "st_patricks", "easter", "retro", "retro",
                              "retro", "retro", "retro", "halloween", "retro", "xmas"};
    for (int month = 1; month <= 12; month++) {
        g_assert_cmpstr(select_palette(NULL, month)->name, ==, expected[month - 1]);
    }
    for (guint i = 0; i < G_N_ELEMENTS(palettes); i++) {
        g_assert_true(select_palette(palettes[i].name, 6) == &palettes[i]);
        for (int c = 0; c < 4; c++) {
            GdkRGBA color;
            g_assert_true(gdk_rgba_parse(&color, palettes[i].colors[c]));
        }
    }
    g_assert_cmpstr(select_palette("invalid", 10)->name, ==, "halloween");
}

static void test_clear_rows(void) {
    Rain *rain = g_new0(Rain, 1);
    load_colors(rain);
    GtkAllocation allocation = {0, 0, 96, 96};
    resize_rain(NULL, &allocation, rain);
    rain->count = 0;
    for (int y = 2; y < 4; y++) {
        for (int x = 0; x < 4; x++) rain->cells[y * 4 + x].character = "#";
    }
    rain->cells[0].character = "marker";
    for (int i = 0; i < 8; i++) step_rain(rain);
    g_assert_cmpuint(rain->cleared, ==, 2);
    g_assert_cmpstr(rain->cells[8].character, ==, "marker");
    free_rain(rain);
}

int main(int argc, char **argv) {
    g_test_init(&argc, &argv, NULL);
    g_test_add_func("/seasonal/animation-resize", test_animation);
    g_test_add_func("/seasonal/palette-fallback", test_palette);
    g_test_add_func("/seasonal/clear-rows", test_clear_rows);
    return g_test_run();
}
