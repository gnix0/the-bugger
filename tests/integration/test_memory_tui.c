#include "../support/terminal.h"
#include "../support/check.h"
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <sys/wait.h>
#include <time.h>
#include <errno.h>
#include <unistd.h>

static char tmux_socket[80], tmux_config[] = "/tmp/the-bugger-m10-tmux-XXXXXX";
static void tmux_cleanup(void)
{
    pid_t child = fork();
    if (child == 0) {
        if (freopen("/dev/null", "w", stderr) == NULL) { _exit(127); }
        execlp("tmux", "tmux", "-L", tmux_socket, "kill-server", (char *)NULL); _exit(127);
    }
    if (child > 0) { while (waitpid(child, NULL, 0) < 0 && errno == EINTR) { } }
    (void)unlink(tmux_config);
}
static void start(TestTerminal *t, const char *binary)
{
    if (!getenv("TB_MEMORY_TEST_TMUX")) {
        char *const args[] = {(char *)binary, NULL}; test_terminal_start_argv(t, args, "xterm-256color", false); return;
    }
    (void)snprintf(tmux_socket, sizeof tmux_socket, "the-bugger-m10-%ld", (long)getpid());
    int fd = mkstemp(tmux_config); CHECK(fd >= 0);
    const char config[] = "set -g mouse on\nset -g status off\nset -g default-terminal tmux-256color\n";
    CHECK(write(fd, config, sizeof config - 1) == (ssize_t)(sizeof config - 1)); CHECK(close(fd) == 0);
    CHECK(atexit(tmux_cleanup) == 0); CHECK(unsetenv("TMUX") == 0);
    char *args[] = {"tmux", "-L", tmux_socket, "-f", tmux_config, "new-session", "-s", "memory", (char *)binary, NULL};
    test_terminal_start_argv(t, args, "xterm-256color", false);
}

