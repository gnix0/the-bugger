#define _POSIX_C_SOURCE 200809L /* NOLINT(bugprone-reserved-identifier) -- Private terminal fixtures. */
#include "../support/check.h"
#include "tui/preferences.h"
#include "../support/terminal.h"

#include <string.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <poll.h>
#include <time.h>
#include <errno.h>
#include <sys/wait.h>

static bool keyboard;
static bool vim;
static bool multiplexing;
static char socket_name[80];


static void cleanup_tmux(void)
{
    if (!*socket_name)
        return;

    pid_t child = fork();
    if (!child) {
        execlp("tmux", "tmux", "-L", socket_name, "kill-server", (char *)NULL);
        _exit(127);
    }
    if (child > 0) {
        while (waitpid(child, NULL, 0) < 0 && errno == EINTR) { }
    }
}


static void settle(TestTerminal *terminal, unsigned frames)
{
    struct timespec started;
    CHECK(!clock_gettime(CLOCK_MONOTONIC, &started));
    for (;;) {
        struct timespec now;
        CHECK(!clock_gettime(CLOCK_MONOTONIC, &now) && now.tv_sec - started.tv_sec < 3);
        /* tmux composes its own client output instead of forwarding the inner
         * synchronized-update markers. Wait for a complete, quiet VT stream. */
        bool complete = multiplexing ? terminal->output_length && !terminal->escape
                                     : terminal->synchronized_frames >= frames;
        if (complete && !terminal->synchronized_update) {
            struct pollfd descriptor = {
                .fd     = terminal->master,
                .events = POLLIN,
            };
            int ready = poll(&descriptor, 1, multiplexing ? 50 : 20);
            CHECK(ready >= 0);
            if (!ready)
                return;
        }
        test_terminal_pump(terminal, 20);
    }
}


static void choose(TestTerminal *terminal, const char *label)
{
    if (!keyboard) {
        test_terminal_click(terminal, label);
        return;
    }
    settle(terminal, terminal->synchronized_frames ? terminal->synchronized_frames : 1);
    for (unsigned i = 0; i < 256; ++i) {
        for (int row = 0; row < terminal->rows; ++row) {
            const char *at = strstr(terminal->cells[row], label);
            if (!at)
                continue;
            int  column = (int)(at - terminal->cells[row]);
            bool launcher =
                column >= 6 && terminal->cells[row][column - 6] == '>' &&
                (!strcmp(label, "Linux application") || !strcmp(label, "Embedded target - OpenOCD") ||
                 !strcmp(label, "Connect to GDB server"));
            bool tab = !strcmp(label, "Watches") || !strcmp(label, "Symbols");
            bool focused = tab ? terminal->inverse[row][column]
                               : terminal->underline[row][column] || terminal->inverse[row][column];
            if (launcher || focused) {
                unsigned frames = terminal->synchronized_frames;
                test_terminal_send(terminal, "\r");
                settle(terminal, frames + 1);
                return;
            }
        }
        unsigned frames = terminal->synchronized_frames;
        test_terminal_send(terminal, "\t");
        settle(terminal, frames + 1);
    }
    fprintf(stderr, "No keyboard control: %s\n", label);
    for (int row = 0; row < terminal->rows; ++row)
        fprintf(stderr, "%s\n", terminal->cells[row]);
    CHECK(false);
}


static void menu(TestTerminal *terminal, const char *title, const char *label)
{
    if (keyboard)
        choose(terminal, label);
    else
        test_terminal_menu_click(terminal, title, label);
}


static void type(TestTerminal *terminal, const char *text)
{
    if (vim)
        test_terminal_send(terminal, "i");
    test_terminal_send(terminal, "\025");
    test_terminal_send(terminal, text);
    test_terminal_send(terminal, "\r");
}


