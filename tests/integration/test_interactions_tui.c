#define _POSIX_C_SOURCE 200809L /* NOLINT(bugprone-reserved-identifier) -- POSIX terminal fixture. */
#include "../support/terminal.h"
#include "../support/check.h"

#include <errno.h>
#include <signal.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static char socket_name[80];
static char configuration[] = "/tmp/the-bugger-interactions-XXXXXX";


static void cleanup(void)
{
    if (!*socket_name)
        return;

    pid_t child = fork();
    if (!child) {
        if (!freopen("/dev/null", "w", stderr))
            _exit(127);
        execlp("tmux", "tmux", "-L", socket_name, "kill-server", (char *)NULL);
        _exit(127);
    }
    if (child > 0) {
        while (waitpid(child, NULL, 0) < 0 && errno == EINTR) { }
    }
    (void)unlink(configuration);
}


static void start(TestTerminal *term, const char *binary, bool demo)
{
    if (getenv("TB_INTERACTIONS_TMUX")) {
        (void)snprintf(socket_name, sizeof(socket_name), "the-bugger-interactions-%ld", (long)getpid());
        memcpy(configuration, "/tmp/the-bugger-interactions-XXXXXX", sizeof(configuration));
        int descriptor = mkstemp(configuration);
        CHECK(descriptor >= 0);
        const char config[] = "set -g mouse on\nset -g status off\nset -g default-terminal tmux-256color\n";
        CHECK(write(descriptor, config, sizeof(config) - 1) == (ssize_t)sizeof(config) - 1);
        CHECK(close(descriptor) == 0 && unsetenv("TMUX") == 0);
        char *args[] = {"tmux", "-L", socket_name, "-f", configuration, "new-session", "-s", "ui",
                        (char *)binary, demo ? "--demo" : NULL, NULL};
        test_terminal_start_argv(term, args, "xterm-256color", false);
    } else if (demo) {
        test_terminal_start(term, binary, "xterm-256color", false);
    } else {
        char *args[] = {(char *)binary, NULL};
        test_terminal_start_argv(term, args, "xterm-256color", false);
    }
    test_terminal_expect(term, "Start a debugging session");
    if (demo) {
        test_terminal_send(term, "\r\t\t\t\t\t\r");
        test_terminal_expect(term, "Review session preview");
        test_terminal_send(term, "\r");
        test_terminal_expect(term, "DEMO | Paused");
    }
}


static void keys(TestTerminal *term, const char *input, const char *expected)
{
    fprintf(stderr, "Interaction: %s\n", expected);
    test_terminal_send(term, input);
    test_terminal_expect(term, expected);
}


static void selected(const TestTerminal *term, const char *view)
{
    for (int row = 0; row < term->rows - 2; ++row) {
        const char *label = strstr(term->cells[row], view);
        if (label && label > term->cells[row] &&
            (label[-1] == '*' || (label > term->cells[row] + 1 && label[-2] == '*')))
            return;
    }
    fprintf(stderr, "Expected content selection in %s\n", view);
    for (int row = 0; row < term->rows; ++row)
        fprintf(stderr, "%s\n", term->cells[row]);
    CHECK(false);
}


static void demo_navigation(const char *binary)
{
    TestTerminal term;
    start(&term, binary, true);
    keys(&term, "\033OP", "Keyboard and interaction help");
    test_terminal_expect(&term, "Content / controls: F2");
    keys(&term, "\033", "DEMO | Paused");
    keys(&term, "\033[1;5C", "Disassembly"); /* Controls also have a pane route. */
    keys(&term, "\033OQ", "CONTENT FOCUS");
    selected(&term, "Disassembly");
    keys(&term, "\033[1;5D", "CONTENT FOCUS");
    selected(&term, "Source");
    int source_x, source_y;
    CHECK(test_terminal_find(&term, "Source", &source_x, &source_y));
    char right_click[80];
    (void)snprintf(right_click, sizeof(right_click), "\033[<2;%d;%dM", source_x + 8, source_y + 4);
    keys(&term, right_click, "Source row actions");
    keys(&term, "\033", "CONTENT FOCUS");
    unsigned clears = term.full_clears;
    unsigned outside = term.unsynchronized_writes;
    for (int round = 0; round < 40; ++round)
        test_terminal_send(&term, "\033OB\033OA");
    keys(&term, "\033OP", "Keyboard and interaction help");
    keys(&term, "\033", "CONTENT FOCUS");
    CHECK(term.full_clears == clears);
    if (!getenv("TB_INTERACTIONS_TMUX"))
        CHECK(term.unsynchronized_writes == outside);
    keys(&term, "\033[21;2~", "Source row actions");
    keys(&term, "\033", "CONTENT FOCUS");
    selected(&term, "Source");
    keys(&term, "\033OS", "PEEK");
    selected(&term, "Memory");
    keys(&term, "\033", "CONTENT FOCUS");
    selected(&term, "Source");
    CHECK(!test_terminal_find(&term, "HEX bytes / ASCII", NULL, NULL));

    const int widths[] = {100, 80, 140, 80, 100};
    for (size_t i = 0; i < sizeof(widths) / sizeof(widths[0]); ++i) {
        test_terminal_resize(&term, i % 2 ? 20 : 44, widths[i]);
        test_terminal_expect(&term, "CONTENT FOCUS");
        selected(&term, "Source");
        keys(&term, "\033OQ", "Controls");
        keys(&term, "\033[1;5C", "Controls");
        keys(&term, "\033OQ", "CONTENT FOCUS");
        selected(&term, widths[i] > 80 ? "Disassembly" : "Source");
        keys(&term, "\033[1;5D", "CONTENT FOCUS");
        selected(&term, "Source");
        keys(&term, "\0333", "PEEK");
        selected(&term, "Console");
        keys(&term, "\033", "CONTENT FOCUS");
        selected(&term, "Source");
    }
    keys(&term, "\033[21;2~", "Source row actions");
    test_terminal_click(&term, "Pane controls / resize / docking");
    test_terminal_expect(&term, "PANE ACTIONS");
    test_terminal_click(&term, "Expand / minimize lower partner");
    test_terminal_expect(&term, "Memory");
    keys(&term, "\033OQ", "Controls");
    test_terminal_send(&term, "\021");
    test_terminal_stop(&term, 0);
    puts("PASS keyboard pane entry/navigation, row-menu restoration and temporary docks across responsive layouts");
}


