#include "../support/terminal.h"
#include "../support/check.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static void mouse(TestTerminal *term, int button, int x, int y, bool release)
{
    char sequence[64];
    (void)snprintf(sequence, sizeof sequence, "\033[<%d;%d;%d%c", button, x + 1, y + 1, release ? 'm' : 'M');
    test_terminal_send(term, sequence);
    struct timespec now;
    CHECK(clock_gettime(CLOCK_MONOTONIC, &now) == 0);
    long long until = (long long)now.tv_sec * 1000 + now.tv_nsec / 1000000 + 60;
    do {
        test_terminal_pump(term, 5);
        CHECK(clock_gettime(CLOCK_MONOTONIC, &now) == 0);
    } while ((long long)now.tv_sec * 1000 + now.tv_nsec / 1000000 < until);
}

static void click_at(TestTerminal *term, int x, int y)
{
    mouse(term, 0, x, y, false);
    mouse(term, 0, x, y, true);
}

static void menu_at(TestTerminal *term, int x, int y)
{
    click_at(term, x, y);
    test_terminal_expect(term, "SHOW VIEW (DEMO)");
    test_terminal_click(term, "Pane actions >");
    test_terminal_expect(term, "PANE ACTIONS");
}

static void toggle_view_at(TestTerminal *term, int menu_x, int menu_y, const char *name)
{
    click_at(term, menu_x, menu_y);
    test_terminal_expect(term, "SHOW VIEW (DEMO)");
    /* Retain the tab-label ambiguity check while using the popup's own bounds. */
    test_terminal_menu_click(term, "SHOW VIEW (DEMO)", name);
}

static void start(TestTerminal *term, const char *binary, const char *type, bool monochrome)
{
    test_terminal_start(term, binary, type, monochrome);
    test_terminal_expect(term, "Start a debugging session");
    test_terminal_send(term, "\r\t\t\t\t\t\r");
    test_terminal_expect(term, "Review session preview");
    test_terminal_send(term, "\r");
    test_terminal_expect(term, "DEMO | Paused");
}

static int count_text(const TestTerminal *term, const char *text)
{
    int count = 0;
    for (int y = 0; y < term->rows - 4; ++y) {
        const char *p = term->cells[y];
        while ((p = strstr(p, text)) != NULL) { ++count; p += strlen(text); }
    }
    return count;
}

