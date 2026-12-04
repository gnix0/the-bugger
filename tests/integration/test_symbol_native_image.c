#include "symbol/native_image.h"
#include "symbol/operation.h"
#include "../support/check.h"

#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static pid_t child_pid;
static char retained_path[] = "/tmp/the-bugger-native-image-XXXXXX";
static char namespace_parent[] = "/tmp/the-bugger-native-operation-XXXXXX";

static void cleanup(void)
{
    if (child_pid > 0) {
        (void)kill(child_pid, SIGKILL);
        (void)waitpid(child_pid, NULL, 0);
    }
    (void)unlink(retained_path);
    (void)rmdir(namespace_parent);
}


static int retained(bool altered, TbSymbolStorageInfo_t *info)
{
    int input = open("/proc/self/exe", O_RDONLY | O_CLOEXEC);
    CHECK(input >= 0);
    int output = mkstemp(retained_path);
    CHECK(output >= 0);
    unsigned char buffer[4096];
    uint64_t offset = 0;
    for (;;) {
        ssize_t count = read(input, buffer, sizeof(buffer));
        CHECK(count >= 0);
        if (!count)
            break;
        if (altered && offset == 0) {
            CHECK(count > EI_PAD);
            buffer[EI_PAD] ^= 1U;
        }
        CHECK(write(output, buffer, (size_t)count) == count);
        offset += (uint64_t)count;
    }
    CHECK(fchmod(output, 0400) == 0);
    CHECK(close(input) == 0 && close(output) == 0);
    int descriptor = open(retained_path, O_RDONLY | O_CLOEXEC);
    CHECK(descriptor >= 0);
    struct stat current;
    CHECK(fstat(descriptor, &current) == 0);
    *info = (TbSymbolStorageInfo_t) {
        .key = {
            .device = (uint64_t)current.st_dev,
            .inode  = (uint64_t)current.st_ino
        },
        .bytes = (uint64_t)current.st_size
    };
    return descriptor;
}


static TbSymbolOutcome_e finish(TbSymbolNativeImage_t *image, size_t slice)
{
    TbSymbolOutcome_e outcome;
    unsigned steps = 0;
    do {
        outcome = tb_symbol_native_image_step(image, slice);
        CHECK(++steps < 1000000);
    } while (outcome == TB_SYMBOL_PENDING);
    return outcome;
}


static void inspect(bool altered)
{
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 4 * 1024 * 1024));
    TbSymbolStorageInfo_t backing;
    int descriptor = retained(altered, &backing);
    TbSymbolSections_t *sections = tb_symbol_sections_create(backing, descriptor, &account);
    CHECK(sections);
    TbSymbolOutcome_e outcome;
    unsigned steps = 0;
    do {
        outcome = tb_symbol_sections_step(sections, 65536);
        CHECK(++steps < 100000);
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_SUCCESS);
    TbSymbolSectionsView_t directory;
    CHECK(tb_symbol_sections_view(sections, &directory));
    uint64_t code = 0;
    uint64_t bss = 0;
    for (uint64_t i = 1; i < directory.count; ++i) {
        const TbSymbolElfSection_t *section = &directory.entries[i].header;
        if (!section->bytes || !(section->flags & (uint64_t)SHF_ALLOC))
            continue;
        if (!code && (section->flags & (uint64_t)SHF_EXECINSTR) && section->type == SHT_PROGBITS)
            code = i;
        if (!bss && section->type == SHT_NOBITS)
            bss = i;
    }
    CHECK(code && bss);
    uint64_t selected[] = {code, bss};
    for (size_t i = 0; i < sizeof(selected) / sizeof(*selected); ++i) {
        size_t baseline = account.used;
        TbSymbolNativeImage_t *image = tb_symbol_native_image_create((TbSymbolNativeImageRequest_t) {
            .directory  = directory,
            .section    = selected[i],
            .descriptor = descriptor,
            .pid        = child_pid
        }, &account);
        CHECK(image);
        TbSymbolNativeImageView_t view;
        CHECK(!tb_symbol_native_image_view(image, &view));
        CHECK(finish(image, i ? 64 : 65536) == (altered ? TB_SYMBOL_UNSUPPORTED : TB_SYMBOL_SUCCESS));
        if (!altered) {
            CHECK(tb_symbol_native_image_view(image, &view));
            CHECK(view.pid == child_pid && view.section == selected[i]);
            CHECK(view.artifact_begin == directory.entries[selected[i]].header.address);
            CHECK(view.bytes == directory.entries[selected[i]].header.bytes);
            CHECK(view.readable && view.executable_section == (i == 0));
            CHECK(i ? view.writable && !view.executable_mapping : view.executable_mapping && !view.writable);
            CHECK(view.executable.bytes == backing.bytes);
            CHECK(view.executable.key.inode != backing.key.inode);
            unsigned char receipt[TB_SYMBOL_NATIVE_IMAGE_RECEIPT];
            CHECK(tb_symbol_native_image_encode(view, receipt, sizeof(receipt)));
            TbSymbolNativeImageView_t decoded;
            CHECK(tb_symbol_native_image_decode(receipt, sizeof(receipt), &decoded));
            CHECK(decoded.pid == view.pid && decoded.runtime_begin == view.runtime_begin &&
                  decoded.section == view.section && decoded.writable == view.writable);
            receipt[88] = 1;
            CHECK(!tb_symbol_native_image_decode(receipt, sizeof(receipt), &decoded));
            receipt[88] = 0;
            receipt[7] = 2;
            CHECK(!tb_symbol_native_image_decode(receipt, sizeof(receipt), &decoded));
        } else
            CHECK(!tb_symbol_native_image_view(image, &view));
        tb_symbol_native_image_destroy(image);
        CHECK(account.used == baseline);
    }

    tb_symbol_sections_destroy(sections);
    CHECK(close(descriptor) == 0 && unlink(retained_path) == 0);
    CHECK(!account.used);
    const char template[] = "/tmp/the-bugger-native-image-XXXXXX";
    for (size_t i = 0; i < sizeof(template); ++i)
        retained_path[i] = template[i];
}


