#include "symbol/native_image.h"
#include "symbol/equal.h"
#include "symbol/protocol.h"

#include <elf.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <sys/sysmacros.h>

typedef enum {
    IMAGE_PROGRAM_REQUEST,
    IMAGE_PROGRAM_READ,
    IMAGE_PROCESS,
    IMAGE_EQUAL_CREATE,
    IMAGE_EQUAL,
    IMAGE_LOAD_INIT,
    IMAGE_LOAD,
    IMAGE_SECTION_INIT,
    IMAGE_SECTION_PROGRAM,
    IMAGE_SECTION_PERMISSIONS,
    IMAGE_EXTRA_MAPS,
    IMAGE_RECHECK,
    IMAGE_DONE
} ImagePhase_e;

struct tb_symbol_native_image {
    TbSymbolNativeImageRequest_t request;
    TbSymbolNativeImageView_t    view;
    TbSymbolNativeProcessView_t process_view;
    TbSymbolBudget_t           *account;
    TbSymbolElfProgram_t       *programs;
    TbSymbolNativeImageView_t  *sections;
    TbSymbolFile_t             *reader;
    TbSymbolNativeProcess_t    *process;
    TbSymbolEquality_t         *equality;
    TbSymbolNativeLoad_t        load;
    uint64_t                   bias;
    uint64_t                   program;
    size_t                     map;
    uint64_t                   map_cursor;
    uint64_t                   map_covered;
    uint64_t                   progress;
    uint64_t                   child_progress;
    size_t                     program_bytes;
    size_t                     section_matches;
    size_t                     section_capacity;
    size_t                     section_count;
    size_t                     selected_ordinal;
    uint64_t                   section_cursor;
    size_t                     entry_matches;
    size_t                     header_matches;
    int                        error;
    ImagePhase_e               phase;
    TbSymbolOutcome_e          outcome;
    bool                       map_active;
    bool                       backing_changed;
};

typedef struct {
    TbSymbolOutcome_e outcome;
    int               error;
} ImageFailure_t;

static void fail(TbSymbolNativeImage_t *image, ImageFailure_t failure)
{
    image->outcome = failure.outcome;
    image->error   = failure.error;
    image->phase   = IMAGE_DONE;
}