static void lower_columns(const char *binary)
{
    TestTerminal term;
    start(&term, binary, "xterm-256color", false);
    CHECK(!test_terminal_find(&term, "HEX bytes / ASCII", NULL, NULL));
    CHECK(!test_terminal_find(&term, "Sample log", NULL, NULL));
    CHECK(count_text(&term, "...") == 3);
    for (int i = 0; i < 3; ++i) { test_terminal_lower(&term, i, false); }
    int source_x, source_y, memory_x, memory_y, locals_x, locals_y;
    CHECK(test_terminal_find(&term, "main.c | Cortex-M4F sample", &source_x, &source_y));
    test_terminal_lower(&term, 0, true);
    test_terminal_expect(&term, "HEX bytes / ASCII");
    CHECK(test_terminal_find(&term, "Memory", &memory_x, &memory_y));
    test_terminal_lower(&term, 1, true);
    test_terminal_expect(&term, "Name        Type");
    CHECK(test_terminal_find(&term, "Locals", &locals_x, &locals_y));
    mouse(&term, 0, memory_x + 2, memory_y - 1, false);
    test_terminal_expect(&term, "Dragging divider");
    mouse(&term, 32, memory_x + 2, memory_y - 4, false);
    mouse(&term, 0, memory_x + 2, memory_y - 4, true);
    test_terminal_expect(&term, "Divider resized.");
    int x, y;
    CHECK(test_terminal_find(&term, "Memory", &x, &y) && y == memory_y - 3);
    CHECK(test_terminal_find(&term, "Locals", &x, &y) && y == locals_y);
    CHECK(test_terminal_find(&term, "main.c | Cortex-M4F sample", &x, &y) && x == source_x && y == source_y);
    test_terminal_lower(&term, 0, false);
    test_terminal_lower(&term, 0, true);
    CHECK(test_terminal_find(&term, "Memory", &x, &y) && y == memory_y - 3);
    test_terminal_lower(&term, 2, true);
    test_terminal_resize(&term, 24, 80);
    test_terminal_expect(&term, "Sample log / no commands executed");
    CHECK(!test_terminal_find(&term, "HEX bytes / ASCII", NULL, NULL));
    /* Pane selection raises an open group without requiring a duplicate dock. */
    test_terminal_send(&term, "4");
    test_terminal_expect(&term, "HEX bytes / ASCII");
    test_terminal_send(&term, "6");
    test_terminal_expect(&term, "Sample log / no commands executed");
    /* Open groups use their header and pane selection, without duplicate docks. */
    test_terminal_send(&term, "4");
    test_terminal_expect(&term, "HEX bytes / ASCII");
    CHECK(!test_terminal_find(&term, "Sample log / no commands executed", NULL, NULL));
    test_terminal_lower(&term, 0, false);
    test_terminal_expect(&term, "main.c | Cortex-M4F sample");
    test_terminal_send(&term, "6");
    test_terminal_expect(&term, "Sample log / no commands executed");
    test_terminal_lower(&term, 1, false);
    test_terminal_lower(&term, 2, false);
    test_terminal_send(&term, "4"); /* Keyboard pane selection also restores. */
    test_terminal_expect(&term, "HEX bytes / ASCII");
    test_terminal_resize(&term, 44, 140);
    test_terminal_expect(&term, "main.c | Cortex-M4F sample");
    CHECK(test_terminal_find(&term, "Memory", &x, &y));
    CHECK(abs((y - source_y - 1) - (term.rows - 3 - y)) <= 1);
    test_terminal_click(&term, "Close Session");
    test_terminal_expect(&term, "Start a debugging session");
    test_terminal_send(&term, "\r\t\t\t\t\t\r");
    test_terminal_expect(&term, "Review session preview");
    test_terminal_send(&term, "\r");
    test_terminal_expect(&term, "DEMO | Paused");
    CHECK(count_text(&term, "...") == 3);
    CHECK(!test_terminal_find(&term, "HEX bytes / ASCII", NULL, NULL));
    test_terminal_lower(&term, 0, true);
    CHECK(test_terminal_find(&term, "Memory", &x, &y) && y == memory_y);
    test_terminal_lower(&term, 0, false);
    test_terminal_resize(&term, 24, 80);
    test_terminal_send(&term, "2");
    test_terminal_expect(&term, "Disassembly");
    test_terminal_lower(&term, 0, true);
    test_terminal_lower(&term, 0, false);
    test_terminal_expect(&term, "main.c | Cortex-M4F sample"); /* Return to the corresponding upper root. */
    test_terminal_stop(&term, 0);
    puts("PASS minimized lower groups, independent height, retained geometry, compact fallback and keyboard restore");
}

static void tab_focus(const char *binary, const char *type, bool monochrome)
{
    TestTerminal term;
    start(&term, binary, type, monochrome);
    for (int repeat = 0; repeat < 3; ++repeat) {
        test_terminal_click(&term, "Call Stack");
        test_terminal_expect(&term, "# Function     Location");
        int stack_x, stack_y, asm_x, asm_y;
        CHECK(test_terminal_find(&term, "Call Stack", &stack_x, &stack_y));
        CHECK(test_terminal_find(&term, "Disassembly", &asm_x, &asm_y));
        CHECK(stack_y == asm_y && stack_x < asm_x);
        CHECK(!term.inverse[asm_y][asm_x]);
        CHECK(term.inverse[stack_y][stack_x] == monochrome);
        /* Enter must keep the clicked tab active, not activate its old index. */
        test_terminal_send(&term, "\r");
        test_terminal_expect(&term, "# Function     Location");
        CHECK(test_terminal_find(&term, "Call Stack", &stack_x, &stack_y));
        CHECK(test_terminal_find(&term, "Disassembly", &asm_x, &asm_y));
        CHECK(stack_x < asm_x && term.inverse[stack_y][stack_x]);
        test_terminal_send(&term, "\t");
        test_terminal_expect(&term, "# Function     Location");
        CHECK(term.inverse[asm_y][asm_x]); /* visible keyboard focus */
        test_terminal_send(&term, "\r");
        test_terminal_expect(&term, "Address    Bytes");
        CHECK(test_terminal_find(&term, "Disassembly", &asm_x, &asm_y));
        CHECK(test_terminal_find(&term, "Call Stack", &stack_x, &stack_y));
        CHECK(asm_x < stack_x && !term.inverse[stack_y][stack_x]);
    }
    test_terminal_stop(&term, 0);
}

