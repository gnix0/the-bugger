#ifndef THE_BUGGER_TEST_TERMINAL_H
#define THE_BUGGER_TEST_TERMINAL_H

#include <stdbool.h>
#include <stddef.h>
#include <sys/types.h>
#include <termios.h>

enum { TEST_ROWS = 96, TEST_COLS = 384, TEST_OUTPUT = 262144 };

/* Test-only VT reader for ASCII labels and single-cell UTF-8 box drawing. */
typedef struct {
    pid_t child;
    int master, slave, rows, cols, x, y, escape;
    int scroll_top, scroll_bottom;
    int saved_x, saved_y;
    int lower_columns[3], lower_column_width;
    unsigned full_clears, alternate_exits, synchronized_frames, unsynchronized_writes;
    bool synchronized_update;
    struct termios original;
    char cells[TEST_ROWS][TEST_COLS + 1];
    bool reverse, inverse[TEST_ROWS][TEST_COLS];
    bool underlined, underline[TEST_ROWS][TEST_COLS];
    int background, backgrounds[TEST_ROWS][TEST_COLS];
    int foreground, foregrounds[TEST_ROWS][TEST_COLS];
    unsigned utf8_value, utf8_remaining;
    char sequence[128];
    size_t sequence_length;
    char output[TEST_OUTPUT];
    size_t output_length;
} TestTerminal;

void test_terminal_start(TestTerminal *term, const char *binary, const char *type, bool no_color);
void test_terminal_start_argv(TestTerminal *term, char *const arguments[], const char *type, bool no_color);
void test_terminal_send(TestTerminal *term, const char *input);
void test_terminal_pump(TestTerminal *term, int milliseconds);
bool test_terminal_find(const TestTerminal *term, const char *text, int *x, int *y);
/* Default Macchiato scrollbar fills/half-block ink, in RGB or indexed output. */
bool test_terminal_scroll_cell(const TestTerminal *term, int y, int x, bool thumb);
bool test_terminal_find_scrollbar(const TestTerminal *term, bool thumb, int *x, int *y);
void test_terminal_expect_scrollbar(TestTerminal *term, bool thumb);
void test_terminal_expect(TestTerminal *term, const char *text);
void test_terminal_click(TestTerminal *term, const char *text);
/* Explicit first-command 5A consent in tests; never approves ordinary input. */
void test_terminal_console_authorize(TestTerminal *term, bool keyboard);
/* Locate inline input by its pane header and Go/Send action, independent of draft/placeholder text. */
bool test_terminal_input(const TestTerminal *term, const char *action, int *x, int *y);
void test_terminal_click_input(TestTerminal *term, const char *action);
/* Find only within the bounded popup and scroll its list when necessary. */
void test_terminal_menu_click(TestTerminal *term, const char *title, const char *label);
void test_terminal_dialog_click(TestTerminal *term, const char *title, const char *label);
bool test_terminal_dialog_find(const TestTerminal *term, const char *title, const char *label, int *x, int *y);
/* Open through a collapsed dock; minimize through the expanded pane header. */
void test_terminal_lower(TestTerminal *term, int lower, bool open);
void test_terminal_resize(TestTerminal *term, int rows, int cols);
void test_terminal_stop(TestTerminal *term, int signal_number);

#endif