TbSymbolNativeImage_t *tb_symbol_native_image_create(TbSymbolNativeImageRequest_t request,
    TbSymbolBudget_t *construction)
{
    const TbSymbolSectionsView_t *directory = &request.directory;
    if (!construction || !directory->header || !directory->layout || !directory->entries ||
        !request.section || request.section >= directory->count || request.descriptor < 0 ||
        request.pid <= 1 || !directory->layout->programs.count ||
        directory->layout->programs.count > TB_SYMBOL_NATIVE_PROGRAMS ||
        directory->layout->programs.count > SIZE_MAX / sizeof(TbSymbolElfProgram_t) ||
        !tb_symbol_budget_reserve(construction, sizeof(TbSymbolNativeImage_t)))
        return NULL;

    TbSymbolNativeImage_t *image = calloc(1, sizeof(*image));
    if (!image) {
        (void)tb_symbol_budget_release(construction, sizeof(*image));
        return NULL;
    }
    image->request = request;
    image->account = construction;
    const TbSymbolElfHeader_t *header = directory->header;
    const TbSymbolElfSection_t *section = &directory->entries[request.section].header;
    if (header->address_bytes != 8 || header->byte_order != TB_SYMBOL_LITTLE_ENDIAN ||
        header->machine != EM_X86_64 || header->flags || header->abi_version ||
        (header->os_abi != ELFOSABI_NONE && header->os_abi != ELFOSABI_LINUX) ||
        (header->object_type != ET_EXEC && header->object_type != ET_DYN) || !header->entry ||
        !section->bytes || !(section->flags & (uint64_t)SHF_ALLOC) ||
        (section->flags & (uint64_t)(SHF_TLS | SHF_COMPRESSED)) ||
        (section->type != SHT_PROGBITS && section->type != SHT_NOBITS)) {
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_UNSUPPORTED,
            .error   = 0
        });
        return image;
    }

    size_t bytes = (size_t)directory->layout->programs.count * sizeof(TbSymbolElfProgram_t);
    if (!tb_symbol_budget_reserve(construction, bytes)) {
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_RESOURCE_FAILURE,
            .error   = 0
        });
        return image;
    }
    image->programs = calloc(1, bytes);
    if (!image->programs) {
        (void)tb_symbol_budget_release(construction, bytes);
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_RESOURCE_FAILURE,
            .error   = ENOMEM
        });
        return image;
    }
    image->program_bytes = bytes;
    size_t capacity = directory->count - 1 < TB_SYMBOL_RUNTIME_SECTIONS
        ? (size_t)(directory->count - 1) : TB_SYMBOL_RUNTIME_SECTIONS;
    if (!capacity || capacity > SIZE_MAX / sizeof(TbSymbolNativeImageView_t) ||
        !tb_symbol_budget_reserve(construction, capacity * sizeof(TbSymbolNativeImageView_t))) {
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_RESOURCE_FAILURE,
            .error   = 0
        });
        return image;
    }
    image->sections = calloc(capacity, sizeof(TbSymbolNativeImageView_t));
    if (!image->sections) {
        (void)tb_symbol_budget_release(construction, capacity * sizeof(TbSymbolNativeImageView_t));
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_RESOURCE_FAILURE,
            .error   = ENOMEM
        });
        return image;
    }
    image->section_capacity = capacity;
    image->selected_ordinal = SIZE_MAX;
    image->section_cursor = 1;
    image->reader = tb_symbol_file_create(directory->backing, request.descriptor, construction);
    image->process = tb_symbol_native_process_create(request.pid, construction);
    if (!image->reader || !image->process)
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_RESOURCE_FAILURE,
            .error   = 0
        });
    return image;
}


static void program_read(TbSymbolNativeImage_t *image, size_t maximum)
{
    TbSymbolOutcome_e outcome = tb_symbol_file_step(image->reader, maximum);
    if (outcome == TB_SYMBOL_PENDING)
        return;
    TbSymbolFileView_t view;
    if (outcome != TB_SYMBOL_SUCCESS || !tb_symbol_file_view(image->reader, &view)) {
        image->backing_changed = tb_symbol_file_failure(image->reader).reason == TB_SYMBOL_FILE_CHANGED;
        fail(image, (ImageFailure_t) {
            .outcome = outcome == TB_SYMBOL_SUCCESS ? TB_SYMBOL_MALFORMED : outcome,
            .error   = tb_symbol_file_failure(image->reader).system_error
        });
        return;
    }

    if (image->program >= image->request.directory.layout->programs.count ||
        tb_symbol_elf_program(image->request.directory.header, view.data, view.bytes,
                             &image->programs[image->program]) != TB_SYMBOL_ELF_OK) {
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_MALFORMED,
            .error   = 0
        });
        return;
    }
    ++image->program;
    image->phase = image->program == image->request.directory.layout->programs.count
        ? IMAGE_PROCESS : IMAGE_PROGRAM_REQUEST;
}