static void responsive_navigation(const char *binary, bool monochrome)
{
    TestTerminal term;
    start(&term, binary, "xterm-256color", monochrome);
    const int widths[] = {140, 100, 80, 100, 140};
    for (int trial = 0; trial < 5; ++trial) {
        for (int rows = 20; rows <= 44; rows += 24) {
            test_terminal_resize(&term, rows, widths[trial]);
            test_terminal_expect(&term, "DEMO | Paused");
            int columns = widths[trial] == 140 ? 3 : widths[trial] == 100 ? 2 : 1;
            for (int selected = 0; selected < 3; ++selected) {
                char key[2] = {(char)('1' + selected), 0};
                test_terminal_send(&term, key);
                for (int i = 0; i < 20; ++i) { test_terminal_pump(&term, 5); }
                int docks = 0;
                const char *at = term.cells[rows - 4];
                while ((at = strstr(at, "^ ...")) != NULL) { ++docks; at += 5; }
                if (docks != columns) {
                    fprintf(stderr, "Dock mismatch: %dx%d, selected %d, got %d expected %d\n",
                            term.cols, term.rows, selected, docks, columns);
                    for (int row = 0; row < term.rows; ++row)
                        fprintf(stderr, "%s\n", term.cells[row]);
                }
                CHECK(docks == columns);
                if (columns == 3) {
                    CHECK(!test_terminal_find(&term, "1. Source", NULL, NULL));
                    continue;
                }
                int x, y;
                CHECK(test_terminal_find(&term, "1. Source", &x, &y));
                CHECK(strstr(term.cells[y], "2. Disassembly") && strstr(term.cells[y], "3. Registers"));
                CHECK(!strstr(term.cells[y], "Memory") && !strstr(term.cells[y], "Locals") &&
                      !strstr(term.cells[y], "Console"));
                int width = (term.cols - 4) / 3;
                int left = 1 + (term.cols - 2 - (3 * width + 2)) / 2;
                int active = left + selected * (width + 1);
                int other = left + ((selected + 1) % 3) * (width + 1);
                CHECK(monochrome ? term.inverse[y][active] && !term.inverse[y][other] :
                      term.backgrounds[y][active] != term.backgrounds[y][other]);
                for (int cell = active; cell < active + width; ++cell) {
                    CHECK(term.inverse[y][cell] == term.inverse[y][active]);
                    CHECK(term.backgrounds[y][cell] == term.backgrounds[y][active]);
                }
                /* Padding is part of the selector, including its far edge. */
                click_at(&term, active + width - 1, y);
                const char *headers[] = {"> Source", "> Disassembly", "> Registers"};
                test_terminal_expect(&term, headers[selected]);
            }
        }
    }
    test_terminal_stop(&term, 0);
}


