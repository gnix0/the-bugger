#include "symbol/native_process.h"
#include "../support/check.h"

#include <dirent.h>
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>

static const char *kernel_release;
static const char *kernel_name;

int __real_uname(struct utsname *system);
int __wrap_uname(struct utsname *system);

int __wrap_uname(struct utsname *system)
{
    int result = __real_uname(system);
    if (!result && kernel_release) {
        CHECK(strlen(kernel_release) < sizeof(system->release));
        strcpy(system->release, kernel_release);
        if (kernel_name) {
            CHECK(strlen(kernel_name) < sizeof(system->sysname));
            strcpy(system->sysname, kernel_name);
        }
    }
    return result;
}


static void kernel_profile(void)
{
    static const struct {
        const char *release;
        bool        supported;
    } cases[] = {
        {
            .release   = "6.10.14",
            .supported = false
        },
        {
            .release   = "6.11.0",
            .supported = false
        },
        {
            .release   = "6.12.99-backport",
            .supported = false
        },
        {
            .release   = "6.13.0",
            .supported = true
        },
        {
            .release   = "6.13.1-local",
            .supported = true
        },
        {
            .release   = "7.3.6-arch1-2",
            .supported = true
        },
        {
            .release   = "6.13.0-rc1",
            .supported = false
        },
        {
            .release   = "6.13",
            .supported = false
        },
        {
            .release   = "6.13.x",
            .supported = false
        },
        {
            .release   = "6.13.0bad",
            .supported = false
        },
        {
            .release   = "999999999999999999999.0.0",
            .supported = false
        },
        {
            .release   = "",
            .supported = false
        }
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        TbSymbolBudget_t account;
        CHECK(tb_symbol_budget_init(&account, 1024 * 1024));
        TbSymbolNativeProcess_t *process = tb_symbol_native_process_create(getpid(), &account);
        CHECK(process);
        kernel_release = cases[i].release;
        CHECK(tb_symbol_native_process_step(process, 64) ==
            (cases[i].supported ? TB_SYMBOL_PENDING : TB_SYMBOL_UNSUPPORTED));
        tb_symbol_native_process_destroy(process);
        CHECK(!account.used);
    }
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 1024 * 1024));
    TbSymbolNativeProcess_t *process = tb_symbol_native_process_create(getpid(), &account);
    CHECK(process);
    kernel_release = "7.3.6";
    kernel_name = "Other";
    CHECK(tb_symbol_native_process_step(process, 64) == TB_SYMBOL_UNSUPPORTED);
    tb_symbol_native_process_destroy(process);
    CHECK(!account.used);
    kernel_release = NULL;
    kernel_name = NULL;
}


static size_t descriptors(void)
{
    DIR *directory = opendir("/proc/self/fd");
    CHECK(directory);
    size_t count = 0;
    while (readdir(directory))
        ++count;
    CHECK(closedir(directory) == 0);
    return count;
}


static TbSymbolOutcome_e complete(TbSymbolNativeProcess_t *process, size_t slice)
{
    TbSymbolOutcome_e outcome;
    uint64_t progress = 0;
    unsigned steps = 0;
    do {
        outcome = tb_symbol_native_process_step(process, slice);
        CHECK(tb_symbol_native_process_progress(process) >= progress);
        progress = tb_symbol_native_process_progress(process);
        CHECK(++steps < 100000);
    } while (outcome == TB_SYMBOL_PENDING);
    return outcome;
}


static void metadata(void)
{
    size_t before = descriptors();
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 1024 * 1024));
    TbSymbolNativeProcess_t *process = tb_symbol_native_process_create(getpid(), &account);
    CHECK(process);
    TbSymbolNativeProcessView_t view = {0};
    CHECK(!tb_symbol_native_process_view(process, &view));
    CHECK(complete(process, 64) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_native_process_view(process, &view));
    CHECK(view.pid == getpid() && tb_symbol_native_maps_valid(view.maps));
    CHECK(view.descriptor >= 0 && (fcntl(view.descriptor, F_GETFD) & FD_CLOEXEC));
    CHECK(view.entry && view.program_headers && view.program_count && view.page_bytes);
    CHECK((view.page_bytes & (view.page_bytes - 1)) == 0);

    struct stat current;
    CHECK(stat("/proc/self/exe", &current) == 0);
    CHECK(view.executable.key.device == (uint64_t)current.st_dev);
    CHECK(view.executable.key.inode == (uint64_t)current.st_ino);
    CHECK(view.executable.bytes == (uint64_t)current.st_size);
    CHECK(tb_symbol_native_process_step(process, 65536) == TB_SYMBOL_SUCCESS);
    tb_symbol_native_process_destroy(process);
    CHECK(account.used == 0 && descriptors() == before);
}


static void cancellation(void)
{
    size_t before = descriptors();
    for (unsigned stop = 0; stop < 96; ++stop) {
        TbSymbolBudget_t account;
        CHECK(tb_symbol_budget_init(&account, 1024 * 1024));
        TbSymbolNativeProcess_t *process = tb_symbol_native_process_create(getpid(), &account);
        CHECK(process);
        for (unsigned i = 0; i < stop; ++i) {
            TbSymbolOutcome_e outcome = tb_symbol_native_process_step(process, 64);
            CHECK(outcome == TB_SYMBOL_PENDING || outcome == TB_SYMBOL_SUCCESS);
        }
        tb_symbol_native_process_destroy(process);
        CHECK(account.used == 0 && descriptors() == before);
    }
}


static void exhaustion(void)
{
    size_t before = descriptors();
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 1));
    CHECK(!tb_symbol_native_process_create(getpid(), &account) && !account.used);
    CHECK(tb_symbol_budget_init(&account, 1024 * 1024));
    CHECK(!tb_symbol_native_process_create(1, &account) && !account.used);

    TbSymbolNativeProcess_t *process = tb_symbol_native_process_create(getpid(), &account);
    CHECK(process);
    account.limit = account.used;
    CHECK(complete(process, 65536) == TB_SYMBOL_RESOURCE_FAILURE);
    TbSymbolNativeProcessView_t view;
    CHECK(!tb_symbol_native_process_view(process, &view));
    tb_symbol_native_process_destroy(process);
    CHECK(!account.used && descriptors() == before);
}


static void exited_process(void)
{
    size_t before = descriptors();
    pid_t child = fork();
    CHECK(child >= 0);
    if (!child) {
        (void)raise(SIGSTOP);
        _exit(0);
    }
    int status;
    CHECK(waitpid(child, &status, WUNTRACED) == child && WIFSTOPPED(status));
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 1024 * 1024));
    TbSymbolNativeProcess_t *process = tb_symbol_native_process_create(child, &account);
    CHECK(process);
    CHECK(tb_symbol_native_process_step(process, 64) == TB_SYMBOL_PENDING);
    CHECK(kill(child, SIGKILL) == 0 && waitpid(child, &status, 0) == child);
    CHECK(complete(process, 64) == TB_SYMBOL_STALE);
    TbSymbolNativeProcessView_t view;
    CHECK(!tb_symbol_native_process_view(process, &view));
    tb_symbol_native_process_destroy(process);
    CHECK(!account.used && descriptors() == before);
}


int main(void)
{
    kernel_profile();
    metadata();
    cancellation();
    exhaustion();
    exited_process();
    puts("PASS bounded native process metadata, pidfd exit rejection, cancellation and accounting");
    return 0;
}