static void process_step(TbSymbolNativeImage_t *image, size_t maximum, bool final)
{
    TbSymbolOutcome_e outcome = tb_symbol_native_process_step(image->process, maximum);
    if (outcome == TB_SYMBOL_PENDING)
        return;
    if (outcome != TB_SYMBOL_SUCCESS ||
        !tb_symbol_native_process_view(image->process, &image->process_view)) {
        fail(image, (ImageFailure_t) {
            .outcome = outcome == TB_SYMBOL_SUCCESS ? TB_SYMBOL_MALFORMED : outcome,
            .error   = tb_symbol_native_process_error(image->process)
        });
        return;
    }
    if (final) {
        image->view.executable = image->process_view.executable;
        image->view.pid = image->request.pid;
        image->view.entry = image->process_view.entry;
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_SUCCESS,
            .error   = 0
        });
        return;
    }

    const TbSymbolElfHeader_t *header = image->request.directory.header;
    if (image->process_view.executable.bytes != image->request.directory.backing.bytes ||
        image->process_view.program_count != image->request.directory.layout->programs.count ||
        image->process_view.entry < header->entry) {
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_UNSUPPORTED,
            .error   = 0
        });
        return;
    }
    image->bias = image->process_view.entry - header->entry;
    if (header->object_type == ET_EXEC && image->bias) {
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_UNSUPPORTED,
            .error   = 0
        });
        return;
    }
    image->phase = IMAGE_EQUAL_CREATE;
}


static void load_init(TbSymbolNativeImage_t *image)
{
    uint64_t count = image->request.directory.layout->programs.count;
    if (image->program == count) {
        if (image->entry_matches != 1 || image->header_matches != 1)
            fail(image, (ImageFailure_t) {
                .outcome = TB_SYMBOL_UNSUPPORTED,
                .error   = 0
            });
        else {
            image->map = 0;
            image->program = 0;
            image->phase = IMAGE_SECTION_INIT;
        }
        return;
    }
    const TbSymbolElfProgram_t *program = &image->programs[image->program];
    if (program->type != PT_LOAD || !program->memory_bytes) {
        ++image->program;
        return;
    }

    uint64_t begin;
    if (!tb_symbol_add(program->virtual_address, image->bias, &begin) ||
        tb_symbol_native_load_init(&image->load, (TbSymbolNativeLoadRequest_t) {
            .maps = image->process_view.maps,
            .file = {
                .device_major = major((dev_t)image->process_view.executable.key.device),
                .device_minor = minor((dev_t)image->process_view.executable.key.device),
                .inode        = image->process_view.executable.key.inode
            },
            .program       = *program,
            .runtime_begin = begin,
            .page_bytes    = image->process_view.page_bytes
        }) != TB_SYMBOL_NATIVE_LOAD_PENDING) {
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_UNSUPPORTED,
            .error   = 0
        });
        return;
    }

    uint64_t entry = image->request.directory.header->entry;
    if ((program->flags & PF_X) && entry >= program->virtual_address &&
        entry - program->virtual_address < program->file_bytes)
        ++image->entry_matches;

    const TbSymbolElfTable_t *table = &image->request.directory.layout->programs;
    uint64_t table_bytes;
    if (!tb_symbol_multiply(table->count, table->stride, &table_bytes)) {
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_MALFORMED,
            .error   = 0
        });
        return;
    }
    if (table->offset >= program->offset &&
        tb_symbol_range(table->offset - program->offset, table_bytes, program->file_bytes)) {
        uint64_t headers;
        if (!tb_symbol_add(begin, table->offset - program->offset, &headers) ||
            headers != image->process_view.program_headers) {
            fail(image, (ImageFailure_t) {
                .outcome = TB_SYMBOL_UNSUPPORTED,
                .error   = 0
            });
            return;
        }
        ++image->header_matches;
    }

    image->phase = IMAGE_LOAD;
}