static void no_target_access(const char *path, off_t begin)
{
    int         descriptor = open(path, O_RDONLY | O_CLOEXEC);
    struct stat info;
    CHECK(descriptor >= 0 && !fstat(descriptor, &info) && info.st_size >= begin);
    CHECK(info.st_size - begin < 128 * 1024 && lseek(descriptor, begin, SEEK_SET) == begin);
    size_t bytes = (size_t)(info.st_size - begin);
    char  *text  = calloc(bytes + 1, 1);
    CHECK(text && read(descriptor, text, bytes) == (ssize_t)bytes && !close(descriptor));
    const char *const forbidden[] = {"-var-create",
                                     "-var-update",
                                     "-var-list-children",
                                     "-data-evaluate-expression",
                                     "-data-read-memory",
                                     "-data-write-memory",
                                     "-exec-",
                                     "-interpreter-exec",
                                     "-symbol-info-",
                                     "-symbol-list-lines"};
    for (size_t i = 0; i < sizeof(forbidden) / sizeof(forbidden[0]); ++i) {
        if (strstr(text, forbidden[i]))
            fprintf(stderr, "Unexpected Symbol UI debugger traffic: %s\n", text);
        CHECK(!strstr(text, forbidden[i]));
    }
    free(text);
}


static void options(TestTerminal *terminal)
{
    choose(terminal, "Options");
    test_terminal_expect(terminal, "Symbols: draft query controls");
}


static void artifacts(TestTerminal *terminal)
{
    options(terminal);
    menu(terminal, "Symbols: draft query controls", "Artifacts:");
    test_terminal_expect(terminal, "Open artifacts (frozen bytes)");
}


static void native_transfer(TestTerminal *terminal, bool offline)
{
    choose(terminal, "Symbols");
    options(terminal);
    menu(terminal, "Symbols: draft query controls", "Selected data to native Watch intent");
    test_terminal_expect(terminal, "Copy to Watches draft");
    settle(terminal, terminal->synchronized_frames);
    const char *destination = test_terminal_find(terminal, "Use pane", NULL, NULL)
                                  ? "Use pane" : "Add destination tab";
    menu(terminal, "Copy to Watches draft", destination);
    test_terminal_expect(terminal, "Unread");
    if (offline)
        test_terminal_expect(terminal, "Native Watch intent");
    if (keyboard) {
        test_terminal_expect(terminal, "CONTENT FOCUS");
        test_terminal_send(terminal, "\033[19~");
        test_terminal_expect(terminal, "Watches row actions");
        menu(terminal, "Watches row actions", "Copy native object storage to Memory draft");
        test_terminal_expect(terminal, "Copy to Memory draft");
        settle(terminal, terminal->synchronized_frames);
        const char *memory = test_terminal_find(terminal, "Replace draft in", NULL, NULL)
            ? "Replace draft in" : "Use pane";
        menu(terminal, "Copy to Memory draft", memory);
        test_terminal_expect(terminal, "Native draft C");
        choose(terminal, "Watches");
        test_terminal_send(terminal, "\033OQ\033[19~");
        test_terminal_expect(terminal, "Watches row actions");
        menu(terminal, "Watches row actions", "Remove selected watch");
        test_terminal_expect(terminal, "Add a watch; Read requests its value.");
        return;
    } else {
        int tab_x;
        int tab_y;
        CHECK(test_terminal_find(terminal, "Watches", &tab_x, &tab_y));
        int x = -1;
        int y = -1;
        const char *edge = strstr(terminal->cells[tab_y] + tab_x, "...");
        CHECK(edge);
        int right = (int)(edge - terminal->cells[tab_y]);
        for (int row = tab_y + 1; row < terminal->rows - 2; ++row) {
            const char *found = strstr(terminal->cells[row] + tab_x, "Actions");
            if (found && found - terminal->cells[row] < right) {
                x = (int)(found - terminal->cells[row]);
                y = row;
            }
        }
        CHECK(x >= 0 && y >= 0);
        char click[80];
        (void)snprintf(click, sizeof(click), "\033[<0;%d;%dM\033[<0;%d;%dm", x + 1, y + 1, x + 1, y + 1);
        test_terminal_send(terminal, click);
    }
    test_terminal_expect(terminal, "Locals / Watches inspection");
    menu(terminal, "Locals / Watches inspection", "Remove selected watch");
    test_terminal_expect(terminal, "Add a watch; Read requests its value.");
}


