#include "symbol/native_process.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/utsname.h>
#include <sys/vfs.h>
#include <unistd.h>

typedef enum {
    PROCESS_KERNEL,
    PROCESS_PIN,
    PROCESS_ALIVE,
    PROCESS_DIRECTORY,
    PROCESS_EXECUTABLE,
    PROCESS_EXECUTABLE_STAT,
    PROCESS_EXECUTABLE_FILESYSTEM,
    PROCESS_MAPS_OPEN,
    PROCESS_MAPS_READ,
    PROCESS_MAPS_PARSE,
    PROCESS_MAPS_GROW,
    PROCESS_MAPS_COPY,
    PROCESS_MAPS_APPEND,
    PROCESS_MAPS_CLOSE,
    PROCESS_AUX_OPEN,
    PROCESS_AUX_READ,
    PROCESS_AUX_PARSE,
    PROCESS_REOPEN_CLOSE,
    PROCESS_REOPEN,
    PROCESS_RECHECK,
    PROCESS_FINAL_ALIVE,
    PROCESS_DONE
} ProcessPhase_e;

struct tb_symbol_native_process {
    TbSymbolBudget_t          *account;
    TbSymbolNativeProcessView_t view;
    TbSymbolNativeMap_t       *maps;
    TbSymbolNativeMap_t       *candidate;
    TbSymbolNativeMap_t        next;
    struct stat               initial;
    size_t                    capacity;
    size_t                    candidate_capacity;
    size_t                    copied;
    size_t                    used;
    size_t                    cursor;
    size_t                    line_bytes;
    size_t                    auxiliary_bytes;
    unsigned                  auxiliary_entries;
    unsigned                  auxiliary_fields;
    uint64_t                  progress;
    int                       pidfd;
    int                       directory;
    int                       stream;
    int                       reopened;
    int                       error;
    ProcessPhase_e            phase;
    TbSymbolOutcome_e         outcome;
    bool                      auxiliary_end;
    unsigned char             buffer[4096];
    unsigned char             line[TB_SYMBOL_NATIVE_MAP_LINE];
    unsigned char             auxiliary[16];
};

typedef struct {
    TbSymbolOutcome_e outcome;
    int               error;
} ProcessFailure_t;

static void fail(TbSymbolNativeProcess_t *process, ProcessFailure_t failure)
{
    process->outcome = failure.outcome;
    process->error   = failure.error;
    process->phase   = PROCESS_DONE;
}


static bool retryable(int error)
{
    return error == EINTR || error == EAGAIN;
}


static void system_failure(TbSymbolNativeProcess_t *process)
{
    int error = errno;
    if (retryable(error))
        return;

    TbSymbolOutcome_e outcome = TB_SYMBOL_OPERATIONAL_FAILURE;
    if (error == ENOMEM || error == EMFILE || error == ENFILE)
        outcome = TB_SYMBOL_RESOURCE_FAILURE;
    else if (error == ENOSYS || error == EOPNOTSUPP || error == EPERM || error == EACCES)
        outcome = TB_SYMBOL_UNSUPPORTED;
    else if (error == ESRCH || error == ENOENT)
        outcome = TB_SYMBOL_STALE;

    fail(process, (ProcessFailure_t) {
        .outcome = outcome,
        .error   = error
    });
}


/* Linux 6.11/6.12 briefly allowed writes to executing files. Restrict this
 * profile to the restored upstream contract; timestamps cannot replace it. */
static bool kernel_supported(const struct utsname *system)
{
    if (strcmp(system->sysname, "Linux") != 0 || strstr(system->release, "-rc"))
        return false;

    const char *cursor = system->release;
    unsigned version[3] = {0};
    for (size_t i = 0; i < 3; ++i) {
        if (*cursor < '0' || *cursor > '9')
            return false;
        do {
            unsigned digit = (unsigned)(*cursor - '0');
            if (version[i] > (UINT_MAX - digit) / 10U)
                return false;
            version[i] = version[i] * 10U + digit;
            ++cursor;
        } while (*cursor >= '0' && *cursor <= '9');
        if (i < 2 && *cursor++ != '.')
            return false;
    }
    if (*cursor && *cursor != '-' && *cursor != '+' && *cursor != '.')
        return false;

    return version[0] > 6 || (version[0] == 6 && version[1] >= 13);
}