static void section_init(TbSymbolNativeImage_t *image)
{
    if (image->section_cursor == image->request.directory.count) {
        if (!image->section_count || image->selected_ordinal == SIZE_MAX)
            fail(image, (ImageFailure_t) {
                .outcome = TB_SYMBOL_UNSUPPORTED,
                .error   = 0
            });
        else {
            image->map = 0;
            image->map_cursor = 0;
            image->program = 0;
            image->phase = IMAGE_EXTRA_MAPS;
        }
        return;
    }
    const TbSymbolElfSection_t *section = &image->request.directory.entries[image->section_cursor].header;
    if (!section->bytes || !(section->flags & (uint64_t)SHF_ALLOC) ||
        (section->flags & (uint64_t)(SHF_TLS | SHF_COMPRESSED)) ||
        (section->type != SHT_PROGBITS && section->type != SHT_NOBITS)) {
        ++image->section_cursor;
        return;
    }
    if (image->section_count == image->section_capacity) {
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_RESOURCE_FAILURE,
            .error   = 0
        });
        return;
    }
    image->section_matches = 0;
    image->program = 0;
    image->phase = IMAGE_SECTION_PROGRAM;
}


static void section_program(TbSymbolNativeImage_t *image)
{
    if (image->program == image->request.directory.layout->programs.count) {
        if (image->section_matches != 1)
            fail(image, (ImageFailure_t) {
                .outcome = TB_SYMBOL_UNSUPPORTED,
                .error   = 0
            });
        else {
            image->view.readable = true;
            image->view.writable = true;
            image->view.executable_mapping = true;
            image->map = 0;
            image->map_cursor = image->view.runtime_begin;
            image->phase = IMAGE_SECTION_PERMISSIONS;
        }
        return;
    }
    const TbSymbolElfProgram_t *program = &image->programs[image->program++];
    if (program->type != PT_LOAD || !program->memory_bytes)
        return;
    const TbSymbolElfSection_t *section = &image->request.directory.entries[image->section_cursor].header;
    if (section->address < program->virtual_address ||
        !tb_symbol_range(section->address - program->virtual_address, section->bytes, program->memory_bytes))
        return;
    uint64_t begin;
    if (!tb_symbol_add(program->virtual_address, image->bias, &begin)) {
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_MALFORMED,
            .error   = 0
        });
        return;
    }
    uint64_t offset = section->address - program->virtual_address;
    if ((section->type == SHT_PROGBITS &&
         (section->offset < program->offset || section->offset - program->offset != offset ||
          !tb_symbol_range(offset, section->bytes, program->file_bytes))) ||
        (section->type == SHT_NOBITS && offset < program->file_bytes) ||
        ((section->flags & (uint64_t)SHF_EXECINSTR) && !(program->flags & PF_X))) {
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_UNSUPPORTED,
            .error   = 0
        });
        return;
    }
    uint64_t address;
    if (!tb_symbol_add(begin, offset, &address)) {
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_MALFORMED,
            .error   = 0
        });
        return;
    }
    image->view.section = image->section_cursor;
    image->view.artifact_begin = section->address;
    image->view.runtime_begin = address;
    image->view.bytes = section->bytes;
    image->view.executable_section = (section->flags & (uint64_t)SHF_EXECINSTR) != 0;
    ++image->section_matches;

}


static void section_permissions(TbSymbolNativeImage_t *image)
{
    uint64_t end;
    if (!tb_symbol_add(image->view.runtime_begin, image->view.bytes, &end)) {
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_MALFORMED,
            .error   = 0
        });
        return;
    }
    if (image->map_cursor == end) {
        if (image->section_count >= image->section_capacity) {
            fail(image, (ImageFailure_t) {
                .outcome = TB_SYMBOL_RESOURCE_FAILURE,
                .error   = 0
            });
            return;
        }
        image->sections[image->section_count] = image->view;
        if (image->section_cursor == image->request.section)
            image->selected_ordinal = image->section_count;
        ++image->section_count;
        ++image->section_cursor;
        image->phase = IMAGE_SECTION_INIT;
        return;
    }
    if (image->map >= image->process_view.maps.count) {
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_UNSUPPORTED,
            .error   = 0
        });
        return;
    }

    const TbSymbolNativeMap_t *map = &image->process_view.maps.entries[image->map++];
    if (map->end <= image->map_cursor)
        return;
    if (map->begin > image->map_cursor) {
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_UNSUPPORTED,
            .error   = 0
        });
        return;
    }
    image->view.readable = image->view.readable && map->readable;
    image->view.writable = image->view.writable && map->writable;
    image->view.executable_mapping = image->view.executable_mapping && map->executable;
    image->map_cursor = map->end < end ? map->end : end;
}


