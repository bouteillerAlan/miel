/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Include the implementation to test animation state without a display or locker */
#include "matrix.c"

static void test_animation(void) {
    Rain *rain = g_new0(Rain, 1);
    GtkAllocation allocation = {0, 0, 320, 240};
    g_random_set_seed(42);
    resize_rain(NULL, &allocation, rain);
    g_assert_cmpint(rain->columns, ==, 32);
    g_assert_cmpint(rain->rows, ==, 12);
    gboolean painted = FALSE;
    for (int frame = 0; frame < 500; frame++) {
        step_rain(rain);
        for (int y = 0; y < rain->rows; y++) {
            for (int x = 0; x < rain->columns; x++) {
                Cell *cell = &rain->cells[y * rain->columns + x];
                g_assert_cmpint(cell->age, >=, 0);
                g_assert_cmpint(cell->age, <=, rain->streams[x].length);
                if (cell->age) {
                    painted = TRUE;
                    g_assert_true(g_unichar_validate(cell->glyph));
                }
            }
        }
    }
    g_assert_true(painted);
    allocation.width = 1920;
    allocation.height = 1080;
    resize_rain(NULL, &allocation, rain);
    g_assert_cmpint(rain->columns, ==, 192);
    g_assert_cmpint(rain->rows, ==, 54);
    step_rain(rain);
    free_rain(rain);
}

static void test_palette(void) {
    Rain rain = {0};
    char *path = NULL;
    int fd = g_file_open_tmp("miel-palette-XXXXXX", &path, NULL);
    g_assert_cmpint(fd, >=, 0);
    close(fd);
    g_assert_true(g_file_set_contents(path, "{\"colors\":{\"cream\":\"#123456\"}}", -1, NULL));
    g_setenv("MIEL_PALETTE", path, TRUE);
    load_colors(&rain);
    GdkRGBA expected;
    gdk_rgba_parse(&expected, "#123456");
    g_assert_true(gdk_rgba_equal(&rain.colors[0], &expected));
    g_assert_true(g_file_set_contents(path, "not json", -1, NULL));
    load_colors(&rain);
    gdk_rgba_parse(&expected, "#FFF1CC");
    g_assert_true(gdk_rgba_equal(&rain.colors[0], &expected));
    unlink(path);
    load_colors(&rain);
    g_assert_true(gdk_rgba_equal(&rain.colors[0], &expected));
    g_free(path);
}

int main(int argc, char **argv) {
    g_test_init(&argc, &argv, NULL);
    g_test_add_func("/matrix/animation-resize", test_animation);
    g_test_add_func("/matrix/palette-fallback", test_palette);
    return g_test_run();
}