static void settle(TestTerminal *term)
{
    for (int i = 0; i < 8; ++i)
        test_terminal_pump(term, 5);
}


static bool focused(const TestTerminal *term, const char *label)
{
    for (int row = 0; row < term->rows; ++row) {
        const char *at = term->cells[row];
        while ((at = strstr(at, label)) != NULL) {
            int column = (int)(at - term->cells[row]);
            if (term->underline[row][column] || term->inverse[row][column])
                return true;
            ++at;
        }
    }
    return false;
}


static void keyboard_control(TestTerminal *term, const char *label)
{
    settle(term);
    for (int i = 0; i < 200; ++i) {
        if (focused(term, label)) {
            test_terminal_send(term, "\r");
            settle(term);
            return;
        }
        test_terminal_send(term, "\t");
        settle(term);
    }
    fprintf(stderr, "No keyboard route to %s\n", label);
    for (int row = 0; row < term->rows; ++row)
        fprintf(stderr, "%s\n", term->cells[row]);
    CHECK(false);
}


static void native_workflow(const char *binary, const char *fixture)
{
    TestTerminal term;
    start(&term, binary, false);
    keys(&term, "\r", "Executable / ELF");
    test_terminal_send(&term, "\t\025");
    test_terminal_send(&term, fixture);
    keyboard_control(&term, "Review session");
    test_terminal_expect(&term, "Review native session");
    keyboard_control(&term, "Start native");
    test_terminal_expect(&term, "LIVE | Loaded");
    keys(&term, "6", "Console");
    for (int i = 0; i < 200; ++i) {
        int x, y;
        settle(&term);
        if (test_terminal_input(&term, "Send", &x, &y) && term.x == x && term.y == y)
            break;
        test_terminal_send(&term, "\t");
        CHECK(i < 199);
    }
    keys(&term, "start\r", "Guarded installations: 0");
    test_terminal_console_authorize(&term, true);
    test_terminal_expect(&term, "LIVE | Stopped");
    keys(&term, "\0335", "Locals");
    keyboard_control(&term, "Watches");
    keyboard_control(&term, "+ Watch");
    keys(&term, "&main\r", "READ REQUIRED");
    keys(&term, "\033OQ", "CONTENT FOCUS");
    selected(&term, "Watches");
    keys(&term, "\033[21;2~", "Watches row actions");
    test_terminal_expect(&term, "[unavailable]");
    for (int i = 0; i < 5; ++i)
        test_terminal_send(&term, "\033OB");
    keys(&term, "\r", "Copy to Memory draft (no access)");
    keys(&term, "\r", "Memory draft prepared");
    int x, y;
    CHECK(test_terminal_input(&term, "Go", &x, &y));
    CHECK(strstr(term.cells[y], "&main"));
    CHECK(!test_terminal_find(&term, "0x00000000", NULL, NULL));
    keys(&term, "rf", "&mainrf"); /* Accelerator letters stay literal in fields. */
    keys(&term, "\025", "Enter memory address...");
    keys(&term, "\0335\033OQ", "CONTENT FOCUS");
    selected(&term, "Watches");
    keys(&term, "i", "Cached details / safety and provenance");
    test_terminal_expect(&term, "Unread or stale");
    keys(&term, "\033[6~", "Cached details / safety and provenance");
    keys(&term, "\033", "CONTENT FOCUS");
    selected(&term, "Watches");
    test_terminal_expect(&term, "READ REQUIRED");
    keys(&term, "\033[21;2~", "Watches row actions");
    keys(&term, "\033[15~", "Running");
    keys(&term, "r", "The selected content changed");
    keys(&term, "\033[17~", "Stopped");
    keys(&term, "\033", "CONTENT FOCUS");
    keys(&term, "\0334\033OQ", "CONTENT FOCUS");
    selected(&term, "Memory");
    keys(&term, "a", "Temporary Memory ranges");
    keys(&term, "\033", "CONTENT FOCUS");
    keys(&term, "\021", "Quit application?");
    keyboard_control(&term, "Close session");
    test_terminal_stop(&term, 0);
    puts("PASS keyboard-only native launch, unread Watches, inert transfers, literal fields, safety details and access review");
}


int main(int argc, char **argv)
{
    CHECK(argc == 3 && atexit(cleanup) == 0);
    demo_navigation(argv[1]);
    cleanup();
    native_workflow(argv[1], argv[2]);
    return EXIT_SUCCESS;
}