static void extra_maps(TbSymbolNativeImage_t *image)
{
    if (image->map == image->process_view.maps.count) {
        if (!tb_symbol_native_process_recheck(image->process))
            fail(image, (ImageFailure_t) {
                .outcome = TB_SYMBOL_STALE,
                .error   = 0
            });
        else
            image->phase = IMAGE_RECHECK;
        return;
    }

    const TbSymbolNativeMap_t *map = &image->process_view.maps.entries[image->map];
    TbSymbolNativeFile_t file = {
        .device_major = major((dev_t)image->process_view.executable.key.device),
        .device_minor = minor((dev_t)image->process_view.executable.key.device),
        .inode        = image->process_view.executable.key.inode
    };
    if (map->device_major != file.device_major || map->device_minor != file.device_minor ||
        map->inode != file.inode) {
        ++image->map;
        return;
    }
    if (!image->map_active) {
        image->map_active = true;
        image->map_cursor = map->begin;
        image->map_covered = map->begin;
        image->program = 0;
    }
    if (image->program == image->request.directory.layout->programs.count) {
        if (image->map_covered == image->map_cursor) {
            fail(image, (ImageFailure_t) {
                .outcome = TB_SYMBOL_UNSUPPORTED,
                .error   = 0
            });
            return;
        }
        image->map_cursor = image->map_covered;
        image->program = 0;
        if (image->map_cursor == map->end) {
            image->map_cursor = 0;
            image->map_active = false;
            ++image->map;
        }
        return;
    }

    const TbSymbolElfProgram_t *program = &image->programs[image->program++];
    if (program->type != PT_LOAD || !program->file_bytes)
        return;
    uint64_t page = image->process_view.page_bytes;
    uint64_t begin;
    uint64_t end;
    if (!page || !tb_symbol_add(program->virtual_address, image->bias, &begin) ||
        !tb_symbol_add(begin, program->file_bytes, &end)) {
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_MALFORMED,
            .error   = 0
        });
        return;
    }
    begin -= begin % page;
    uint64_t padding = end % page ? page - end % page : 0;
    if (!tb_symbol_add(end, padding, &end)) {
        fail(image, (ImageFailure_t) {
            .outcome = TB_SYMBOL_MALFORMED,
            .error   = 0
        });
        return;
    }
    if (image->map_cursor < begin || image->map_cursor >= end)
        return;

    uint64_t expected;
    uint64_t actual;
    uint64_t file_page = program->offset - program->offset % page;
    if (!tb_symbol_add(file_page, image->map_cursor - begin, &expected) ||
        !tb_symbol_add(map->offset, image->map_cursor - map->begin, &actual) || expected != actual)
        return;
    uint64_t covered = end < map->end ? end : map->end;
    if (covered > image->map_covered)
        image->map_covered = covered;
}