TbSymbolNativeProcess_t *tb_symbol_native_process_create(pid_t pid, TbSymbolBudget_t *construction)
{
    if (pid <= 1 || !construction ||
        !tb_symbol_budget_reserve(construction, sizeof(TbSymbolNativeProcess_t)))
        return NULL;

    TbSymbolNativeProcess_t *process = calloc(1, sizeof(*process));
    if (!process) {
        (void)tb_symbol_budget_release(construction, sizeof(*process));
        return NULL;
    }
    process->account         = construction;
    process->view.pid        = pid;
    process->view.descriptor = -1;
    process->pidfd           = -1;
    process->directory       = -1;
    process->stream          = -1;
    process->reopened        = -1;
    return process;
}


static void alive(TbSymbolNativeProcess_t *process, ProcessPhase_e next)
{
    struct pollfd descriptor = {
        .fd     = process->pidfd,
        .events = POLLIN
    };
    int result = poll(&descriptor, 1, 0);
    if (result < 0)
        system_failure(process);
    else if (result || descriptor.revents)
        fail(process, (ProcessFailure_t) {
            .outcome = TB_SYMBOL_STALE,
            .error   = ESRCH
        });
    else {
        process->phase = next;
        ++process->progress;
    }
}


static void open_stream(TbSymbolNativeProcess_t *process, const char *name, ProcessPhase_e next)
{
    if (process->stream >= 0) {
        fail(process, (ProcessFailure_t) {
            .outcome = TB_SYMBOL_OPERATIONAL_FAILURE,
            .error   = EINVAL
        });
        return;
    }
    int descriptor = openat(process->directory, name, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
    if (descriptor < 0) {
        system_failure(process);
        return;
    }

    process->stream = descriptor;
    process->phase  = next;
    process->used   = 0;
    process->cursor = 0;
    ++process->progress;
}


static void read_stream(TbSymbolNativeProcess_t *process, size_t maximum, bool auxiliary)
{
    size_t bytes = maximum < sizeof(process->buffer) ? maximum : sizeof(process->buffer);
    ssize_t count = read(process->stream, process->buffer, bytes);
    if (count < 0) {
        system_failure(process);
        return;
    }
    if (!count) {
        if (auxiliary) {
            if (!process->auxiliary_end || process->auxiliary_bytes || process->auxiliary_fields != 15U)
                fail(process, (ProcessFailure_t) {
                    .outcome = TB_SYMBOL_MALFORMED,
                    .error   = 0
                });
            else
                process->phase = PROCESS_REOPEN;
        } else if (process->line_bytes || !process->view.maps.count)
            fail(process, (ProcessFailure_t) {
                .outcome = TB_SYMBOL_MALFORMED,
                .error   = 0
            });
        else
            process->phase = PROCESS_MAPS_CLOSE;
        ++process->progress;
        return;
    }

    process->used   = (size_t)count;
    process->cursor = 0;
    process->phase  = auxiliary ? PROCESS_AUX_PARSE : PROCESS_MAPS_PARSE;
    process->progress += (uint64_t)count;
}


static void parse_maps(TbSymbolNativeProcess_t *process, size_t maximum)
{
    size_t available = process->used - process->cursor;
    size_t count = available < maximum ? available : maximum;
    const unsigned char *start = process->buffer + process->cursor;
    const unsigned char *newline = memchr(start, '\n', count);
    if (newline)
        count = (size_t)(newline - start) + 1;
    if (count > sizeof(process->line) - process->line_bytes) {
        fail(process, (ProcessFailure_t) {
            .outcome = TB_SYMBOL_RESOURCE_FAILURE,
            .error   = 0
        });
        return;
    }

    memcpy(process->line + process->line_bytes, start, count);
    process->line_bytes += count;
    process->cursor     += count;
    process->progress   += count;
    if (newline) {
        if (!tb_symbol_native_map_decode(process->line, process->line_bytes, &process->next) ||
            (process->view.maps.count &&
             process->maps[process->view.maps.count - 1].end > process->next.begin)) {
            fail(process, (ProcessFailure_t) {
                .outcome = TB_SYMBOL_MALFORMED,
                .error   = 0
            });
            return;
        }
        if (process->view.maps.count == TB_SYMBOL_NATIVE_MAPS) {
            fail(process, (ProcessFailure_t) {
                .outcome = TB_SYMBOL_RESOURCE_FAILURE,
                .error   = 0
            });
            return;
        }
        process->phase = process->view.maps.count == process->capacity
            ? PROCESS_MAPS_GROW : PROCESS_MAPS_APPEND;
    } else if (process->cursor == process->used)
        process->phase = PROCESS_MAPS_READ;
}


static void grow(TbSymbolNativeProcess_t *process)
{
    size_t capacity = process->capacity ? process->capacity * 2 : 16;
    if (capacity > TB_SYMBOL_NATIVE_MAPS || capacity > SIZE_MAX / sizeof(TbSymbolNativeMap_t)) {
        fail(process, (ProcessFailure_t) {
            .outcome = TB_SYMBOL_RESOURCE_FAILURE,
            .error   = 0
        });
        return;
    }
    size_t bytes = capacity * sizeof(TbSymbolNativeMap_t);
    if (!tb_symbol_budget_reserve(process->account, bytes)) {
        fail(process, (ProcessFailure_t) {
            .outcome = TB_SYMBOL_RESOURCE_FAILURE,
            .error   = 0
        });
        return;
    }

    process->candidate = malloc(bytes);
    if (!process->candidate) {
        (void)tb_symbol_budget_release(process->account, bytes);
        fail(process, (ProcessFailure_t) {
            .outcome = TB_SYMBOL_RESOURCE_FAILURE,
            .error   = ENOMEM
        });
        return;
    }
    process->candidate_capacity = capacity;
    process->copied             = 0;
    process->phase              = PROCESS_MAPS_COPY;
    ++process->progress;
}


static void copy_maps(TbSymbolNativeProcess_t *process, size_t maximum)
{
    size_t count = maximum / sizeof(TbSymbolNativeMap_t);
    if (count > 256)
        count = 256;
    size_t left = process->view.maps.count - process->copied;
    if (count > left)
        count = left;
    if (count) {
        memcpy(process->candidate + process->copied, process->maps + process->copied,
               count * sizeof(TbSymbolNativeMap_t));
        process->copied += count;
        process->progress += count;
    }
    if (process->copied != process->view.maps.count)
        return;

    free(process->maps);
    if (process->capacity)
        (void)tb_symbol_budget_release(process->account, process->capacity * sizeof(TbSymbolNativeMap_t));
    process->maps               = process->candidate;
    process->capacity           = process->candidate_capacity;
    process->candidate          = NULL;
    process->candidate_capacity = 0;
    process->phase              = PROCESS_MAPS_APPEND;
    ++process->progress;
}


static void parse_auxiliary(TbSymbolNativeProcess_t *process, size_t maximum)
{
    size_t available = process->used - process->cursor;
    size_t left = sizeof(process->auxiliary) - process->auxiliary_bytes;
    size_t count = available < left ? available : left;
    if (count > maximum)
        count = maximum;
    memcpy(process->auxiliary + process->auxiliary_bytes, process->buffer + process->cursor, count);
    process->auxiliary_bytes += count;
    process->cursor          += count;
    process->progress        += count;

    if (process->auxiliary_bytes == sizeof(process->auxiliary)) {
        TbSymbolReader_t reader;
        uint64_t kind;
        uint64_t value;
        if (++process->auxiliary_entries > 128 || process->auxiliary_end ||
            tb_symbol_reader_init(&reader, process->auxiliary, sizeof(process->auxiliary),
                                  TB_SYMBOL_LITTLE_ENDIAN) != TB_SYMBOL_READ_OK ||
            tb_symbol_reader_uint(&reader, 8, &kind) != TB_SYMBOL_READ_OK ||
            tb_symbol_reader_uint(&reader, 8, &value) != TB_SYMBOL_READ_OK) {
            fail(process, (ProcessFailure_t) {
                .outcome = TB_SYMBOL_MALFORMED,
                .error   = 0
            });
            return;
        }

        unsigned field = kind == 3 ? 1U : kind == 5 ? 2U : kind == 6 ? 4U : kind == 9 ? 8U : 0;
        if ((field && (!value || (process->auxiliary_fields & field))) || (!kind && value)) {
            fail(process, (ProcessFailure_t) {
                .outcome = TB_SYMBOL_MALFORMED,
                .error   = 0
            });
            return;
        }
        if (kind == 3)
            process->view.program_headers = value;
        else if (kind == 5)
            process->view.program_count = value;
        else if (kind == 6)
            process->view.page_bytes = value;
        else if (kind == 9)
            process->view.entry = value;
        process->auxiliary_fields |= field;
        process->auxiliary_end = kind == 0;
        process->auxiliary_bytes = 0;
    }
    if (process->cursor == process->used)
        process->phase = PROCESS_AUX_READ;
}


TbSymbolOutcome_e tb_symbol_native_process_step(TbSymbolNativeProcess_t *process, size_t max_bytes)
{
    if (!process || max_bytes < 64 || max_bytes > 65536)
        return TB_SYMBOL_OPERATIONAL_FAILURE;
    if (process->outcome != TB_SYMBOL_PENDING)
        return process->outcome;

    switch (process->phase) {
    case PROCESS_KERNEL: {
        struct utsname system;
        if (uname(&system))
            system_failure(process);
        else if (!kernel_supported(&system))
            fail(process, (ProcessFailure_t) {
                .outcome = TB_SYMBOL_UNSUPPORTED,
                .error   = 0
            });
        else {
            process->phase = PROCESS_PIN;
            ++process->progress;
        }
        break;
    }
    case PROCESS_PIN:
#ifdef SYS_pidfd_open
        process->pidfd = (int)syscall(SYS_pidfd_open, process->view.pid, 0U);
        if (process->pidfd < 0)
            system_failure(process);
        else {
            process->phase = PROCESS_ALIVE;
            ++process->progress;
        }
#else
        fail(process, (ProcessFailure_t) {
            .outcome = TB_SYMBOL_UNSUPPORTED,
            .error   = ENOSYS
        });
#endif // SYS_pidfd_open
        break;
    case PROCESS_ALIVE:
        alive(process, PROCESS_DIRECTORY);
        break;
    case PROCESS_DIRECTORY: {
        char path[64];
        int length = snprintf(path, sizeof(path), "/proc/%ld", (long)process->view.pid);
        if (length < 0 || (size_t)length >= sizeof(path)) {
            fail(process, (ProcessFailure_t) {
                .outcome = TB_SYMBOL_OPERATIONAL_FAILURE,
                .error   = EOVERFLOW
            });
            break;
        }
        process->directory = open(path, O_RDONLY | O_CLOEXEC | O_DIRECTORY);
        if (process->directory < 0)
            system_failure(process);
        else {
            process->phase = PROCESS_EXECUTABLE;
            ++process->progress;
        }
        break;
    }
    case PROCESS_EXECUTABLE:
        process->view.descriptor = openat(process->directory, "exe", O_RDONLY | O_CLOEXEC | O_NONBLOCK);
        if (process->view.descriptor < 0)
            system_failure(process);
        else {
            process->phase = PROCESS_EXECUTABLE_STAT;
            ++process->progress;
        }
        break;
    case PROCESS_EXECUTABLE_STAT:
        if (fstat(process->view.descriptor, &process->initial))
            system_failure(process);
        else if (!S_ISREG(process->initial.st_mode) || process->initial.st_size <= 0)
            fail(process, (ProcessFailure_t) {
                .outcome = TB_SYMBOL_UNSUPPORTED,
                .error   = 0
            });
        else {
            process->view.executable = (TbSymbolStorageInfo_t) {
                .key = {
                    .device = (uint64_t)process->initial.st_dev,
                    .inode  = (uint64_t)process->initial.st_ino
                },
                .bytes = (uint64_t)process->initial.st_size
            };
            process->phase = PROCESS_EXECUTABLE_FILESYSTEM;
            ++process->progress;
        }
        break;
    case PROCESS_EXECUTABLE_FILESYSTEM: {
        /* Remote/FUSE backing can change outside local executable write denial.
         * Keep this profile within the existing qualified local filesystems. */
        struct statfs filesystem;
        if (fstatfs(process->view.descriptor, &filesystem))
            system_failure(process);
        else if (!tb_symbol_storage_local_type((unsigned long)filesystem.f_type))
            fail(process, (ProcessFailure_t) {
                .outcome = TB_SYMBOL_UNSUPPORTED,
                .error   = 0
            });
        else {
            process->phase = PROCESS_MAPS_OPEN;
            ++process->progress;
        }
        break;
    }
    case PROCESS_MAPS_OPEN:
        open_stream(process, "maps", PROCESS_MAPS_READ);
        break;
    case PROCESS_MAPS_READ:
        read_stream(process, max_bytes, false);
        break;
    case PROCESS_MAPS_PARSE:
        parse_maps(process, max_bytes);
        break;
    case PROCESS_MAPS_GROW:
        grow(process);
        break;
    case PROCESS_MAPS_COPY:
        copy_maps(process, max_bytes);
        break;
    case PROCESS_MAPS_APPEND:
        if (!process->maps || process->view.maps.count >= process->capacity)
            fail(process, (ProcessFailure_t) {
                .outcome = TB_SYMBOL_RESOURCE_FAILURE,
                .error   = 0
            });
        else {
            process->maps[process->view.maps.count++] = process->next;
            process->line_bytes = 0;
            process->phase = process->cursor == process->used ? PROCESS_MAPS_READ : PROCESS_MAPS_PARSE;
            ++process->progress;
        }
        break;
    case PROCESS_MAPS_CLOSE:
        (void)close(process->stream);
        process->stream = -1;
        process->phase = PROCESS_AUX_OPEN;
        ++process->progress;
        break;
    case PROCESS_AUX_OPEN:
        open_stream(process, "auxv", PROCESS_AUX_READ);
        break;
    case PROCESS_AUX_READ:
        read_stream(process, max_bytes, true);
        break;
    case PROCESS_AUX_PARSE:
        parse_auxiliary(process, max_bytes);
        break;
    case PROCESS_REOPEN_CLOSE:
        (void)close(process->reopened);
        process->reopened = -1;
        process->phase = PROCESS_REOPEN;
        ++process->progress;
        break;
    case PROCESS_REOPEN:
        process->reopened = openat(process->directory, "exe", O_RDONLY | O_CLOEXEC | O_NONBLOCK);
        if (process->reopened < 0)
            system_failure(process);
        else {
            process->phase = PROCESS_RECHECK;
            ++process->progress;
        }
        break;
    case PROCESS_RECHECK: {
        struct stat current;
        if (fstat(process->reopened, &current))
            system_failure(process);
        else if (current.st_dev != process->initial.st_dev || current.st_ino != process->initial.st_ino ||
                 current.st_size != process->initial.st_size ||
                 current.st_mtim.tv_sec != process->initial.st_mtim.tv_sec ||
                 current.st_mtim.tv_nsec != process->initial.st_mtim.tv_nsec ||
                 current.st_ctim.tv_sec != process->initial.st_ctim.tv_sec ||
                 current.st_ctim.tv_nsec != process->initial.st_ctim.tv_nsec)
            fail(process, (ProcessFailure_t) {
                .outcome = TB_SYMBOL_STALE,
                .error   = 0
            });
        else {
            process->phase = PROCESS_FINAL_ALIVE;
            ++process->progress;
        }
        break;
    }
    case PROCESS_FINAL_ALIVE:
        alive(process, PROCESS_DONE);
        if (process->phase == PROCESS_DONE && process->outcome == TB_SYMBOL_PENDING) {
            process->view.maps.entries = process->maps;
            process->outcome = TB_SYMBOL_SUCCESS;
        }
        break;
    case PROCESS_DONE:
        break;
    }
    return process->outcome;
}


uint64_t tb_symbol_native_process_progress(const TbSymbolNativeProcess_t *process)
{
    return process ? process->progress : 0;
}


int tb_symbol_native_process_error(const TbSymbolNativeProcess_t *process)
{
    return process ? process->error : EINVAL;
}


bool tb_symbol_native_process_view(const TbSymbolNativeProcess_t *process, TbSymbolNativeProcessView_t *view)
{
    if (!process || !view || process->outcome != TB_SYMBOL_SUCCESS)
        return false;
    *view = process->view;
    return true;
}


bool tb_symbol_native_process_recheck(TbSymbolNativeProcess_t *process)
{
    if (!process || process->outcome != TB_SYMBOL_SUCCESS)
        return false;

    process->outcome = TB_SYMBOL_PENDING;
    process->phase   = PROCESS_REOPEN_CLOSE;
    return true;
}


void tb_symbol_native_process_destroy(TbSymbolNativeProcess_t *process)
{
    if (!process)
        return;

    int descriptors[] = {
        process->pidfd, process->directory, process->view.descriptor, process->stream, process->reopened
    };
    for (size_t i = 0; i < sizeof(descriptors) / sizeof(*descriptors); ++i) {
        if (descriptors[i] >= 0)
            (void)close(descriptors[i]);
    }
    free(process->maps);
    free(process->candidate);
    if (process->capacity)
        (void)tb_symbol_budget_release(process->account, process->capacity * sizeof(TbSymbolNativeMap_t));
    if (process->candidate_capacity)
        (void)tb_symbol_budget_release(process->account,
                                      process->candidate_capacity * sizeof(TbSymbolNativeMap_t));

    TbSymbolBudget_t *account = process->account;
    free(process);
    (void)tb_symbol_budget_release(account, sizeof(TbSymbolNativeProcess_t));
}