int main(int argc, char *argv[])
{
    CHECK(argc == 2);
    responsive_navigation(argv[1], false);
    responsive_navigation(argv[1], true);
    lower_columns(argv[1]);
    tab_focus(argv[1], "xterm-direct", false);
    tab_focus(argv[1], "xterm-256color", false);
    tab_focus(argv[1], "xterm-256color", true);
    puts("PASS tab promotion, immediate inactive styling and stable mouse/keyboard focus");
    TestTerminal term;
    start(&term, argv[1], "xterm-256color", false);
    test_terminal_lower(&term, 0, true);
    CHECK(strstr(term.output, "\033[?1002h") != NULL); /* held-button motion requested */
    int x, y;
    CHECK(test_terminal_find(&term, "...", &x, &y));
    int old_menu = x;
    int divider = x + 5; /* gutter immediately after first pane */
    mouse(&term, 0, divider, y + 2, false);
    test_terminal_expect(&term, "Dragging divider");
    mouse(&term, 32, divider + 5, y + 2, false);
    mouse(&term, 0, divider + 5, y + 2, true);
    test_terminal_expect(&term, "Divider resized.");
    CHECK(test_terminal_find(&term, "...", &x, &y));
    CHECK(x == old_menu + 5);

    int memory_x, memory_y;
    CHECK(test_terminal_find(&term, "Memory", &memory_x, &memory_y));
    int old_memory_y = memory_y;
    mouse(&term, 0, memory_x + 3, memory_y - 1, false);
    test_terminal_expect(&term, "Dragging divider");
    mouse(&term, 32, memory_x + 3, memory_y + 1, false);
    mouse(&term, 0, memory_x + 3, memory_y + 1, true);
    test_terminal_expect(&term, "Divider resized.");
    CHECK(test_terminal_find(&term, "Memory", &memory_x, &memory_y));
    if (memory_y != old_memory_y + 2) {
        fprintf(stderr, "Row divider: expected memory y=%d, got %d\n", old_memory_y + 2, memory_y);
        for (int row = 0; row < term.rows; ++row) { fprintf(stderr, "%s\n", term.cells[row]); }
    }
    CHECK(memory_y == old_memory_y + 2);

    test_terminal_lower(&term, 0, false);
    menu_at(&term, x, y);
    test_terminal_click(&term, "Split right");
    test_terminal_expect(&term, "Pane split right.");
    /* All seven pane headers remain available above/within the overlays. */
    CHECK(count_text(&term, "...") == 4);
    CHECK(test_terminal_find(&term, "...", &x, &y));
    /* Newly split pane occupies the remaining half, ending at old outer gutter. */
    int new_menu = old_menu + 5;
    menu_at(&term, new_menu, y);
    test_terminal_click(&term, "Split below");
    test_terminal_expect(&term, "Pane split below.");
    CHECK(count_text(&term, "...") == 5);

    int internal_y = -1;
    for (int row = y + 1; row < term.rows - 2; ++row) {
        if (strncmp(term.cells[row] + new_menu, "...", 3) == 0) { internal_y = row; break; }
    }
    CHECK(internal_y > y);
    mouse(&term, 0, new_menu - 3, internal_y - 1, false);
    test_terminal_expect(&term, "Dragging divider");
    mouse(&term, 32, new_menu - 3, internal_y, false);
    mouse(&term, 0, new_menu - 3, internal_y, true);
    test_terminal_expect(&term, "Divider resized.");
    CHECK(strncmp(term.cells[internal_y + 1] + new_menu, "...", 3) == 0);

    /* Compact navigation reaches every pane, including both new ones. */
    test_terminal_resize(&term, 24, 80);
    test_terminal_expect(&term, "8 total");
    test_terminal_send(&term, "7");
    test_terminal_expect(&term, "Pane 7");
    test_terminal_click(&term, "Next >");
    test_terminal_expect(&term, "Pane 8");
    test_terminal_send(&term, "[");
    test_terminal_expect(&term, "Pane 7");
    test_terminal_resize(&term, 44, 140);
    test_terminal_expect(&term, "Disassembly");
    CHECK(count_text(&term, "...") == 5);

    /* Major resizing redistributes both the columns and retained split ratios. */
    CHECK(test_terminal_find(&term, "...", &x, &y));
    const char *right_menu = strstr(term.cells[y] + x + 3, "...");
    CHECK(right_menu);
    new_menu = (int)(right_menu - term.cells[y]);

    /* Find the internal lower pane's menu by its shared x and later y. */
    int lower_y = -1;
    for (int row = y + 1; row < term.rows - 2; ++row) {
        if (strncmp(term.cells[row] + new_menu, "...", 3) == 0) { lower_y = row; break; }
    }
    CHECK(lower_y > y);
    menu_at(&term, new_menu, lower_y);
    test_terminal_click(&term, "Close split pane");
    test_terminal_expect(&term, "Split pane closed");
    CHECK(count_text(&term, "...") == 4);
    menu_at(&term, new_menu, y);
    test_terminal_click(&term, "Close split pane");
    test_terminal_expect(&term, "Split pane closed");
    CHECK(count_text(&term, "...") == 3);
    CHECK(test_terminal_find(&term, "...", &x, &y));
    CHECK(x == new_menu);

    /* Add/switch/close a tab while retaining the Source tab and its state. */
    test_terminal_click(&term, "...");
    test_terminal_expect(&term, "SHOW VIEW (DEMO)");
    test_terminal_click(&term, "Watches");
    test_terminal_expect(&term, "Expression");
    menu_at(&term, x, y);
    test_terminal_click(&term, "Close selected tab");
    test_terminal_expect(&term, "Selected tab closed.");
    test_terminal_click(&term, "Source");
    test_terminal_expect(&term, "main.c | Cortex-M4F sample");

    /* Keyboard-only mode selects a real divider and moves it one cell. */
    int before_keyboard = x;
    menu_at(&term, x, y);
    test_terminal_click(&term, "Resize dividers");
    test_terminal_expect(&term, "Resize: Tab selects divider");
    test_terminal_send(&term, "\033OC\r");
    test_terminal_expect(&term, "Divider resizing finished.");
    CHECK(test_terminal_find(&term, "...", &x, &y));
    CHECK(x == before_keyboard + 1);
    mouse(&term, 0, x + 5, y + 2, false);
    test_terminal_expect(&term, "Dragging divider");
    test_terminal_resize(&term, 24, 80);
    test_terminal_expect(&term, "1. Source");
    mouse(&term, 0, 20, 10, true); /* release after resize must not continue old drag */
    test_terminal_resize(&term, 44, 140);
    test_terminal_expect(&term, "Source");
    CHECK(test_terminal_find(&term, "...", &x, &y));
    const char *next_menu = strstr(term.cells[y] + x + 3, "...");
    CHECK(next_menu);
    CHECK(abs((x + 4) - ((int)(next_menu - term.cells[y]) - x - 1)) <= 1);
    menu_at(&term, x, y);
    test_terminal_click(&term, "Close split pane");
    test_terminal_expect(&term, "Only nested split panes can close");

    test_terminal_resize(&term, 5, 15);
    test_terminal_expect(&term, "Terminal too");
    test_terminal_resize(&term, 44, 140);
    test_terminal_expect(&term, "Source");
    CHECK(count_text(&term, "...") == 3);
    test_terminal_stop(&term, 0);
    CHECK(strstr(term.output, "\033[?1002l") != NULL);
    puts("PASS M02 mouse drag, nested splits, seventh/eighth view, compact access, close and keyboard resize");

    /* A ninth-row click must survive resize and drive scrolling past row four. */
    start(&term, argv[1], "xterm-256color", false);
    test_terminal_click(&term, "0800043A");
    test_terminal_resize(&term, 20, 80);
    test_terminal_expect(&term, "2. Disassembly");
    test_terminal_click(&term, "Disassembly");
    test_terminal_click(&term, "08000434"); /* Last visible row with the top margin. */
    test_terminal_send(&term, "\033OB\033OB\033OB");
    test_terminal_expect(&term, "0800043A");
    CHECK(!test_terminal_find(&term, "0800042A  B5 10", NULL, NULL));
    test_terminal_stop(&term, 0);

    start(&term, argv[1], "xterm-256color", false);
    test_terminal_resize(&term, 20, 80);
    test_terminal_send(&term, "2");
    test_terminal_expect(&term, "0800042A  B5 10");
    test_terminal_click(&term, "0800042A  B5 10");
    for (int i = 0; i < 12; ++i) { test_terminal_send(&term, "\033OB"); }
    test_terminal_expect(&term, "0800043A");
    CHECK(!test_terminal_find(&term, "0800042A  B5 10", NULL, NULL));
    test_terminal_send(&term, "\033[5~\033[5~"); /* PageUp back to first row */
    test_terminal_expect(&term, "0800042A  B5 10");
    CHECK(test_terminal_find(&term, "0800042A  B5 10", &x, &y));
    for (int i = 0; i < 3; ++i) { mouse(&term, 65, x, y, false); }
    test_terminal_expect(&term, "0800043A");
    CHECK(!test_terminal_find(&term, "0800042A  B5 10", NULL, NULL));
    test_terminal_stop(&term, 0);
    puts("PASS disassembly selection: ninth-row click, keyboard and wheel reach all instructions");

    start(&term, argv[1], "xterm-256color", false);
    test_terminal_resize(&term, 20, 80);
    test_terminal_expect(&term, "main.c | Cortex-M4F sample");
    CHECK(test_terminal_find(&term, "...", &x, &y));
    int scrollbar_x = x + 3;
    for (int i = 0; i < 4 && !test_terminal_find(&term, "#include <stdint.h>", NULL, NULL); ++i) {
        click_at(&term, scrollbar_x, y + 2); /* Page above the thumb. */
    }
    test_terminal_expect(&term, "#include <stdint.h>");
    mouse(&term, 0, scrollbar_x, y + 2, false);
    mouse(&term, 32, scrollbar_x, y + 8, false);
    mouse(&term, 0, scrollbar_x, y + 8, true);
    test_terminal_expect(&term, "counter++;");
    CHECK(!test_terminal_find(&term, "#include <stdint.h>", NULL, NULL));
    test_terminal_stop(&term, 0);
    puts("PASS pane scrollbar track paging and thumb drag reach source endpoints");

    start(&term, argv[1], "vt100", true);
    /* Tab into Source menu, choose actions, then keyboard split below. */
    for (int i = 0; i < 11; ++i) { test_terminal_send(&term, "\t"); }
    test_terminal_send(&term, "\r");
    test_terminal_expect(&term, "SHOW VIEW (DEMO)");
    for (int i = 0; i < 13; ++i) { test_terminal_send(&term, "\t"); }
    test_terminal_send(&term, "\r");
    test_terminal_expect(&term, "PANE ACTIONS");
    test_terminal_send(&term, "\033OB\r");
    test_terminal_expect(&term, "Pane split below.");
    CHECK(count_text(&term, "...") == 4);
    test_terminal_stop(&term, 0);
    puts("PASS M02 monochrome keyboard-only split flow");
    start(&term, argv[1], "xterm-256color", false);
    CHECK(test_terminal_find(&term, "...", &x, &y));
    toggle_view_at(&term, x, y, "Threads"); test_terminal_expect(&term, "View added to this pane.");
    CHECK(strstr(term.cells[y], "Threads"));
    toggle_view_at(&term, x, y, "Symbols"); test_terminal_expect(&term, "View removed from this pane.");
    CHECK(strstr(term.cells[y], "Threads") && !strstr(term.cells[y], "Symbols"));
    toggle_view_at(&term, x, y, "Threads"); test_terminal_expect(&term, "View removed from this pane.");
    CHECK(!strstr(term.cells[y], "Threads") && strstr(term.cells[y], "Source"));
    toggle_view_at(&term, x, y, "Source"); test_terminal_expect(&term, "Each pane needs at least one tab.");
    CHECK(strstr(term.cells[y], "Source"));
    test_terminal_send(&term, "\033"); test_terminal_stop(&term, 0);
    puts("PASS pane view menu adds/removes active and inactive tabs and protects the final tab");
    return EXIT_SUCCESS;
}