TbSymbolOutcome_e tb_symbol_native_image_step(TbSymbolNativeImage_t *image, size_t max_bytes)
{
    if (!image || max_bytes < 64 || max_bytes > 65536)
        return TB_SYMBOL_OPERATIONAL_FAILURE;
    if (image->outcome != TB_SYMBOL_PENDING)
        return image->outcome;

    ImagePhase_e before = image->phase;
    uint64_t program = image->program;
    size_t map = image->map;
    uint64_t covered = image->map_cursor;
    uint64_t section = image->section_cursor;
    switch (image->phase) {
    case IMAGE_PROGRAM_REQUEST: {
        uint64_t offset;
        if (!tb_symbol_elf_entry(&image->request.directory.layout->programs, image->program, &offset) ||
            !tb_symbol_file_request(image->reader, (TbSymbolFileRange_t) {
                .offset = offset,
                .bytes  = 56
            }))
            fail(image, (ImageFailure_t) {
                .outcome = TB_SYMBOL_MALFORMED,
                .error   = 0
            });
        else
            image->phase = IMAGE_PROGRAM_READ;
        break;
    }
    case IMAGE_PROGRAM_READ:
        program_read(image, max_bytes);
        break;
    case IMAGE_PROCESS:
        process_step(image, max_bytes, false);
        break;
    case IMAGE_EQUAL_CREATE:
        image->equality = tb_symbol_equal_create(image->request.descriptor,
            image->process_view.descriptor, image->request.directory.backing.bytes, image->account);
        if (!image->equality)
            fail(image, (ImageFailure_t) {
                .outcome = TB_SYMBOL_RESOURCE_FAILURE,
                .error   = 0
            });
        else
            image->phase = IMAGE_EQUAL;
        break;
    case IMAGE_EQUAL: {
        TbSymbolOutcome_e outcome = tb_symbol_equal_step(image->equality, max_bytes);
        if (outcome == TB_SYMBOL_SUCCESS) {
            bool equal = false;
            if (!tb_symbol_equal_result(image->equality, &equal) || !equal)
                fail(image, (ImageFailure_t) {
                    .outcome = TB_SYMBOL_UNSUPPORTED,
                    .error   = 0
                });
            else {
                image->program = 0;
                image->phase = IMAGE_LOAD_INIT;
            }
        } else if (outcome != TB_SYMBOL_PENDING) {
            TbSymbolEqualityFailure_t failure = tb_symbol_equal_failure(image->equality);
            image->backing_changed = outcome == TB_SYMBOL_MALFORMED && (failure.input_mask & 1U);
            fail(image, (ImageFailure_t) {
                .outcome = outcome,
                .error   = failure.system_error
            });
        }
        break;
    }
    case IMAGE_LOAD_INIT:
        load_init(image);
        break;
    case IMAGE_LOAD: {
        size_t steps = max_bytes / sizeof(TbSymbolNativeMap_t);
        if (steps > 256)
            steps = 256;
        TbSymbolNativeLoadStatus_e status = tb_symbol_native_load_step(&image->load, steps);
        if (status == TB_SYMBOL_NATIVE_LOAD_COMPLETE) {
            ++image->program;
            image->phase = IMAGE_LOAD_INIT;
        } else if (status != TB_SYMBOL_NATIVE_LOAD_PENDING)
            fail(image, (ImageFailure_t) {
                .outcome = TB_SYMBOL_UNSUPPORTED,
                .error   = 0
            });
        break;
    }
    case IMAGE_EXTRA_MAPS:
        extra_maps(image);
        break;
    case IMAGE_SECTION_INIT:
        section_init(image);
        break;
    case IMAGE_SECTION_PROGRAM:
        section_program(image);
        break;
    case IMAGE_SECTION_PERMISSIONS:
        section_permissions(image);
        break;
    case IMAGE_RECHECK:
        process_step(image, max_bytes, true);
        break;
    case IMAGE_DONE:
        break;
    }

    uint64_t child = image->phase == IMAGE_PROGRAM_READ ? tb_symbol_file_progress(image->reader)
        : image->phase == IMAGE_PROCESS || image->phase == IMAGE_RECHECK
            ? tb_symbol_native_process_progress(image->process)
        : image->phase == IMAGE_EQUAL ? tb_symbol_equal_progress(image->equality)
        : image->phase == IMAGE_LOAD ? image->load.progress : 0;
    if (before != image->phase || program != image->program || map != image->map ||
        covered != image->map_cursor || section != image->section_cursor || child != image->child_progress)
        ++image->progress;
    image->child_progress = child;
    return image->outcome;
}