static void native_memory_transfer(TestTerminal *terminal)
{
    choose(terminal, "Symbols");
    options(terminal);
    menu(terminal, "Symbols: draft query controls", "Selected data to Memory draft");
    test_terminal_expect(terminal, "Copy to Memory draft");
    settle(terminal, terminal->synchronized_frames);
    const char *destination = test_terminal_find(terminal, "Replace draft in", NULL, NULL)
        ? "Replace draft in" : test_terminal_find(terminal, "Use pane", NULL, NULL)
            ? "Use pane" : "Add destination tab";
    menu(terminal, "Copy to Memory draft", destination);
    test_terminal_expect(terminal, "Native draft C");
    test_terminal_resize(terminal, 20, 80);
    test_terminal_resize(terminal, 50, 180);
    test_terminal_expect(terminal, "Native draft C");
}


static int native_source_ui(char **arguments)
{
    TestTerminal terminal;
    char *const command[] = {arguments[1], NULL};
    test_terminal_start_argv(&terminal, command, "xterm-256color", false);
    test_terminal_resize(&terminal, 50, 180);
    choose(&terminal, "Linux application");
    test_terminal_expect(&terminal, "Executable / ELF");
    test_terminal_send(&terminal, "\t\025");
    test_terminal_send(&terminal, arguments[2]);
    choose(&terminal, "Review session");
    choose(&terminal, "Start native");
    test_terminal_expect(&terminal, "LIVE | Loaded");
    test_terminal_lower(&terminal, 2, true);
    choose(&terminal, "Breakpoints");
    choose(&terminal, "Manage");
    choose(&terminal, "Add code breakpoint");
    type(&terminal, "main");
    test_terminal_expect(&terminal, "main");
    choose(&terminal, "Continue");
    test_terminal_expect(&terminal, "symbol_result =");
    choose(&terminal, "Symbols");
    artifacts(&terminal);
    menu(&terminal, "Open artifacts (frozen bytes)", "Open artifact...");
    type(&terminal, arguments[2]);
    for (unsigned i = 0; i < 200; ++i)
        test_terminal_pump(&terminal, 10);
    choose(&terminal, "Draft:");
    type(&terminal, "main");
    test_terminal_expect(&terminal, "/ 1 | ready");
    options(&terminal);
    menu(&terminal, "Symbols: draft query controls", "Bind selected image");
    test_terminal_expect(&terminal, "Native main-image binding validated");
    options(&terminal);
    menu(&terminal, "Symbols: draft query controls", "Details for selected");
    test_terminal_expect(&terminal, "Native symbol details");
    for (unsigned i = 0; i < 5; ++i)
        menu(&terminal, "Native symbol details", "Section:");
    test_terminal_expect(&terminal, "Source derivations");
    menu(&terminal, "Native symbol details", "Browse this exact recorded source");
    test_terminal_expect(&terminal, "OFFLINE SOURCE");
    choose(&terminal, "Source options");
    menu(&terminal, "Offline Source", "Toggle exact compiled breakpoint set");
    test_terminal_expect(&terminal, "No breakpoint has been installed");
    choose(&terminal, "[ Cancel ]");
    choose(&terminal, "Source options");
    menu(&terminal, "Offline Source", "Toggle exact compiled breakpoint set");
    test_terminal_expect(&terminal, "No breakpoint has been installed");
    choose(&terminal, "[ Use compiled line ]");
    test_terminal_expect(&terminal, "Exact compiled-location set prepared");
    for (unsigned i = 0; i < 200; ++i)
        test_terminal_pump(&terminal, 10);
    choose(&terminal, "Source options");
    menu(&terminal, "Offline Source", "Managed native breakpoint status");
    test_terminal_expect(&terminal, "Exact selected installation verified");
    choose(&terminal, "Back");
    choose(&terminal, "Source options");
    menu(&terminal, "Offline Source", "Toggle exact compiled breakpoint set");
    test_terminal_expect(&terminal, "Retiring exact compiled-location set");
    test_terminal_resize(&terminal, 20, 80);
    test_terminal_resize(&terminal, 50, 180);
    test_terminal_expect(&terminal, "OFFLINE SOURCE");
    test_terminal_send(&terminal, "\021");
    choose(&terminal, "Close session");
    test_terminal_stop(&terminal, 0);
    puts("PASS actual GDB native binding and asynchronous Source review/cancel/install/retirement UI");
    return 0;
}