static long long milliseconds(void)
{
    struct timespec value; CHECK(clock_gettime(CLOCK_MONOTONIC, &value) == 0);
    return (long long)value.tv_sec * 1000 + value.tv_nsec / 1000000;
}
static void settle(TestTerminal *t)
{
    long long until = milliseconds() + 60;
    while (milliseconds() < until) { test_terminal_pump(t, 5); }
}
static void click_at(TestTerminal *t, int x, int y)
{
    char sequence[64]; (void)snprintf(sequence, sizeof sequence, "\033[<0;%d;%dM", x + 1, y + 1);
    test_terminal_send(t, sequence); settle(t);
    (void)snprintf(sequence, sizeof sequence, "\033[<0;%d;%dm", x + 1, y + 1);
    test_terminal_send(t, sequence); settle(t);
}
static void pane_click(TestTerminal *t, const char *text, int column, bool last)
{
    int found_x = -1, found_y = -1;
    long long until = milliseconds() + 2000;
    do {
        int header = -1, left = 0, right = 0;
        /* The default columns have different widths. Locate the lower-row
         * pane boundaries from their rendered menu buttons instead of thirds. */
        for (int y = 0; y < t->rows - 3; ++y) {
            const char *menus[3]; menus[0] = strstr(t->cells[y], "...");
            menus[1] = menus[0] ? strstr(menus[0] + 3, "...") : NULL;
            menus[2] = menus[1] ? strstr(menus[1] + 3, "...") : NULL;
            if (!menus[2]) { continue; }
            header = y; left = column ? (int)(menus[column - 1] - t->cells[y]) + 6 : 0;
            right = (int)(menus[column] - t->cells[y]) + 5;
        }
        if (header >= 0) {
            for (int y = header; y < t->rows - 2; ++y) {
                const char *p = strstr(t->cells[y] + left, strcmp(text, "Address") == 0 ? "Go" : text);
                if (p && p - t->cells[y] < right) {
                    found_x = strcmp(text, "Address") == 0 ? left + 2 : (int)(p - t->cells[y]); found_y = y;
                    if (!last) { break; }
                }
            }
        }
        if (found_x >= 0) { break; }
        test_terminal_pump(t, 20);
    } while (milliseconds() < until);
    if (found_x < 0) {
        fprintf(stderr, "Missing control '%s' in lower pane column %d\n", text, column + 1);
        for (int y = 0; y < t->rows; ++y) { fprintf(stderr, "%s\n", t->cells[y]); }
        (void)kill(t->child, SIGKILL); (void)waitpid(t->child, NULL, 0);
    }
    CHECK(found_x >= 0);
    click_at(t, found_x, found_y);
}
static void address(TestTerminal *t, int column, const char *expression)
{
    pane_click(t, "Address", column, false);
    test_terminal_send(t, "\025"); test_terminal_send(t, expression); test_terminal_send(t, "\r");
    /* Callers wait for live bytes or a retained read error. The shared
     * session footer may replace the short-lived request acknowledgement. */
}
static unsigned long long first_memory_address(TestTerminal *t)
{
    int x, y; CHECK(test_terminal_find(t, "Memory  Stack", &x, &y));
    CHECK(y + 4 < t->rows); const char *at = strstr(t->cells[y + 4], "0x"); CHECK(at);
    return strtoull(at, NULL, 16);
}
static void browse(TestTerminal *t)
{
    pane_click(t, "4854 2045", 0, false);
    unsigned long long original = first_memory_address(t);
    for (int i = 0; i < 40 && first_memory_address(t) < original + 1024; ++i) {
        test_terminal_send(t, "\033[6~"); settle(t);
    }
    CHECK(first_memory_address(t) == original + 1024);
    /* A wheel-up at the new block's top loads the previous block, with its
     * tail visible. The remaining upward gestures return to the original row. */
    int x, y; CHECK(test_terminal_find(t, "Memory  Stack", &x, &y));
    char wheel[64]; (void)snprintf(wheel, sizeof wheel, "\033[<64;%d;%dM", x + 2, y + 5);
    for (int i = 0; i < 40 && first_memory_address(t) != original; ++i) {
        test_terminal_send(t, wheel); settle(t);
    }
    CHECK(first_memory_address(t) == original);
    test_terminal_expect(t, "4854 2045"); test_terminal_expect(t, "Go");
}
static void ranges(TestTerminal *t)
{
    test_terminal_menu_click(t, "Memory inspection options", "Temporary ranges"); test_terminal_expect(t, "Temporary Memory ranges");
    test_terminal_dialog_click(t, "Temporary Memory ranges", "Add"); test_terminal_expect(t, "Inspect temporary Memory range");
    test_terminal_expect(t, "NOT AUTHORIZED"); test_terminal_expect(t, "Side effects: UNKNOWN");
    test_terminal_click(t, "Side effects"); test_terminal_expect(t, "Known side effects");
    test_terminal_send(t, "owner reviewed RAMx\177\r"); test_terminal_expect(t, "Side effects: owner reviewed RAM");
    test_terminal_click(t, "Authorize"); test_terminal_expect(t, "Authorize temporary Memory range?");
    test_terminal_expect(t, "owner reviewed RAM"); test_terminal_click(t, "Cancel");
    test_terminal_expect(t, "NOT AUTHORIZED");
    test_terminal_click(t, "Authorize"); test_terminal_click(t, "Authorize without reading");
    test_terminal_expect(t, "AUTHORIZED | temporary, this view only");
    /* A policy edit revokes consent and preserves the side-effect description. */
    test_terminal_click(t, "Policy: ordinary"); test_terminal_expect(t, "Policy: MMIO");
    test_terminal_expect(t, "NOT AUTHORIZED"); test_terminal_expect(t, "owner reviewed RAM");
    test_terminal_click(t, "Width:"); test_terminal_expect(t, "Width: 8 bits");
    test_terminal_click(t, "Policy: MMIO"); test_terminal_expect(t, "Policy: ordinary");
    test_terminal_resize(t, 20, 80); test_terminal_click(t, "Authorize");
    for (int i = 0; i < 8 && !test_terminal_find(t, "Authorize without reading", NULL, NULL); ++i) {
        test_terminal_click(t, "Next"); settle(t);
    }
    test_terminal_expect(t, "Authorize without reading"); test_terminal_click(t, "Authorize without reading");
    test_terminal_expect(t, "AUTHORIZED | temporary");
    test_terminal_resize(t, 44, 140);
    test_terminal_click(t, "Back"); test_terminal_click(t, "Back");
    test_terminal_menu_click(t, "Memory inspection options", "Edit selected row"); test_terminal_expect(t, "Review ordinary RAM edit");
    test_terminal_send(t, "\02541424344000000000000000000000000\r");
    test_terminal_expect(t, "[ Apply ]"); test_terminal_click(t, "Cancel");
    test_terminal_expect(t, "Memory inspection options");
    test_terminal_menu_click(t, "Memory inspection options", "Edit selected row"); test_terminal_expect(t, "Review ordinary RAM edit");
    test_terminal_send(t, "\02541424344000000000000000000000000\r"); test_terminal_expect(t, "[ Apply ]");
    test_terminal_send(t, "\r"); test_terminal_expect(t, "Memory write acknowledged");
    pane_click(t, "Refresh", 0, true); test_terminal_expect(t, "4241 4443");
    pane_click(t, "Options", 0, true); test_terminal_menu_click(t, "Memory inspection options", "Temporary ranges");
    test_terminal_click(t, "1: 0x"); test_terminal_click(t, "Authorize"); test_terminal_click(t, "Authorize without reading");
    test_terminal_click(t, "Back"); test_terminal_click(t, "Back");
    test_terminal_menu_click(t, "Memory inspection options", "Edit selected row"); test_terminal_expect(t, "Review ordinary RAM edit");
    test_terminal_send(t, "\02554484520425547474552204d454d4f52\r"); test_terminal_expect(t, "[ Apply ]");
    test_terminal_click(t, "Apply"); test_terminal_expect(t, "Memory write acknowledged");
    pane_click(t, "Refresh", 0, true); test_terminal_expect(t, "4854 2045");
    pane_click(t, "Options", 0, true); test_terminal_menu_click(t, "Memory inspection options", "Temporary ranges");
    test_terminal_click(t, "1: 0x");
    test_terminal_click(t, "Revoke"); test_terminal_expect(t, "NOT AUTHORIZED");
    test_terminal_send(t, "\033"); test_terminal_expect(t, "Temporary Memory ranges");
    test_terminal_resize(t, 44, 140);
    test_terminal_click(t, "Back"); test_terminal_expect(t, "Memory inspection options");
}
int main(int argc, char **argv)
{
    CHECK(argc == 3); TestTerminal t; start(&t, argv[1]);
    test_terminal_expect(&t, "Native Linux"); test_terminal_send(&t, "\r");
    test_terminal_expect(&t, "Executable / ELF"); test_terminal_send(&t, "\t\025"); test_terminal_send(&t, argv[2]);
    test_terminal_click(&t, "Review session"); test_terminal_click(&t, "Start native");
    test_terminal_expect(&t, "LIVE | Loaded"); test_terminal_lower(&t, 2, true); test_terminal_click_input(&t, "Send");
    test_terminal_send(&t, "start\r"); test_terminal_console_authorize(&t, false); test_terminal_expect(&t, "LIVE | registers");
    test_terminal_lower(&t, 0, true);
    test_terminal_expect(&t, "Enter memory address...");
    test_terminal_click_input(&t, "Go");
    test_terminal_send(&t, "x"); settle(&t);
    CHECK(!test_terminal_find(&t, "Enter memory address...", NULL, NULL));
    test_terminal_send(&t, "\177");
    test_terminal_expect(&t, "Enter memory address...");

    test_terminal_expect(&t, "Enter an address above");
    CHECK(!test_terminal_find(&t, "Read memory", NULL, NULL));
    address(&t, 0, "&memory_buffer"); test_terminal_expect(&t, "54 48 45 20");
    test_terminal_expect(&t, "Go");
    pane_click(&t, "54 48 45 20", 0, false);
    for (int i = 0; i < 20; ++i) { test_terminal_send(&t, "\033OC"); }
    test_terminal_expect(&t, "THE BUGGER MEMOR"); test_terminal_expect(&t, "Go");
    for (int i = 0; i < 20; ++i) { test_terminal_send(&t, "\033OD"); }
    test_terminal_expect(&t, "54 48 45 20");
    unsigned long long top_address = first_memory_address(&t);
    int memory_x, memory_y; CHECK(test_terminal_find(&t, "Memory  Stack", &memory_x, &memory_y));
    char wheel[64]; (void)snprintf(wheel, sizeof wheel, "\033[<65;%d;%dM", memory_x + 2, memory_y + 5);
    test_terminal_send(&t, wheel); settle(&t);
    unsigned long long scrolled_address = first_memory_address(&t);
    CHECK(scrolled_address > top_address);
    pane_click(&t, "Options", 0, true); test_terminal_expect(&t, "Memory inspection options");
    test_terminal_click(&t, "Cycle grouping");
    CHECK(!test_terminal_find(&t, "Memory inspection options", NULL, NULL));
    CHECK(first_memory_address(&t) == scrolled_address);
    (void)snprintf(wheel, sizeof wheel, "\033[<64;%d;%dM", memory_x + 2, memory_y + 5);
    test_terminal_send(&t, wheel); settle(&t);
    CHECK(first_memory_address(&t) == top_address);
    pane_click(&t, "Options", 0, true); test_terminal_expect(&t, "grouping 2B");
    ranges(&t);
    test_terminal_click(&t, "Byte count"); test_terminal_expect(&t, "Memory byte count");
    test_terminal_send(&t, "\0251025\r"); test_terminal_expect(&t, "Enter a byte count from 1 to 1024.");
    test_terminal_send(&t, "\0251024\r"); test_terminal_expect(&t, "requested range 1024 bytes");
    test_terminal_click(&t, "Back"); pane_click(&t, "Refresh", 0, true); test_terminal_expect(&t, "4854 2045");
    browse(&t);
    /* Add a second Memory instance in the lower-middle pane. Its menu and
     * configuration are local; the first Memory pane remains unchanged. */
    test_terminal_lower(&t, 1, true);
    pane_click(&t, "Locals", 1, false); pane_click(&t, "...", 1, true);
    pane_click(&t, "Memory", 1, false); address(&t, 1, "&memory_other");
    test_terminal_expect(&t, "49 4e 44 45"); test_terminal_expect(&t, "4854 2045");
    pane_click(&t, "Address", 1, false); test_terminal_send(&t, "\025&memory_other");
    pane_click(&t, "Go", 1, false); test_terminal_expect(&t, "49 4e 44 45");
    pane_click(&t, "Address", 0, false); test_terminal_send(&t, "\025unsubmitted_draft"); settle(&t);
    pane_click(&t, "Stack", 0, false); pane_click(&t, "Memory", 0, false);
    test_terminal_expect(&t, "unsubmitted_draft"); test_terminal_expect(&t, "49 4e 44 45");
    address(&t, 1, "0x1"); test_terminal_expect(&t, "STALE | "); test_terminal_expect(&t, "49 4e 44 45");
    pane_click(&t, "Address", 1, false);
    test_terminal_send(&t, "\025memory_checkpoint()\r"); test_terminal_expect(&t, "Use an address, &buffer");
    CHECK(!test_terminal_find(&t, "Read memory", NULL, NULL));
    test_terminal_send(&t, "\033"); test_terminal_expect(&t, "4854 2045");
    test_terminal_resize(&t, 24, 80); test_terminal_expect(&t, "Memory");
    test_terminal_resize(&t, 44, 140); test_terminal_expect(&t, "4854 2045");
    test_terminal_send(&t, "\021"); test_terminal_expect(&t, "Terminate the launched program");
    test_terminal_click(&t, "Close session"); test_terminal_stop(&t, 0);
    puts(getenv("TB_MEMORY_TEST_TMUX") ? "PASS M10 real tmux live Memory inline entry/Go, keyboard/wheel browsing, pane independence, errors and resize/cleanup" :
         "PASS M10 persistent inline Address/Enter/Go, hex/ASCII, bounded keyboard/wheel browsing, independent drafts/settings, errors, retained snapshot and resize");
    return EXIT_SUCCESS;
}