uint64_t tb_symbol_native_image_progress(const TbSymbolNativeImage_t *image)
{
    return image ? image->progress : 0;
}


int tb_symbol_native_image_error(const TbSymbolNativeImage_t *image)
{
    return image ? image->error : EINVAL;
}


bool tb_symbol_native_image_backing_changed(const TbSymbolNativeImage_t *image)
{
    return image && image->backing_changed;
}


size_t tb_symbol_native_image_count(const TbSymbolNativeImage_t *image)
{
    return image && image->outcome == TB_SYMBOL_SUCCESS ? image->section_count : 0;
}


bool tb_symbol_native_image_at(const TbSymbolNativeImage_t *image, size_t ordinal,
    TbSymbolNativeImageView_t *view)
{
    if (!image || !view || image->outcome != TB_SYMBOL_SUCCESS || ordinal >= image->section_count)
        return false;
    TbSymbolNativeImageView_t candidate = image->sections[ordinal];
    candidate.executable = image->process_view.executable;
    candidate.pid = image->request.pid;
    candidate.entry = image->process_view.entry;
    *view = candidate;
    return true;
}


bool tb_symbol_native_image_view(const TbSymbolNativeImage_t *image, TbSymbolNativeImageView_t *view)
{
    return image && tb_symbol_native_image_at(image, image->selected_ordinal, view);
}


void tb_symbol_native_image_destroy(TbSymbolNativeImage_t *image)
{
    if (!image)
        return;

    tb_symbol_equal_destroy(image->equality);
    tb_symbol_native_process_destroy(image->process);
    tb_symbol_file_destroy(image->reader);
    free(image->programs);
    free(image->sections);
    if (image->section_capacity)
        (void)tb_symbol_budget_release(image->account,
            image->section_capacity * sizeof(TbSymbolNativeImageView_t));
    if (image->program_bytes)
        (void)tb_symbol_budget_release(image->account, image->program_bytes);
    TbSymbolBudget_t *account = image->account;
    free(image);
    (void)tb_symbol_budget_release(account, sizeof(TbSymbolNativeImage_t));
}


static bool receipt_valid(TbSymbolNativeImageView_t view)
{
    uint64_t end;
    return view.pid > 1 && view.executable.key.inode && view.executable.bytes &&
           view.executable.bytes <= INT64_MAX && view.section && view.bytes && view.entry &&
           tb_symbol_add(view.artifact_begin, view.bytes, &end) &&
           tb_symbol_add(view.runtime_begin, view.bytes, &end);
}


bool tb_symbol_native_image_encode(TbSymbolNativeImageView_t view, void *output, size_t bytes)
{
    if (!output || bytes != TB_SYMBOL_NATIVE_IMAGE_RECEIPT || !receipt_valid(view))
        return false;

    unsigned char result[TB_SYMBOL_NATIVE_IMAGE_RECEIPT] = {0x54, 0x42, 0x4e, 0x49, 0, 0, 0, 1};
    uint64_t flags = (view.readable ? UINT64_C(1) : 0) | (view.writable ? UINT64_C(2) : 0) |
                     (view.executable_mapping ? UINT64_C(4) : 0) |
                     (view.executable_section ? UINT64_C(8) : 0);
    uint64_t values[] = {
        (uint64_t)view.pid, view.executable.key.device, view.executable.key.inode, view.executable.bytes,
        view.section, view.artifact_begin, view.runtime_begin, view.bytes, view.entry, flags
    };
    for (size_t i = 0; i < sizeof(values) / sizeof(*values); ++i)
        tb_symbol_protocol_put(result + 8 + i * 8, values[i], 8);
    memcpy(output, result, sizeof(result));
    return true;
}