int main(int argc, char **argv)
{
    CHECK(argc == 4);
    if (!strcmp(argv[3], "--native-source"))
        return native_source_ui(argv);
    multiplexing = getenv("TB_SYMBOL_UI_TMUX") != NULL;
    keyboard    = getenv("TB_SYMBOL_UI_KEYS") != NULL;
    vim         = getenv("TB_SYMBOL_UI_VIM") != NULL;
    char root[] = "/tmp/tb-symbol-ui-XXXXXX";
    CHECK(mkdtemp(root));
    CHECK(!setenv("XDG_CONFIG_HOME", root, 1) && !setenv("TB_TEST_CONFIG_HOME", root, 1));
    char *path = realpath(argv[2], NULL);
    CHECK(path);
    TbPreferences_t preferences;
    CHECK(tb_preferences_load(&preferences));
    preferences.keys[TB_BIND_ROW_MENU] = 8;
    CHECK(tb_preferences_save_input(&preferences, preferences.keys, vim));
    char image[256];
    (void)snprintf(image, sizeof(image), "%s/fixture with spaces.elf", root);
    CHECK(!symlink(path, image));
    TestTerminal terminal;
    char config_path[256];
    char *direct[] = {argv[1], NULL};
    char *multiplexed[] = {"tmux", "-L", socket_name, "-f", config_path,
                           "new-session", "-s", "symbols", argv[1], NULL};
    char **arguments = direct;
    if (multiplexing) {
        (void)snprintf(socket_name, sizeof(socket_name), "the-bugger-symbols-%ld", (long)getpid());
        (void)snprintf(config_path, sizeof(config_path), "%s/tmux.conf", root);
        int descriptor = open(config_path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
        const char config[] = "set -g mouse on\nset -g status off\nset -g default-terminal tmux-256color\n";
        CHECK(descriptor >= 0 &&
              write(descriptor, config, sizeof(config) - 1) == (ssize_t)sizeof(config) - 1);
        CHECK(!close(descriptor) && !unsetenv("TMUX") && !atexit(cleanup_tmux));
        arguments = multiplexed;
    }
    test_terminal_start_argv(&terminal, arguments, "xterm-256color", false);
    test_terminal_resize(&terminal, 50, 180);
    choose(&terminal, "Offline artifacts");
    test_terminal_expect(&terminal, "Draft: <empty browse>");
    artifacts(&terminal);
    menu(&terminal, "Open artifacts (frozen bytes)", "Open artifact...");
    test_terminal_expect(&terminal, "complete absolute ELF path");
    type(&terminal, image);
    for (unsigned i = 0; i < 300; ++i)
        test_terminal_pump(&terminal, 10);
    choose(&terminal, "Draft:");
    test_terminal_expect(&terminal, "Search text");
    type(&terminal, "duplicate_countex\177r");
    test_terminal_expect(&terminal, "RETAINED METADATA");
    test_terminal_expect(&terminal, "duplicate_counter | ");
    test_terminal_expect(&terminal, "/ 2 | ready");
    options(&terminal);
    menu(&terminal, "Symbols: draft query controls", "Details for selected");
    test_terminal_expect(&terminal, "Native symbol details");
    test_terminal_expect(&terminal, "METADATA ONLY");
    for (unsigned i = 0; i < 5; ++i)
        menu(&terminal, "Native symbol details", "Section:");
    test_terminal_expect(&terminal, "Source derivations");
    menu(&terminal, "Native symbol details", "Browse this exact recorded source");
    test_terminal_expect(&terminal, "OFFLINE SOURCE");
    test_terminal_expect(&terminal, "duplicate_counter =");
    if (keyboard) {
        test_terminal_send(&terminal, "\033OQ");
        test_terminal_expect(&terminal, "CONTENT FOCUS");
        test_terminal_send(&terminal, "\033OB\033OA");
        test_terminal_send(&terminal, "\033[19~");
        test_terminal_expect(&terminal, "Source row actions");
        test_terminal_send(&terminal, "\033");
        test_terminal_expect(&terminal, "CONTENT FOCUS");
        test_terminal_send(&terminal, "\033");
    }
    test_terminal_resize(&terminal, 20, 80);
    test_terminal_expect(&terminal, "OFFLINE SOURCE");
    test_terminal_resize(&terminal, 32, 110);
    test_terminal_expect(&terminal, "OFFLINE SOURCE");
    choose(&terminal, "Source options");
    test_terminal_expect(&terminal, "Offline Source");
    menu(&terminal, "Offline Source", "Close offline Source preview");
    test_terminal_resize(&terminal, 50, 180);
    /* Offline workspace never presents simulated values as debugger results. */
    test_terminal_expect(&terminal, "Offline workspace. Choose Symbols");
    native_transfer(&terminal, true);
    native_memory_transfer(&terminal);
    test_terminal_send(&terminal, "\021");
    test_terminal_stop(&terminal, 0);
    char trace[256];
    (void)snprintf(trace, sizeof(trace), "%s/mi.log", root);
    CHECK(!setenv("TB_FAKE_TRACE", trace, 1) && !setenv("TB_FAKE_MODE", "code", 1));
    test_terminal_start_argv(&terminal, arguments, "xterm-256color", false);
    test_terminal_resize(&terminal, 50, 180);
    choose(&terminal, "Linux application");
    test_terminal_send(&terminal, "\t");
    if (vim)
        test_terminal_send(&terminal, "i");
    test_terminal_send(&terminal, "\025");
    test_terminal_send(&terminal, path);
    /* Args, working directory and PID remain empty; choose the debugger field. */
    test_terminal_send(&terminal, "\t\t\t\t");
    if (vim)
        test_terminal_send(&terminal, "i");
    test_terminal_send(&terminal, "\025");
    test_terminal_send(&terminal, argv[3]);
    choose(&terminal, "Review session");
    choose(&terminal, "Start native");
    test_terminal_expect(&terminal, "LIVE | Loaded");
    for (unsigned i = 0; i < 100; ++i)
        test_terminal_pump(&terminal, 10);
    struct stat before;
    CHECK(!stat(trace, &before));
    choose(&terminal, "Symbols");
    test_terminal_expect(&terminal, "Draft: <empty browse>");
    artifacts(&terminal);
    menu(&terminal, "Open artifacts (frozen bytes)", "Open artifact...");
    type(&terminal, image);
    for (unsigned i = 0; i < 200; ++i)
        test_terminal_pump(&terminal, 10);
    choose(&terminal, "Draft:");
    type(&terminal, "duplicate_counter");
    test_terminal_expect(&terminal, "/ 2 | ready");
    options(&terminal);
    menu(&terminal, "Symbols: draft query controls", "Details for selected");
    test_terminal_expect(&terminal, "METADATA ONLY");
    for (unsigned i = 0; i < 5; ++i)
        menu(&terminal, "Native symbol details", "Section:");
    menu(&terminal, "Native symbol details", "Browse this exact recorded source");
    test_terminal_expect(&terminal, "OFFLINE SOURCE");
    choose(&terminal, "Source options");
    menu(&terminal, "Offline Source", "Close offline Source preview");
    native_transfer(&terminal, false);
    native_memory_transfer(&terminal);
    choose(&terminal, "Setup");
    choose(&terminal, "Save setup");
    choose(&terminal, "[ Save profile ]");
    test_terminal_expect(&terminal, "Profile field");
    type(&terminal, "native intent");
    test_terminal_expect(&terminal, "Save setup*");
    choose(&terminal, "Save setup");
    test_terminal_expect(&terminal, "native definitions will reload as UNREASSOCIATED");
    choose(&terminal, "[ Save setup ]");
    test_terminal_expect(&terminal, "Setup saved. Connection profile unchanged.");
    choose(&terminal, "[ Back ]");
    no_target_access(trace, before.st_size);
    test_terminal_send(&terminal, "\021");
    choose(&terminal, "Close session");
    test_terminal_stop(&terminal, 0);
    CHECK(!unlink(trace));
    test_terminal_start_argv(&terminal, arguments, "xterm-256color", false);
    test_terminal_resize(&terminal, 50, 180);
    choose(&terminal, "[ Config ]");
    choose(&terminal, "Profiles");
    choose(&terminal, "native intent");
    choose(&terminal, "Review session");
    choose(&terminal, "Start native");
    test_terminal_expect(&terminal, "Restore saved setup");
    choose(&terminal, "[ Start session ]");
    test_terminal_expect(&terminal, "LIVE | Loaded");
    for (unsigned i = 0; i < 100; ++i)
        test_terminal_pump(&terminal, 10);
    CHECK(!stat(trace, &before));
    choose(&terminal, "Setup");
    choose(&terminal, "Unresolved setup entries");
    choose(&terminal, "Review native intent");
    for (unsigned i = 0; i < 12 && !test_terminal_find(&terminal, "UNREASSOCIATED", NULL, NULL); ++i)
        choose(&terminal, "Next");
    test_terminal_expect(&terminal, "UNREASSOCIATED");
    choose(&terminal, "[ Back ]");
    choose(&terminal, "[ Back ]");
    choose(&terminal, "Symbols");
    options(&terminal);
    menu(&terminal, "Symbols: draft query controls", "Artifacts:");
    test_terminal_expect(&terminal, "No artifacts. Open explicitly");
    menu(&terminal, "Open artifacts (frozen bytes)", "Open artifact...");
    type(&terminal, image);
    for (unsigned i = 0; i < 200; ++i)
        test_terminal_pump(&terminal, 10);
    choose(&terminal, "Draft:");
    type(&terminal, "duplicate_counter");
    test_terminal_expect(&terminal, "/ 2 | ready");
    choose(&terminal, "Setup");
    choose(&terminal, "Unresolved setup entries");
    choose(&terminal, "Review native intent");
    for (unsigned i = 0; i < 12 && !test_terminal_find(&terminal, "Match current selection", NULL, NULL); ++i)
        choose(&terminal, "Next");
    choose(&terminal, "Match current selection");
    test_terminal_expect(&terminal, "MATCHED to a current explicit selection");
    for (unsigned i = 0; i < 12 && !test_terminal_find(&terminal, "Replace Memory draft", NULL, NULL); ++i)
        choose(&terminal, "Next");
    choose(&terminal, "Replace Memory draft");
    test_terminal_expect(&terminal, "Native draft C");
    no_target_access(trace, before.st_size);
    test_terminal_send(&terminal, "\021");
    choose(&terminal, "Close session");
    test_terminal_stop(&terminal, 0);
    CHECK(!unlink(trace) && !unsetenv("TB_FAKE_TRACE"));
    char profiles[4096];
    char profile_lock[4096];
    (void)snprintf(profiles, sizeof(profiles), "%s/profiles.json", preferences.directory);
    (void)snprintf(profile_lock, sizeof(profile_lock), "%s/.lock", preferences.directory);
    CHECK(!unlink(profiles) && !unlink(profile_lock));
    char lock[4096];
    (void)snprintf(lock, sizeof(lock), "%s/.preferences.lock", preferences.directory);
    CHECK(!unlink(image) && !unlink(preferences.path) && !unlink(lock) && !rmdir(preferences.directory));
    if (*socket_name)
        CHECK(!unlink(config_path));
    free(path);
    CHECK(!rmdir(root));
    puts("PASS explicit offline artifact/Search/details/Source UI, resize and confirmed exit cleanup");

    return 0;
}