static void operation(void)
{
    CHECK(mkdtemp(namespace_parent));
    char path[128];
    int length = snprintf(path, sizeof(path), "%s/backing", namespace_parent);
    CHECK(length > 0 && (size_t)length < sizeof(path));
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 8 * 1024 * 1024));
    TbSymbolStorage_t *storage = tb_symbol_storage_create(path, NULL, &account);
    CHECK(storage);
    TbSymbolOutcome_e outcome;
    do {
        outcome = tb_symbol_storage_step(storage);
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_SUCCESS);
    TbSymbolStorageKey_t root;
    CHECK(tb_symbol_storage_key(storage, &root));
    TbSymbolAcquire_t *acquisition = tb_symbol_acquire_create("/proc/self/exe", storage, 1,
        UINT64_C(256) * 1024 * 1024, &account);
    CHECK(acquisition);
    bool granted = false;
    do {
        uint64_t bytes;
        outcome = tb_symbol_acquire_step(acquisition, 65536);
        if (!granted && tb_symbol_acquire_offer(acquisition, &bytes)) {
            CHECK(tb_symbol_acquire_grant(acquisition, bytes));
            granted = true;
        }
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_SUCCESS);
    TbSymbolAcquiredBytes_t acquired;
    CHECK(tb_symbol_acquire_take(acquisition, &acquired));
    tb_symbol_acquire_destroy(acquisition);
    TbSymbolStorageInfo_t backing = {
        .key   = acquired.key,
        .bytes = acquired.bytes
    };
    TbSymbolSections_t *sections = tb_symbol_sections_create(backing, acquired.descriptor, &account);
    CHECK(sections);
    do {
        outcome = tb_symbol_sections_step(sections, 65536);
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_SUCCESS);
    TbSymbolSectionsView_t directory;
    CHECK(tb_symbol_sections_view(sections, &directory));
    uint64_t selected = 0;
    for (uint64_t i = 1; i < directory.count; ++i) {
        if (directory.entries[i].header.flags & (uint64_t)SHF_EXECINSTR) {
            selected = i;
            break;
        }
    }
    CHECK(selected);
    uint64_t words[] = {
        backing.bytes, 1, root.device, root.inode, backing.key.device, backing.key.inode,
        (uint64_t)child_pid, selected
    };
    unsigned char request[256] = {0};
    for (size_t i = 0; i < sizeof(words) / sizeof(*words); ++i)
        tb_symbol_protocol_put(request + i * 8, words[i], 8);
    size_t path_bytes = strlen(path) + 1;
    tb_symbol_protocol_put(request + 64, path_bytes, 4);
    memcpy(request + 68, path, path_bytes);
    size_t baseline = account.used;
    TbSymbolOperation_t *job = tb_symbol_operation_create(TB_SYMBOL_OPERATION_NATIVE_IMAGE,
        request, 68 + path_bytes, (TbSymbolOperationBudgets_t) {
            .control = &account,
            .decoder = &account
        });
    CHECK(job);
    unsigned steps = 0;
    do {
        outcome = tb_symbol_operation_step(job, 65536).outcome;
        CHECK(++steps < 100000);
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_SUCCESS);
    TbSymbolOperationResult_t result = tb_symbol_operation_result(job);
    TbSymbolNativeImageView_t entries[TB_SYMBOL_RUNTIME_SECTIONS];
    TbSymbolNativeImageInventory_t inventory = {
        .entries  = entries,
        .capacity = TB_SYMBOL_RUNTIME_SECTIONS
    };
    CHECK(result.descriptor < 0 &&
          tb_symbol_native_inventory_decode(result.payload, result.length, &inventory));
    CHECK(inventory.count > 1);
    bool found = false;
    for (size_t i = 0; i < inventory.count; ++i) {
        CHECK(entries[i].pid == child_pid);
        found = found || entries[i].section == selected;
    }
    CHECK(found);
    unsigned char damaged[TB_SYMBOL_NATIVE_INVENTORY_HEADER +
        TB_SYMBOL_RUNTIME_SECTIONS * TB_SYMBOL_NATIVE_IMAGE_RECEIPT];
    CHECK(result.length <= sizeof(damaged));
    memcpy(damaged, result.payload, result.length);
    damaged[result.length - 1] = 1;
    entries[0].pid = 99;
    inventory.count = 77;
    CHECK(!tb_symbol_native_inventory_decode(damaged, result.length, &inventory));
    CHECK(entries[0].pid == 99 && inventory.count == 77);
    memcpy(damaged, result.payload, result.length);
    memcpy(damaged + TB_SYMBOL_NATIVE_INVENTORY_HEADER + TB_SYMBOL_NATIVE_IMAGE_RECEIPT,
           damaged + TB_SYMBOL_NATIVE_INVENTORY_HEADER, TB_SYMBOL_NATIVE_IMAGE_RECEIPT);
    CHECK(!tb_symbol_native_inventory_decode(damaged, result.length, &inventory));
    CHECK(entries[0].pid == 99 && inventory.count == 77);
    tb_symbol_operation_destroy(job);
    CHECK(account.used == baseline);

    job = tb_symbol_operation_create(TB_SYMBOL_OPERATION_NATIVE_IMAGE, request, 68 + path_bytes,
        (TbSymbolOperationBudgets_t) {
            .control = &account
        });
    CHECK(job);
    do {
        outcome = tb_symbol_operation_step(job, 65536).outcome;
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_UNSUPPORTED);
    tb_symbol_operation_destroy(job);
    CHECK(account.used == baseline);
    tb_symbol_sections_destroy(sections);
    CHECK(close(acquired.descriptor) == 0);
    CHECK(tb_symbol_storage_unlink(storage, 1, &backing.key));
    CHECK(tb_symbol_storage_remove(storage));
    tb_symbol_storage_destroy(storage);
    CHECK(!account.used && rmdir(namespace_parent) == 0);
}


int main(void)
{
    CHECK(atexit(cleanup) == 0);
    child_pid = fork();
    CHECK(child_pid >= 0);
    if (!child_pid) {
        (void)raise(SIGSTOP);
        _exit(0);
    }
    int status;
    CHECK(waitpid(child_pid, &status, WUNTRACED) == child_pid && WIFSTOPPED(status));
    /* Qualification of this owned fixture's kernel execution-write protection;
     * no truncation/write, and never probe an application's executable. */
    errno = 0;
    int writer = open("/proc/self/exe", O_WRONLY | O_CLOEXEC);
    CHECK(writer < 0 && errno == ETXTBSY);
    inspect(false);
    inspect(true);
    operation();
    CHECK(kill(child_pid, SIGKILL) == 0 && waitpid(child_pid, &status, 0) == child_pid);
    child_pid = 0;
    puts("PASS exact native executable comparison, real load mappings, code/BSS and altered-file rejection");
    return 0;
}