bool tb_symbol_native_image_decode(const void *input, size_t bytes, TbSymbolNativeImageView_t *view)
{
    if (!input || !view || bytes != TB_SYMBOL_NATIVE_IMAGE_RECEIPT)
        return false;

    const unsigned char *data = input;
    const unsigned char magic[] = {0x54, 0x42, 0x4e, 0x49, 0, 0, 0, 1};
    uint64_t pid = tb_symbol_protocol_get(data + 8, 8);
    uint64_t flags = tb_symbol_protocol_get(data + 80, 8);
    if (memcmp(data, magic, sizeof(magic)) != 0 || pid > INT_MAX ||
        (flags & ~UINT64_C(15)) || tb_symbol_protocol_get(data + 88, 8))
        return false;

    TbSymbolNativeImageView_t candidate = {
        .executable = {
            .key = {
                .device = tb_symbol_protocol_get(data + 16, 8),
                .inode  = tb_symbol_protocol_get(data + 24, 8)
            },
            .bytes = tb_symbol_protocol_get(data + 32, 8)
        },
        .section            = tb_symbol_protocol_get(data + 40, 8),
        .artifact_begin     = tb_symbol_protocol_get(data + 48, 8),
        .runtime_begin      = tb_symbol_protocol_get(data + 56, 8),
        .bytes              = tb_symbol_protocol_get(data + 64, 8),
        .entry              = tb_symbol_protocol_get(data + 72, 8),
        .pid                = (pid_t)pid,
        .readable           = (flags & UINT64_C(1)) != 0,
        .writable           = (flags & UINT64_C(2)) != 0,
        .executable_mapping = (flags & UINT64_C(4)) != 0,
        .executable_section = (flags & UINT64_C(8)) != 0
    };
    if (!receipt_valid(candidate))
        return false;
    *view = candidate;
    return true;
}


bool tb_symbol_native_inventory_decode(const void *input, size_t bytes,
    TbSymbolNativeImageInventory_t *inventory)
{
    if (!input || !inventory || !inventory->entries || bytes < TB_SYMBOL_NATIVE_INVENTORY_HEADER)
        return false;

    const unsigned char *data = input;
    const unsigned char magic[] = {0x54, 0x42, 0x4e, 0x52, 0, 0, 0, 1};
    uint64_t count = tb_symbol_protocol_get(data + 8, 8);
    if (memcmp(data, magic, sizeof(magic)) != 0 || !count || count > TB_SYMBOL_RUNTIME_SECTIONS ||
        count > inventory->capacity ||
        count > (SIZE_MAX - TB_SYMBOL_NATIVE_INVENTORY_HEADER) / TB_SYMBOL_NATIVE_IMAGE_RECEIPT ||
        bytes != TB_SYMBOL_NATIVE_INVENTORY_HEADER + (size_t)count * TB_SYMBOL_NATIVE_IMAGE_RECEIPT)
        return false;

    TbSymbolNativeImageView_t previous = {0};
    for (size_t i = 0; i < count; ++i) {
        TbSymbolNativeImageView_t candidate;
        if (!tb_symbol_native_image_decode(data + TB_SYMBOL_NATIVE_INVENTORY_HEADER +
            i * TB_SYMBOL_NATIVE_IMAGE_RECEIPT, TB_SYMBOL_NATIVE_IMAGE_RECEIPT, &candidate))
            return false;
        if (i && (candidate.section <= previous.section || candidate.pid != previous.pid ||
            candidate.entry != previous.entry ||
            candidate.executable.key.device != previous.executable.key.device ||
            candidate.executable.key.inode != previous.executable.key.inode ||
            candidate.executable.bytes != previous.executable.bytes))
            return false;
        previous = candidate;
    }

    for (size_t i = 0; i < count; ++i)
        (void)tb_symbol_native_image_decode(data + TB_SYMBOL_NATIVE_INVENTORY_HEADER +
            i * TB_SYMBOL_NATIVE_IMAGE_RECEIPT, TB_SYMBOL_NATIVE_IMAGE_RECEIPT, &inventory->entries[i]);
    inventory->count = (size_t)count;
    return true;
}
