.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

CC ?= cc
PKG_CONFIG ?= pkg-config
BUILD_DIR ?= build
CPPFLAGS ?=
CFLAGS ?= -O2 -g
LDFLAGS ?=
LDLIBS ?=

NCURSES_CFLAGS := $(shell $(PKG_CONFIG) --cflags ncursesw 2>/dev/null)
NCURSES_LIBS := $(shell $(PKG_CONFIG) --libs ncursesw 2>/dev/null)
ELF_LIBS := $(shell $(PKG_CONFIG) --libs libelf 2>/dev/null)
ELF_CFLAGS := $(shell $(PKG_CONFIG) --cflags libelf 2>/dev/null)
JSON_LIBS := $(shell $(PKG_CONFIG) --libs json-c 2>/dev/null)
JSON_CFLAGS := $(shell $(PKG_CONFIG) --cflags json-c 2>/dev/null)
PROJECT_CPPFLAGS := -Iinclude -Iinclude/tui -Iinclude/layout -Iinclude/gdb -Iinclude/session -Iinclude/model $(NCURSES_CFLAGS) $(ELF_CFLAGS) $(JSON_CFLAGS)
PROJECT_CFLAGS := -std=c17 -Wall -Wextra -Wpedantic -Werror \
	-Wformat=2 -Wshadow -Wstrict-prototypes -Wmissing-prototypes
SOURCES := src/main.c src/tui/app.c src/tui/demo.c src/tui/render.c src/tui/theme.c src/tui/preferences.c src/tui/keybinds.c src/tui/editor.c src/tui/terminal.c src/tui/setup_capture.c src/tui/setup_restore.c src/layout/layout.c src/gdb/mi.c src/gdb/controller.c src/session/native.c src/session/paths.c src/session/session.c src/session/openocd.c src/session/profiles.c src/session/setup.c src/model/context.c src/model/code.c src/model/browse.c src/model/monitor.c src/model/mmio.c src/model/images.c src/model/breakpoints.c src/model/registers.c src/model/memory.c src/model/stack.c src/model/variables.c
SOURCES += src/symbol/reader.c src/symbol/identity.c src/symbol/sha256.c src/symbol/wire.c src/symbol/schedule.c src/symbol/budget.c src/symbol/process.c src/symbol/worker.c src/symbol/helper.c src/symbol/admission.c src/symbol/acquire.c src/symbol/equal.c src/symbol/storage.c src/symbol/operation.c src/symbol/artifact.c src/symbol/elf.c src/symbol/file.c src/symbol/sections.c src/symbol/symbols.c src/symbol/dwarf.c src/symbol/units.c src/symbol/leb.c src/symbol/abbrev.c src/symbol/form.c src/symbol/dies.c src/symbol/references.c src/symbol/strings.c src/symbol/string_offsets.c src/symbol/attributes.c src/symbol/text.c src/symbol/entities.c src/symbol/relations.c src/symbol/graph.c src/symbol/inherit.c src/symbol/string_order.c src/symbol/inherited_text.c src/symbol/context.c src/symbol/scope_graph.c src/symbol/constants.c src/symbol/name_order.c src/symbol/qualified.c src/symbol/inline_scope.c src/symbol/locality.c src/symbol/parameters.c src/symbol/inherited_flag.c src/symbol/inherited_reference.c src/symbol/type_recipe.c src/symbol/parameter_links.c src/symbol/parameter_source.c src/symbol/callable.c
SOURCES += src/symbol/inline_details.c src/symbol/line.c src/symbol/line_files.c src/symbol/line_reference.c src/symbol/indexed_tables.c src/symbol/ranges.c
SOURCES += src/symbol/code_attributes.c src/symbol/tables.c src/symbol/range_index.c src/symbol/code_locations.c src/symbol/location.c src/symbol/prepared.c src/symbol/prepare_results.c src/symbol/runtime.c src/symbol/runtime_images.c src/symbol/record_prepare.c src/symbol/preparation_wire.c
SOURCES += src/model/native_watch.c
SOURCES += src/model/symbol_adapters.c
SOURCES += src/symbol/native_maps.c
SOURCES += src/symbol/native_process.c
SOURCES += src/symbol/native_image.c
SOURCES += src/symbol/native_profiles.c src/symbol/native_results.c
SOURCES += src/symbol/scalar.c src/symbol/scalar_decimal.c src/symbol/scalar_type.c
SOURCES += src/symbol/source_file.c src/symbol/source_path.c src/symbol/md5.c
SOURCES += src/symbol/source_context.c src/symbol/source_prepare.c src/symbol/source_check.c src/symbol/source_locations.c src/symbol/source_locations_wire.c src/symbol/source_results.c
SOURCES += src/symbol/crc32.c src/symbol/companion_metadata.c
SOURCES += src/symbol/companion_paths.c src/symbol/companion_scan.c src/symbol/companion_receipt.c
SOURCES += src/symbol/companion.c src/symbol/companion_load.c
SOURCES += src/symbol/match.c src/symbol/index.c src/symbol/search.c
SOURCES += src/symbol/order.c src/symbol/merged.c src/symbol/results.c src/symbol/policy.c
SOURCES += src/symbol/discovery.c src/symbol/discovery_wire.c
SOURCES += src/symbol/window.c src/symbol/evidence.c src/symbol/query_scope.c
SOURCES += src/symbol/elf_catalog.c src/symbol/dwarf_sources.c src/symbol/dwarf_semantics.c src/symbol/dwarf_names.c
SOURCES += src/symbol/dwarf_parameters.c src/symbol/dwarf_references.c src/symbol/dwarf_types.c src/symbol/dwarf_callable.c src/symbol/dwarf_line.c src/symbol/dwarf_provenance.c src/symbol/dwarf_catalog.c
SOURCES += src/symbol/catalog_plan.c src/symbol/record_details.c src/symbol/detail_results.c src/model/symbol_browser.c src/model/source_preview.c
OBJECTS := $(SOURCES:%.c=$(BUILD_DIR)/%.o)
BINARY := $(BUILD_DIR)/the-bugger

.PHONY: all test test-ci test-native fixtures test-mi test-controller test-gdb-startup controller-demo mi-demo test-tmux sanitize sanitize-native analyze clean check-deps

# Shared host regression list for local preflight and the CI Tests job.
test-ci: test test-native test-tmux test-m15-native test-m16-server test-m16-tui test-m16-openocd

all: $(BINARY)

$(BINARY): $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $(OBJECTS) $(NCURSES_LIBS) $(ELF_LIBS) $(JSON_LIBS) $(LDLIBS)

$(BUILD_DIR)/%.o: %.c Makefile | check-deps
	mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(PROJECT_CPPFLAGS) $(CFLAGS) $(PROJECT_CFLAGS) -MMD -MP -c $< -o $@

check-deps:
	@$(PKG_CONFIG) --exists ncursesw || { echo 'ncursesw development files and pkg-config are required.' >&2; exit 1; }
	@$(PKG_CONFIG) --exists libelf || { echo 'libelf development files are required.' >&2; exit 1; }
	@$(PKG_CONFIG) --exists json-c || { echo 'json-c development files are required.' >&2; exit 1; }

$(BUILD_DIR)/test-unit: $(BUILD_DIR)/tests/unit/test_demo.o $(BUILD_DIR)/src/tui/demo.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-cli: $(BUILD_DIR)/tests/integration/test_cli.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-tui: $(BUILD_DIR)/tests/integration/test_tui.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-render: $(BUILD_DIR)/tests/unit/test_render.o $(BUILD_DIR)/src/tui/render.o $(BUILD_DIR)/src/tui/theme.o $(BUILD_DIR)/src/tui/demo.o $(BUILD_DIR)/src/layout/layout.o
	$(CC) $(LDFLAGS) -o $@ $^ $(NCURSES_LIBS) $(ELF_LIBS) -lm $(LDLIBS)

$(BUILD_DIR)/test-layout: $(BUILD_DIR)/tests/unit/test_layout.o $(BUILD_DIR)/src/layout/layout.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-workspace: $(BUILD_DIR)/tests/integration/test_workspace.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-tmux: $(BUILD_DIR)/tests/integration/test_tmux.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-mi: $(BUILD_DIR)/tests/unit/test_mi.o $(BUILD_DIR)/src/gdb/mi.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/mi-dump: $(BUILD_DIR)/tests/support/mi_dump.o $(BUILD_DIR)/src/gdb/mi.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-mi-alloc: $(BUILD_DIR)/tests/unit/test_mi_alloc.o $(BUILD_DIR)/src/gdb/mi.o
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@ $^ $(ELF_LIBS) $(LDLIBS)

test-mi: $(BUILD_DIR)/test-mi $(BUILD_DIR)/test-mi-alloc $(BUILD_DIR)/mi-dump
	$(BUILD_DIR)/test-mi tests/fixtures/mi/valid.mi tests/fixtures/mi/invalid.mi
	$(BUILD_DIR)/test-mi-alloc

mi-demo: $(BUILD_DIR)/mi-dump
	$(BUILD_DIR)/mi-dump --chunk 1 tests/fixtures/mi/valid.mi

$(BUILD_DIR)/fake-mi: $(BUILD_DIR)/tests/support/fake_mi.o $(BUILD_DIR)/src/gdb/mi.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-controller: $(BUILD_DIR)/tests/integration/test_controller.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o
	$(CC) $(LDFLAGS) -Wl,--wrap=clock_gettime -o $@ $^ $(ELF_LIBS) $(LDLIBS)

test-controller: $(BUILD_DIR)/test-controller $(BUILD_DIR)/fake-mi $(BUILD_DIR)/controller-demo $(BUILD_DIR)/test-controller-demo
	$(BUILD_DIR)/test-controller $(abspath $(BUILD_DIR)/fake-mi)
	$(BUILD_DIR)/test-controller-demo $(abspath $(BUILD_DIR)/controller-demo) $(abspath $(BUILD_DIR)/fake-mi)

$(BUILD_DIR)/controller-demo: $(BUILD_DIR)/tests/support/controller_demo.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-controller-demo: $(BUILD_DIR)/tests/integration/test_controller_demo.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

controller-demo: $(BUILD_DIR)/controller-demo $(BUILD_DIR)/fake-mi
	$(BUILD_DIR)/controller-demo $(abspath $(BUILD_DIR)/fake-mi)

$(BUILD_DIR)/test-gdb-startup: $(BUILD_DIR)/tests/integration/test_gdb_startup.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

test-gdb-startup: $(BUILD_DIR)/test-gdb-startup
	$(BUILD_DIR)/test-gdb-startup gdb

$(BUILD_DIR)/debug-fixture: tests/fixtures/native/session.c
	mkdir -p $(dir $@)
	$(CC) -std=c17 -Wall -Wextra -Wpedantic -Werror -g -O0 $< -o $@

$(BUILD_DIR)/debug-fixture-cpp: tests/fixtures/native/session.cpp
	mkdir -p $(dir $@)
	$(CXX) -std=c++17 -Wall -Wextra -Wpedantic -Werror -g -O0 $< -o $@

fixtures: $(BUILD_DIR)/debug-fixture $(BUILD_DIR)/debug-fixture-cpp

$(BUILD_DIR)/context-fixture: tests/fixtures/native/context.c
	mkdir -p $(dir $@)
	$(CC) -std=c17 -Wall -Wextra -Wpedantic -Werror -g -O0 -pthread $< -o $@

$(BUILD_DIR)/context-fixture-optimized: tests/fixtures/native/context.c
	mkdir -p $(dir $@)
	$(CC) -std=c17 -Wall -Wextra -Wpedantic -Werror -g -O2 -pthread $< -o $@

$(BUILD_DIR)/context-fixture-stripped: tests/fixtures/native/context.c
	mkdir -p $(dir $@)
	$(CC) -std=c17 -Wall -Wextra -Wpedantic -Werror -O2 -s -pthread $< -o $@

fixtures: $(BUILD_DIR)/context-fixture $(BUILD_DIR)/context-fixture-optimized $(BUILD_DIR)/context-fixture-stripped

$(BUILD_DIR)/code-fixture: tests/fixtures/native/code.c
	mkdir -p $(dir $@)
	$(CC) -std=c17 -Wall -Wextra -Wpedantic -Werror -g -O0 $< -o $@

$(BUILD_DIR)/code-fixture-optimized: tests/fixtures/native/code.c
	mkdir -p $(dir $@)
	$(CC) -std=c17 -Wall -Wextra -Wpedantic -Werror -g -O2 $< -o $@

$(BUILD_DIR)/code-fixture-stripped: tests/fixtures/native/code.c
	mkdir -p $(dir $@)
	$(CC) -std=c17 -Wall -Wextra -Wpedantic -Werror -O2 -s $< -o $@

$(BUILD_DIR)/code-fixture-cpp: tests/fixtures/native/code.cpp
	mkdir -p $(dir $@)
	$(CXX) -std=c++17 -Wall -Wextra -Wpedantic -Werror -g -O0 $< -o $@

$(BUILD_DIR)/code-fixture-relocated: tests/fixtures/native/relocated/main.c tests/fixtures/native/relocated/left/duplicate.c tests/fixtures/native/relocated/right/duplicate.c
	mkdir -p $(dir $@)
	$(CC) -std=c17 -Wall -Wextra -Wpedantic -Werror -g -O0 '-fdebug-prefix-map=$(CURDIR)/tests/fixtures/native/relocated=/the bugger build tree' $(abspath $^) -o $@

fixtures: $(BUILD_DIR)/code-fixture $(BUILD_DIR)/code-fixture-optimized $(BUILD_DIR)/code-fixture-stripped $(BUILD_DIR)/code-fixture-cpp $(BUILD_DIR)/code-fixture-relocated

SYMBOL_RUNTIME_OBJECTS = $(addprefix $(BUILD_DIR)/src/symbol/,prepared.o runtime.o runtime_images.o evidence.o scalar.o scalar_decimal.o artifact.o admission.o budget.o identity.o reader.o companion.o companion_receipt.o companion_metadata.o)

NATIVE_WATCH_OBJECTS = $(BUILD_DIR)/src/model/native_watch.o $(SYMBOL_RUNTIME_OBJECTS)

NATIVE_OBJECTS = $(BUILD_DIR)/src/session/paths.o $(BUILD_DIR)/src/session/native.o $(BUILD_DIR)/src/session/session.o $(BUILD_DIR)/src/session/openocd.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o $(BUILD_DIR)/src/model/context.o $(BUILD_DIR)/src/model/code.o $(BUILD_DIR)/src/model/browse.o $(BUILD_DIR)/src/model/monitor.o $(BUILD_DIR)/src/model/mmio.o $(BUILD_DIR)/src/model/images.o $(BUILD_DIR)/src/model/breakpoints.o $(BUILD_DIR)/src/model/registers.o $(BUILD_DIR)/src/model/memory.o $(BUILD_DIR)/src/model/stack.o $(BUILD_DIR)/src/model/variables.o $(NATIVE_WATCH_OBJECTS)

$(BUILD_DIR)/test-native-words: $(BUILD_DIR)/tests/unit/test_native_words.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-native: $(BUILD_DIR)/tests/integration/test_native.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-native-tui: $(BUILD_DIR)/tests/integration/test_native_tui.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

test-native: all $(BUILD_DIR)/test-acceptance-native $(BUILD_DIR)/test-native $(BUILD_DIR)/test-native-tui $(BUILD_DIR)/test-context-native $(BUILD_DIR)/test-context-tui $(BUILD_DIR)/test-code-native $(BUILD_DIR)/test-code-tui fixtures
	$(BUILD_DIR)/test-acceptance-native $(abspath $(BUILD_DIR)/variables-fixture) $(abspath $(BUILD_DIR)/variables-fixture-cpp)
	$(BUILD_DIR)/test-native $(abspath $(BUILD_DIR)/debug-fixture) $(abspath $(BUILD_DIR)/debug-fixture-cpp)
	$(BUILD_DIR)/test-native-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/debug-fixture)
	TB_CONSOLE_TEST_TMUX=1 $(BUILD_DIR)/test-native-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/debug-fixture)
	$(BUILD_DIR)/test-keybinds-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/debug-fixture)
	TB_KEYBINDS_TEST_TMUX=1 $(BUILD_DIR)/test-keybinds-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/debug-fixture)
	$(BUILD_DIR)/test-context-native $(abspath $(BUILD_DIR)/context-fixture) $(abspath $(BUILD_DIR)/context-fixture-optimized) $(abspath $(BUILD_DIR)/context-fixture-stripped)
	$(BUILD_DIR)/test-context-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/context-fixture)
	TB_CONTEXT_DELAY=1 $(BUILD_DIR)/test-context-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/context-fixture)
	TB_CONTEXT_DELAY=1 TB_CONTEXT_TIMEOUT=1 $(BUILD_DIR)/test-context-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/context-fixture)
	$(BUILD_DIR)/test-code-native $(abspath $(BUILD_DIR)/code-fixture) $(abspath $(BUILD_DIR)/code-fixture-optimized) $(abspath $(BUILD_DIR)/code-fixture-stripped) $(abspath $(BUILD_DIR)/code-fixture-cpp) $(abspath $(BUILD_DIR)/code-fixture-relocated) $(abspath tests/fixtures/native/relocated)
	$(BUILD_DIR)/test-code-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/code-fixture) $(abspath $(BUILD_DIR)/debug-fixture)

$(BUILD_DIR)/test-context-native: $(BUILD_DIR)/tests/integration/test_context_native.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-context-tui: $(BUILD_DIR)/tests/integration/test_context_tui.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-code-native: $(BUILD_DIR)/tests/integration/test_code_native.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-code: $(BUILD_DIR)/tests/integration/test_code.o $(BUILD_DIR)/src/model/code.o $(BUILD_DIR)/src/model/browse.o $(BUILD_DIR)/src/model/monitor.o $(BUILD_DIR)/src/model/mmio.o $(BUILD_DIR)/src/model/images.o $(BUILD_DIR)/src/model/context.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o $(BUILD_DIR)/src/session/paths.o $(SYMBOL_RUNTIME_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-code-tui: $(BUILD_DIR)/tests/integration/test_code_tui.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

test-tmux: all $(BUILD_DIR)/test-tmux
	$(BUILD_DIR)/test-tmux $(abspath $(BINARY))

$(BUILD_DIR)/test-context: $(BUILD_DIR)/tests/integration/test_context.o $(BUILD_DIR)/src/model/context.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

test: all test-mi test-controller $(BUILD_DIR)/test-code $(BUILD_DIR)/test-context $(BUILD_DIR)/test-native-words $(BUILD_DIR)/test-unit $(BUILD_DIR)/test-layout $(BUILD_DIR)/test-render $(BUILD_DIR)/test-cli $(BUILD_DIR)/test-tui $(BUILD_DIR)/test-workspace
	$(BUILD_DIR)/test-images
	$(BUILD_DIR)/test-browse
	$(BUILD_DIR)/test-monitor tests/fixtures/mi/openocd-monitor.mi tests/fixtures/mi/openocd-widths.mi
	$(BUILD_DIR)/test-mmio $(abspath $(BUILD_DIR)/fake-mi)
	$(BUILD_DIR)/test-mmio-memory $(abspath $(BUILD_DIR)/fake-mi)
	$(BUILD_DIR)/test-mmio-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/fake-mi)
	$(BUILD_DIR)/test-image-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/fake-mi)
	$(BUILD_DIR)/test-registers $(abspath $(BUILD_DIR)/fake-mi)
	$(BUILD_DIR)/test-memory $(abspath $(BUILD_DIR)/fake-mi)
	$(BUILD_DIR)/test-variables $(abspath $(BUILD_DIR)/fake-mi)
	$(BUILD_DIR)/test-breakpoints $(abspath $(BUILD_DIR)/fake-mi)
	$(BUILD_DIR)/test-setup-breakpoints $(abspath $(BUILD_DIR)/fake-mi)
	$(BUILD_DIR)/test-code $(abspath $(BUILD_DIR)/fake-mi)
	$(BUILD_DIR)/test-context $(abspath $(BUILD_DIR)/fake-mi)
	$(BUILD_DIR)/test-native-words
	$(BUILD_DIR)/test-unit
	$(BUILD_DIR)/test-layout
	$(BUILD_DIR)/test-render
	$(BUILD_DIR)/test-cli $(abspath $(BINARY))
	$(BUILD_DIR)/test-tui $(abspath $(BINARY))
	$(BUILD_DIR)/test-workspace $(abspath $(BINARY))

$(BUILD_DIR)/test-images: $(BUILD_DIR)/tests/unit/test_images.o $(BUILD_DIR)/src/model/images.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-monitor: $(BUILD_DIR)/tests/unit/test_monitor.o $(BUILD_DIR)/src/model/monitor.o $(BUILD_DIR)/src/gdb/mi.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

# Physical, text-only framing probe: built on request, never run by test-ci.
$(BUILD_DIR)/test-monitor-hardware: $(BUILD_DIR)/tests/integration/test_monitor_hardware.o $(BUILD_DIR)/src/model/monitor.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD_DIR)/test-browse: $(BUILD_DIR)/tests/unit/test_browse.o $(BUILD_DIR)/src/model/browse.o
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc,--wrap=calloc,--wrap=free -o $@ $^ $(LDLIBS)

test: $(BUILD_DIR)/test-browse $(BUILD_DIR)/test-monitor

test: $(BUILD_DIR)/test-images

$(BUILD_DIR)/test-breakpoints: $(BUILD_DIR)/tests/integration/test_breakpoints.o $(BUILD_DIR)/src/model/breakpoints.o $(BUILD_DIR)/src/model/memory.o $(BUILD_DIR)/src/model/context.o $(BUILD_DIR)/src/model/code.o $(BUILD_DIR)/src/model/browse.o $(BUILD_DIR)/src/model/monitor.o $(BUILD_DIR)/src/model/mmio.o $(BUILD_DIR)/src/model/images.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o $(BUILD_DIR)/src/session/paths.o $(SYMBOL_RUNTIME_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-setup-breakpoints: $(BUILD_DIR)/tests/integration/test_setup_breakpoints.o $(BUILD_DIR)/src/model/breakpoints.o $(BUILD_DIR)/src/model/memory.o $(BUILD_DIR)/src/model/context.o $(BUILD_DIR)/src/model/code.o $(BUILD_DIR)/src/model/browse.o $(BUILD_DIR)/src/model/monitor.o $(BUILD_DIR)/src/model/mmio.o $(BUILD_DIR)/src/model/images.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o $(BUILD_DIR)/src/session/paths.o $(SYMBOL_RUNTIME_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

test: $(BUILD_DIR)/test-setup-breakpoints

test: $(BUILD_DIR)/test-breakpoints

$(BUILD_DIR)/test-registers: $(BUILD_DIR)/tests/integration/test_registers.o $(BUILD_DIR)/src/model/registers.o $(BUILD_DIR)/src/model/context.o $(BUILD_DIR)/src/model/code.o $(BUILD_DIR)/src/model/browse.o $(BUILD_DIR)/src/model/monitor.o $(BUILD_DIR)/src/model/mmio.o $(BUILD_DIR)/src/model/images.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o $(BUILD_DIR)/src/session/paths.o $(SYMBOL_RUNTIME_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

test: $(BUILD_DIR)/test-registers

.PHONY: test-m09-model
test-m09-model: $(BUILD_DIR)/test-registers $(BUILD_DIR)/fake-mi
	$(BUILD_DIR)/test-registers $(abspath $(BUILD_DIR)/fake-mi)

$(BUILD_DIR)/test-registers-native: $(BUILD_DIR)/tests/integration/test_registers_native.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-registers-tui: $(BUILD_DIR)/tests/integration/test_registers_tui.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-m09-native
test-m09-native: all $(BUILD_DIR)/test-registers-native $(BUILD_DIR)/test-registers-tui $(BUILD_DIR)/code-fixture
	$(BUILD_DIR)/test-registers-native $(abspath $(BUILD_DIR)/code-fixture)
	$(BUILD_DIR)/test-registers-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/code-fixture)

test-native: test-m09-native

-include $(BUILD_DIR)/tests/integration/test_registers.d $(BUILD_DIR)/tests/integration/test_registers_native.d $(BUILD_DIR)/tests/integration/test_registers_tui.d

$(BUILD_DIR)/test-memory: $(BUILD_DIR)/tests/integration/test_memory.o $(BUILD_DIR)/src/model/memory.o $(BUILD_DIR)/src/model/context.o $(BUILD_DIR)/src/model/code.o $(BUILD_DIR)/src/model/browse.o $(BUILD_DIR)/src/model/monitor.o $(BUILD_DIR)/src/model/mmio.o $(BUILD_DIR)/src/model/images.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o $(BUILD_DIR)/src/session/paths.o $(SYMBOL_RUNTIME_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

test: $(BUILD_DIR)/test-memory

.PHONY: test-m10-model
test-m10-model: $(BUILD_DIR)/test-memory $(BUILD_DIR)/fake-mi
	$(BUILD_DIR)/test-memory $(abspath $(BUILD_DIR)/fake-mi)

-include $(BUILD_DIR)/tests/integration/test_memory.d

$(BUILD_DIR)/memory-fixture: tests/fixtures/native/memory.c
	mkdir -p $(dir $@)
	$(CC) -std=c17 -Wall -Wextra -Wpedantic -Werror -g -O0 $< -o $@

fixtures: $(BUILD_DIR)/memory-fixture

$(BUILD_DIR)/test-memory-native: $(BUILD_DIR)/tests/integration/test_memory_native.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-memory-tui: $(BUILD_DIR)/tests/integration/test_memory_tui.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-m10-native
test-m10-native: all $(BUILD_DIR)/test-memory-native $(BUILD_DIR)/test-memory-tui $(BUILD_DIR)/memory-fixture
	$(BUILD_DIR)/test-memory-native $(abspath $(BUILD_DIR)/memory-fixture)
	$(BUILD_DIR)/test-memory-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/memory-fixture)

test-native: test-m10-native

$(BUILD_DIR)/test-variables: $(BUILD_DIR)/tests/integration/test_variables.o $(BUILD_DIR)/src/model/variables.o $(NATIVE_WATCH_OBJECTS) $(BUILD_DIR)/src/model/memory.o $(BUILD_DIR)/src/model/context.o $(BUILD_DIR)/src/model/code.o $(BUILD_DIR)/src/model/browse.o $(BUILD_DIR)/src/model/monitor.o $(BUILD_DIR)/src/model/mmio.o $(BUILD_DIR)/src/model/images.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o $(BUILD_DIR)/src/session/paths.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-m11-model
test-m11-model: $(BUILD_DIR)/test-variables $(BUILD_DIR)/fake-mi
	$(BUILD_DIR)/test-variables $(abspath $(BUILD_DIR)/fake-mi)

test: $(BUILD_DIR)/test-variables

-include $(BUILD_DIR)/tests/integration/test_variables.d

$(BUILD_DIR)/variables-fixture: tests/fixtures/native/variables.c
	mkdir -p $(dir $@)
	$(CC) -D_POSIX_C_SOURCE=200809L -std=c17 -Wall -Wextra -Wpedantic -Werror -g -O0 $< -o $@

$(BUILD_DIR)/variables-fixture-cpp: tests/fixtures/native/variables.cpp tests/fixtures/native/variables.c
	mkdir -p $(dir $@)
	$(CXX) -std=c++17 -Wall -Wextra -Wpedantic -Werror -g -O0 $< -o $@

$(BUILD_DIR)/variables-fixture-optimized: tests/fixtures/native/variables.c
	mkdir -p $(dir $@)
	$(CC) -D_POSIX_C_SOURCE=200809L -std=c17 -Wall -Wextra -Wpedantic -Werror -g -O2 $< -o $@

$(BUILD_DIR)/test-variables-native: $(BUILD_DIR)/tests/integration/test_variables_native.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-variables-tui: $(BUILD_DIR)/tests/integration/test_variables_tui.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-m11-native test-m11-tui
test-m11-tui: all $(BUILD_DIR)/test-variables-tui $(BUILD_DIR)/variables-fixture
	$(BUILD_DIR)/test-variables-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/variables-fixture)

test-m11-native: all $(BUILD_DIR)/test-variables-native $(BUILD_DIR)/test-variables-tui $(BUILD_DIR)/variables-fixture $(BUILD_DIR)/variables-fixture-cpp $(BUILD_DIR)/variables-fixture-optimized
	$(BUILD_DIR)/test-variables-native $(abspath $(BUILD_DIR)/variables-fixture) $(abspath $(BUILD_DIR)/variables-fixture-cpp) $(abspath $(BUILD_DIR)/variables-fixture-optimized)
	$(BUILD_DIR)/test-variables-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/variables-fixture)

fixtures: $(BUILD_DIR)/variables-fixture $(BUILD_DIR)/variables-fixture-cpp $(BUILD_DIR)/variables-fixture-optimized
test-native: test-m11-native
-include $(BUILD_DIR)/tests/integration/test_variables_native.d $(BUILD_DIR)/tests/integration/test_variables_tui.d

-include $(BUILD_DIR)/tests/integration/test_memory_native.d $(BUILD_DIR)/tests/integration/test_memory_tui.d

$(BUILD_DIR)/break-fixture: tests/fixtures/native/breakpoints.c
	mkdir -p $(dir $@)
	$(CC) -std=c17 -Wall -Wextra -Wpedantic -Werror -g -O0 $< -o $@ -ldl

$(BUILD_DIR)/break-fixture-cpp: tests/fixtures/native/breakpoints.cpp
	mkdir -p $(dir $@)
	$(CXX) -std=c++17 -Wall -Wextra -Wpedantic -Werror -g -O0 $< -o $@

$(BUILD_DIR)/break-fixture-library.so: tests/fixtures/native/breakpoints_library.c
	mkdir -p $(dir $@)
	$(CC) -std=c17 -Wall -Wextra -Wpedantic -Werror -g -O0 -fPIC -shared $< -o $@

fixtures: $(BUILD_DIR)/break-fixture $(BUILD_DIR)/break-fixture-cpp $(BUILD_DIR)/break-fixture-library.so

$(BUILD_DIR)/test-break-native: $(BUILD_DIR)/tests/integration/test_break_native.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-m08-native
test-m08-native: all $(BUILD_DIR)/test-break-native $(BUILD_DIR)/break-fixture $(BUILD_DIR)/break-fixture-cpp $(BUILD_DIR)/break-fixture-library.so
	$(BUILD_DIR)/test-break-native $(abspath $(BUILD_DIR)/break-fixture) $(abspath $(BUILD_DIR)/break-fixture-cpp) $(abspath $(BUILD_DIR)/break-fixture-library.so)
	$(BUILD_DIR)/test-break-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/break-fixture)

$(BUILD_DIR)/test-break-tui: $(BUILD_DIR)/tests/integration/test_break_tui.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

test-m08-native: $(BUILD_DIR)/test-break-tui

test-native: test-m08-native

# Separate artifacts keep instrumentation out of the normal executable.
$(BUILD_DIR)/test-watchpoints: $(BUILD_DIR)/tests/integration/test_watchpoints.o $(BUILD_DIR)/src/model/breakpoints.o $(BUILD_DIR)/src/model/memory.o $(BUILD_DIR)/src/model/context.o $(BUILD_DIR)/src/model/code.o $(BUILD_DIR)/src/model/browse.o $(BUILD_DIR)/src/model/monitor.o $(BUILD_DIR)/src/model/mmio.o $(BUILD_DIR)/src/model/images.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o $(BUILD_DIR)/src/session/paths.o $(SYMBOL_RUNTIME_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-m12-model
test-m12-model: $(BUILD_DIR)/test-watchpoints $(BUILD_DIR)/fake-mi
	$(BUILD_DIR)/test-watchpoints $(abspath $(BUILD_DIR)/fake-mi)

$(BUILD_DIR)/test-profiles: $(BUILD_DIR)/tests/unit/test_profiles.o $(BUILD_DIR)/src/session/profiles.o $(BUILD_DIR)/src/session/setup.o $(BUILD_DIR)/src/session/paths.o
	$(CC) $(LDFLAGS) -o $@ $^ $(JSON_LIBS) $(LDLIBS)

.PHONY: test-m13-model
$(BUILD_DIR)/test-profile-sources: $(BUILD_DIR)/tests/integration/test_profile_sources.o $(BUILD_DIR)/src/model/code.o $(BUILD_DIR)/src/model/browse.o $(BUILD_DIR)/src/model/monitor.o $(BUILD_DIR)/src/model/mmio.o $(BUILD_DIR)/src/model/images.o $(BUILD_DIR)/src/model/context.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o $(BUILD_DIR)/src/session/paths.o $(SYMBOL_RUNTIME_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

test-m13-model: $(BUILD_DIR)/test-profiles $(BUILD_DIR)/test-profile-sources $(BUILD_DIR)/fake-mi
	$(BUILD_DIR)/test-profiles
	$(BUILD_DIR)/test-profile-sources $(abspath $(BUILD_DIR)/fake-mi)

test: test-m13-model
$(BUILD_DIR)/test-setup-capture: $(BUILD_DIR)/tests/unit/test_setup_capture.o $(BUILD_DIR)/src/tui/setup_capture.o $(BUILD_DIR)/src/session/setup.o $(BUILD_DIR)/src/session/profiles.o $(BUILD_DIR)/src/layout/layout.o $(BUILD_DIR)/src/tui/demo.o $(NATIVE_OBJECTS) $(BUILD_DIR)/src/session/paths.o
	$(CC) $(LDFLAGS) -o $@ $^ $(JSON_LIBS) $(ELF_LIBS) $(LDLIBS)

.PHONY: test-setup-capture
test-setup-capture: $(BUILD_DIR)/test-setup-capture
	$(BUILD_DIR)/test-setup-capture

test: test-setup-capture
.PHONY: test-setup-tmux
test-setup-tmux: all $(BUILD_DIR)/test-profiles-tui $(BUILD_DIR)/debug-fixture
	TB_PROFILE_SETUP_TMUX=1 $(BUILD_DIR)/test-profiles-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/debug-fixture) --native

test-tmux: test-setup-tmux
-include $(BUILD_DIR)/tests/unit/test_setup_capture.d $(BUILD_DIR)/tests/unit/test_setup_restore.d $(BUILD_DIR)/tests/unit/test_profiles.d $(BUILD_DIR)/tests/integration/test_profile_sources.d

$(BUILD_DIR)/test-profiles-tui: $(BUILD_DIR)/tests/integration/test_profiles_tui.o $(BUILD_DIR)/tests/support/terminal.o $(BUILD_DIR)/src/session/profiles.o $(BUILD_DIR)/src/session/setup.o $(BUILD_DIR)/src/tui/keybinds.o $(BUILD_DIR)/src/session/paths.o
	$(CC) $(LDFLAGS) -o $@ $^ $(JSON_LIBS) $(LDLIBS)

.PHONY: test-m13-tui test-m13-native
test-m13-tui: all $(BUILD_DIR)/test-profiles-tui $(BUILD_DIR)/debug-fixture
	$(BUILD_DIR)/test-profiles-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/debug-fixture)

$(BUILD_DIR)/test-profiles-native: $(BUILD_DIR)/tests/integration/test_profiles_native.o $(BUILD_DIR)/src/session/profiles.o $(BUILD_DIR)/src/session/setup.o $(NATIVE_OBJECTS) $(BUILD_DIR)/src/session/paths.o
	$(CC) $(LDFLAGS) -o $@ $^ $(JSON_LIBS) $(ELF_LIBS) $(LDLIBS)

test-m13-native: all $(BUILD_DIR)/test-profiles-native $(BUILD_DIR)/test-profiles-tui $(BUILD_DIR)/debug-fixture $(BUILD_DIR)/code-fixture-relocated
	$(BUILD_DIR)/test-profiles-native $(abspath $(BUILD_DIR)/code-fixture-relocated) $(abspath tests/fixtures/native/relocated)
	$(BUILD_DIR)/test-profiles-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/debug-fixture) --native

$(BUILD_DIR)/test-setup-restore: $(BUILD_DIR)/tests/integration/test_setup_restore.o $(BUILD_DIR)/src/tui/setup_restore.o $(BUILD_DIR)/src/tui/setup_capture.o $(BUILD_DIR)/src/session/setup.o $(BUILD_DIR)/src/layout/layout.o $(BUILD_DIR)/src/tui/demo.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(JSON_LIBS) $(ELF_LIBS) $(LDLIBS)

.PHONY: test-setup-restore
test-setup-restore: all $(BUILD_DIR)/test-setup-restore $(BUILD_DIR)/debug-fixture
	$(BUILD_DIR)/test-setup-restore $(abspath $(BUILD_DIR)/debug-fixture) $(abspath tests/fixtures/native/session.c)

test-native: test-setup-restore
-include $(BUILD_DIR)/tests/integration/test_setup_restore.d

test-native: test-m13-native
-include $(BUILD_DIR)/tests/integration/test_profiles_tui.d $(BUILD_DIR)/tests/integration/test_profiles_native.d

.PHONY: test-m12-slow
test-m12-slow: $(BUILD_DIR)/test-watchpoints $(BUILD_DIR)/fake-mi
	$(BUILD_DIR)/test-watchpoints $(abspath $(BUILD_DIR)/fake-mi) --slow

test: test-m12-model
-include $(BUILD_DIR)/tests/integration/test_watchpoints.d

$(BUILD_DIR)/watch-fixture: tests/fixtures/native/watchpoints.c
	mkdir -p $(dir $@)
	$(CC) -std=c17 -Wall -Wextra -Wpedantic -Werror -g -O0 $< -o $@

$(BUILD_DIR)/test-watchpoints-native: $(BUILD_DIR)/tests/integration/test_watchpoints_native.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-m12-native
$(BUILD_DIR)/test-watchpoints-tui: $(BUILD_DIR)/tests/integration/test_watchpoints_tui.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

test-m12-native: all $(BUILD_DIR)/test-watchpoints-native $(BUILD_DIR)/test-watchpoints-tui $(BUILD_DIR)/watch-fixture
	$(BUILD_DIR)/test-watchpoints-native $(abspath $(BUILD_DIR)/watch-fixture)
	$(BUILD_DIR)/test-watchpoints-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/watch-fixture)

.PHONY: test-m12-tui
test-m12-tui: all $(BUILD_DIR)/test-watchpoints-tui $(BUILD_DIR)/watch-fixture
	$(BUILD_DIR)/test-watchpoints-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/watch-fixture)

fixtures: $(BUILD_DIR)/watch-fixture
test-native: test-m12-native
-include $(BUILD_DIR)/tests/integration/test_watchpoints_native.d $(BUILD_DIR)/tests/integration/test_watchpoints_tui.d

sanitize:
	UBSAN_OPTIONS=halt_on_error=1 $(MAKE) BUILD_DIR=build/sanitize \
		CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
		LDFLAGS='-fsanitize=address,undefined' test

sanitize-native:
	UBSAN_OPTIONS=halt_on_error=1 $(MAKE) BUILD_DIR=build/sanitize \
		CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
		LDFLAGS='-fsanitize=address,undefined' test-native

analyze:
# Annex K replacements such as snprintf_s are not provided by Linux libc.
	clang-tidy $(SOURCES) --checks='-*,clang-analyzer-*,bugprone-*,-clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling' \
		--warnings-as-errors='*' -- \
		$(PROJECT_CPPFLAGS) $(PROJECT_CFLAGS)

clean:
	rm -rf build

-include $(OBJECTS:.o=.d) $(BUILD_DIR)/tests/unit/test_demo.d \
	$(BUILD_DIR)/tests/integration/test_cli.d $(BUILD_DIR)/tests/integration/test_tui.d \
	$(BUILD_DIR)/tests/support/terminal.d $(BUILD_DIR)/tests/unit/test_render.d \
	$(BUILD_DIR)/tests/unit/test_layout.d $(BUILD_DIR)/tests/integration/test_workspace.d \
	$(BUILD_DIR)/tests/integration/test_tmux.d $(BUILD_DIR)/tests/unit/test_mi.d \
	$(BUILD_DIR)/tests/unit/test_mi_alloc.d $(BUILD_DIR)/tests/support/mi_dump.d \
	$(BUILD_DIR)/tests/integration/test_controller.d $(BUILD_DIR)/tests/support/fake_mi.d

-include $(BUILD_DIR)/tests/support/controller_demo.d $(BUILD_DIR)/tests/integration/test_controller_demo.d \
	$(BUILD_DIR)/tests/integration/test_gdb_startup.d $(BUILD_DIR)/tests/unit/test_native_words.d \
	$(BUILD_DIR)/tests/integration/test_native.d $(BUILD_DIR)/tests/integration/test_native_tui.d

-include $(BUILD_DIR)/tests/integration/test_context.d
-include $(BUILD_DIR)/tests/integration/test_context_native.d
-include $(BUILD_DIR)/tests/integration/test_context_tui.d
-include $(BUILD_DIR)/tests/integration/test_code.d $(BUILD_DIR)/tests/integration/test_code_native.d $(BUILD_DIR)/tests/integration/test_code_tui.d
-include $(BUILD_DIR)/tests/unit/test_images.d $(BUILD_DIR)/tests/integration/test_breakpoints.d $(BUILD_DIR)/tests/integration/test_setup_breakpoints.d
-include $(BUILD_DIR)/tests/integration/test_break_native.d $(BUILD_DIR)/tests/integration/test_break_tui.d

.PHONY: test-m14-model test-m14-native
test-m14-model: $(BUILD_DIR)/test-context $(BUILD_DIR)/test-native-words $(BUILD_DIR)/fake-mi
	$(BUILD_DIR)/test-context $(abspath $(BUILD_DIR)/fake-mi)
	$(BUILD_DIR)/test-native-words

$(BUILD_DIR)/test-acceptance-native: $(BUILD_DIR)/tests/integration/test_acceptance_native.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

test-m14-native: all $(BUILD_DIR)/test-acceptance-native $(BUILD_DIR)/test-context-native $(BUILD_DIR)/test-context-tui fixtures
	$(BUILD_DIR)/test-acceptance-native $(abspath $(BUILD_DIR)/variables-fixture) $(abspath $(BUILD_DIR)/variables-fixture-cpp)
	$(BUILD_DIR)/test-context-native $(abspath $(BUILD_DIR)/context-fixture) $(abspath $(BUILD_DIR)/context-fixture-optimized) $(abspath $(BUILD_DIR)/context-fixture-stripped)
	$(BUILD_DIR)/test-context-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/context-fixture)

-include $(BUILD_DIR)/tests/integration/test_acceptance_native.d

.PHONY: test-m15-model
test-m15-model: $(BUILD_DIR)/test-remote $(BUILD_DIR)/fake-mi
	$(BUILD_DIR)/test-remote $(abspath $(BUILD_DIR)/fake-mi)

$(BUILD_DIR)/test-remote: $(BUILD_DIR)/tests/integration/test_remote.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

-include $(BUILD_DIR)/tests/integration/test_remote.d

.PHONY: test-m15-native
$(BUILD_DIR)/remote-fixture: tests/fixtures/native/remote.c
	mkdir -p $(dir $@)
	$(CC) -std=c17 -Wall -Wextra -Wpedantic -Werror -O0 -g $< -o $@

fixtures: $(BUILD_DIR)/remote-fixture

$(BUILD_DIR)/test-remote-native: $(BUILD_DIR)/tests/integration/test_remote_native.o $(BUILD_DIR)/tests/support/terminal.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

test-m15-native: all $(BUILD_DIR)/test-remote-native $(BUILD_DIR)/remote-fixture
	$(BUILD_DIR)/test-remote-native $(abspath $(BUILD_DIR)/remote-fixture) --tui $(abspath $(BINARY))

test: test-m15-model
-include $(BUILD_DIR)/tests/integration/test_remote_native.d

$(BUILD_DIR)/test-openocd: $(BUILD_DIR)/tests/unit/test_openocd.o $(BUILD_DIR)/src/session/openocd.o $(BUILD_DIR)/src/session/paths.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD_DIR)/fake-openocd: $(BUILD_DIR)/tests/support/fake_openocd.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-m16-model
test-m16-model: $(BUILD_DIR)/test-openocd
	$(BUILD_DIR)/test-openocd

test: test-m16-model
-include $(BUILD_DIR)/tests/unit/test_openocd.d $(BUILD_DIR)/tests/support/fake_openocd.d

$(BUILD_DIR)/test-openocd-server: $(BUILD_DIR)/tests/integration/test_openocd_server.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-m16-server test-m16-slow
test-m16-server: $(BUILD_DIR)/test-openocd-server $(BUILD_DIR)/fake-openocd $(BUILD_DIR)/fake-mi
	$(BUILD_DIR)/test-openocd-server $(abspath $(BUILD_DIR)/fake-openocd) $(abspath $(BUILD_DIR)/fake-mi)

test-m16-slow: $(BUILD_DIR)/test-openocd-server $(BUILD_DIR)/fake-openocd $(BUILD_DIR)/fake-mi
	$(BUILD_DIR)/test-openocd-server $(abspath $(BUILD_DIR)/fake-openocd) $(abspath $(BUILD_DIR)/fake-mi) --timeout

-include $(BUILD_DIR)/tests/integration/test_openocd_server.d

$(BUILD_DIR)/test-openocd-tui: $(BUILD_DIR)/tests/integration/test_openocd_tui.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-m16-tui
test-m16-tui: all $(BUILD_DIR)/test-openocd-tui $(BUILD_DIR)/fake-openocd $(BUILD_DIR)/fake-mi
	$(BUILD_DIR)/test-openocd-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/fake-openocd) $(abspath $(BUILD_DIR)/fake-mi)

-include $(BUILD_DIR)/tests/integration/test_openocd_tui.d

$(BUILD_DIR)/test-openocd-real: $(BUILD_DIR)/tests/integration/test_openocd_real.o $(BUILD_DIR)/src/session/openocd.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o $(BUILD_DIR)/src/session/paths.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-m16-openocd
test-m16-openocd: $(BUILD_DIR)/test-openocd-real
	$(BUILD_DIR)/test-openocd-real openocd

-include $(BUILD_DIR)/tests/integration/test_openocd_real.d

# Optional physical-acceptance fixtures. Building never connects or programs.
ARM_CC ?= arm-none-eabi-gcc
ARM_GDB ?= arm-none-eabi-gdb
STM32_FIXTURE := tests/fixtures/embedded/stm32f446re
M17_WORKLOAD := tests/fixtures/embedded/workload.c
M17_WORKLOAD_HEADER := tests/fixtures/embedded/workload.h
STM32_FLAGS := -mcpu=cortex-m4 -mthumb -mfloat-abi=soft -Og -g3 \
	-ffreestanding -fno-builtin -fno-omit-frame-pointer -fno-optimize-sibling-calls \
	-ffunction-sections -fdata-sections -nostdlib $(PROJECT_CFLAGS)

$(BUILD_DIR)/m17/stm32f446re/firmware.elf: $(STM32_FIXTURE)/firmware.c $(STM32_FIXTURE)/startup.S $(STM32_FIXTURE)/firmware.ld $(M17_WORKLOAD) $(M17_WORKLOAD_HEADER) Makefile
	mkdir -p $(dir $@)
	$(ARM_CC) $(STM32_FLAGS) -Wl,--gc-sections,--build-id=none,-Map,$(@:.elf=.map) \
		-T$(STM32_FIXTURE)/firmware.ld $(STM32_FIXTURE)/startup.S $(STM32_FIXTURE)/firmware.c $(M17_WORKLOAD) -o $@

$(BUILD_DIR)/m17/stm32f446re/firmware-led.elf: $(STM32_FIXTURE)/firmware.c $(STM32_FIXTURE)/startup.S $(STM32_FIXTURE)/firmware.ld $(M17_WORKLOAD) $(M17_WORKLOAD_HEADER) Makefile
	mkdir -p $(dir $@)
	$(ARM_CC) $(STM32_FLAGS) -DTB_FIXTURE_LED=1 -Wl,--gc-sections,--build-id=none,-Map,$(@:.elf=.map) \
		-T$(STM32_FIXTURE)/firmware.ld $(STM32_FIXTURE)/startup.S $(STM32_FIXTURE)/firmware.c $(M17_WORKLOAD) -o $@

$(BUILD_DIR)/test-firmware: $(BUILD_DIR)/tests/unit/test_firmware.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: fixture-m17-stm32 fixture-m17-stm32-led test-m17-fixture
fixture-m17-stm32: $(BUILD_DIR)/m17/stm32f446re/firmware.elf
fixture-m17-stm32-led: $(BUILD_DIR)/m17/stm32f446re/firmware-led.elf
test-m17-fixture: fixture-m17-stm32 fixture-m17-stm32-led $(BUILD_DIR)/test-firmware
	$(BUILD_DIR)/test-firmware $(BUILD_DIR)/m17/stm32f446re/firmware.elf $(BUILD_DIR)/m17/stm32f446re/firmware-led.elf
	$(ARM_GDB) --nx --batch $(BUILD_DIR)/m17/stm32f446re/firmware.elf -ex 'info line fixture_checkpoint' -ex 'disassemble fixture_callee'

-include $(BUILD_DIR)/tests/unit/test_firmware.d

# Opt-in runner: requires an externally started OpenOCD and programmed fixture.
$(BUILD_DIR)/test-board: $(BUILD_DIR)/tests/integration/test_board.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

-include $(BUILD_DIR)/tests/integration/test_board.d

$(BUILD_DIR)/test-board-tui: $(BUILD_DIR)/tests/integration/test_board_tui.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

-include $(BUILD_DIR)/tests/integration/test_board_tui.d

.PHONY: test-m17-offline
test-m17-offline: test-m17-fixture $(BUILD_DIR)/test-board $(BUILD_DIR)/test-board-tui

# Linux x86-64 distribution; target GDB/OpenOCD and shared libraries stay external.
RELEASE_VERSION := $(shell sed -n 's/.*THE_BUGGER_VERSION "\([0-9.]*\)"/\1/p' include/the_bugger/version.h)
RELEASE_DIST_DIR ?= $(BUILD_DIR)/dist/v$(RELEASE_VERSION)
RELEASE_CFLAGS ?= -O2 -g -fPIE -fstack-protector-strong
RELEASE_LDFLAGS ?= -pie -Wl,-z,relro,-z,now
.PHONY: release
release:
	$(MAKE) BUILD_DIR=$(BUILD_DIR)/release-build CPPFLAGS='$(CPPFLAGS) -D_FORTIFY_SOURCE=3' CFLAGS='$(RELEASE_CFLAGS)' LDFLAGS='$(RELEASE_LDFLAGS)' all
	bash tools/package-release.sh $(BUILD_DIR)/release-build/the-bugger $(RELEASE_DIST_DIR)

$(BUILD_DIR)/test-preferences: $(BUILD_DIR)/tests/unit/test_preferences.o $(BUILD_DIR)/src/tui/preferences.o $(BUILD_DIR)/src/tui/theme.o $(BUILD_DIR)/src/tui/keybinds.o
	$(CC) $(LDFLAGS) -o $@ $^ $(NCURSES_LIBS) $(JSON_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-themes-tui: $(BUILD_DIR)/tests/integration/test_themes_tui.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-themes
test-themes: all $(BUILD_DIR)/test-preferences $(BUILD_DIR)/test-render $(BUILD_DIR)/test-themes-tui
	$(BUILD_DIR)/test-preferences
	$(BUILD_DIR)/test-render
	$(BUILD_DIR)/test-themes-tui $(abspath $(BINARY))

test: test-themes

$(BUILD_DIR)/test-keybinds: $(BUILD_DIR)/tests/unit/test_keybinds.o $(BUILD_DIR)/src/tui/keybinds.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-keybinds
$(BUILD_DIR)/test-keybinds-tui: $(BUILD_DIR)/tests/integration/test_keybinds_tui.o $(BUILD_DIR)/tests/support/terminal.o $(BUILD_DIR)/src/tui/preferences.o $(BUILD_DIR)/src/tui/keybinds.o $(BUILD_DIR)/src/tui/theme.o $(BUILD_DIR)/src/session/profiles.o $(BUILD_DIR)/src/session/setup.o $(BUILD_DIR)/src/session/paths.o
	$(CC) $(LDFLAGS) -o $@ $^ $(NCURSES_LIBS) $(JSON_LIBS) $(LDLIBS)

test-keybinds: all $(BUILD_DIR)/test-keybinds $(BUILD_DIR)/test-keybinds-tui
	$(BUILD_DIR)/test-keybinds
	$(BUILD_DIR)/test-keybinds-tui $(abspath $(BINARY))

test: test-keybinds
test-native: $(BUILD_DIR)/test-keybinds-tui

-include $(BUILD_DIR)/tests/unit/test_keybinds.d $(BUILD_DIR)/tests/integration/test_keybinds_tui.d $(BUILD_DIR)/src/tui/keybinds.d

-include $(BUILD_DIR)/tests/unit/test_preferences.d $(BUILD_DIR)/tests/integration/test_themes_tui.d

$(BUILD_DIR)/test-navigation: $(BUILD_DIR)/tests/integration/test_navigation.o $(BUILD_DIR)/tests/support/terminal.o $(BUILD_DIR)/src/tui/preferences.o $(BUILD_DIR)/src/tui/keybinds.o $(BUILD_DIR)/src/tui/theme.o
	$(CC) $(LDFLAGS) -o $@ $^ $(NCURSES_LIBS) $(JSON_LIBS) $(LDLIBS)

.PHONY: test-navigation
test-navigation: all $(BUILD_DIR)/test-navigation
	$(BUILD_DIR)/test-navigation $(abspath $(BINARY))

test: test-navigation
-include $(BUILD_DIR)/tests/integration/test_navigation.d

$(BUILD_DIR)/test-fullscreen: $(BUILD_DIR)/tests/integration/test_fullscreen.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-fullscreen test-fullscreen-native
test-fullscreen: all $(BUILD_DIR)/test-fullscreen
	$(BUILD_DIR)/test-fullscreen $(abspath $(BINARY))
test-fullscreen-native: all $(BUILD_DIR)/test-fullscreen $(BUILD_DIR)/code-fixture
	$(BUILD_DIR)/test-fullscreen $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/code-fixture)

test: test-fullscreen
test-native: test-fullscreen-native
-include $(BUILD_DIR)/tests/integration/test_fullscreen.d

$(BUILD_DIR)/test-editor: $(BUILD_DIR)/tests/unit/test_editor.o $(BUILD_DIR)/src/tui/editor.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-editor
test-editor: $(BUILD_DIR)/test-editor
	$(BUILD_DIR)/test-editor

test: test-editor

-include $(BUILD_DIR)/tests/unit/test_editor.d

$(BUILD_DIR)/test-terminal-description: $(BUILD_DIR)/tests/unit/test_terminal_description.o $(BUILD_DIR)/src/tui/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(NCURSES_LIBS) $(LDLIBS)

$(BUILD_DIR)/test-tmux-colors: $(BUILD_DIR)/tests/integration/test_tmux_colors.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-terminal-description test-tmux-colors
test-terminal-description: $(BUILD_DIR)/test-terminal-description
	$(BUILD_DIR)/test-terminal-description

test-tmux-colors: all $(BUILD_DIR)/test-tmux-colors
	$(BUILD_DIR)/test-tmux-colors $(abspath $(BINARY))

test: test-terminal-description
test-tmux: test-tmux-colors
-include $(BUILD_DIR)/tests/unit/test_terminal_description.d $(BUILD_DIR)/tests/integration/test_tmux_colors.d

$(BUILD_DIR)/test-mmio: $(BUILD_DIR)/tests/integration/test_mmio.o $(BUILD_DIR)/src/model/mmio.o $(BUILD_DIR)/src/model/monitor.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

test: $(BUILD_DIR)/test-mmio

$(BUILD_DIR)/test-mmio-memory: $(BUILD_DIR)/tests/integration/test_mmio_memory.o $(BUILD_DIR)/src/model/memory.o $(BUILD_DIR)/src/model/code.o $(BUILD_DIR)/src/model/browse.o $(BUILD_DIR)/src/model/images.o $(BUILD_DIR)/src/model/context.o $(BUILD_DIR)/src/model/mmio.o $(BUILD_DIR)/src/model/monitor.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o $(BUILD_DIR)/src/session/paths.o $(SYMBOL_RUNTIME_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

test: $(BUILD_DIR)/test-mmio-memory

$(BUILD_DIR)/test-mmio-tui: $(BUILD_DIR)/tests/integration/test_mmio_tui.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

test: $(BUILD_DIR)/test-mmio-tui

$(BUILD_DIR)/test-image-tui: $(BUILD_DIR)/tests/integration/test_image_tui.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

test: $(BUILD_DIR)/test-image-tui

-include $(BUILD_DIR)/tests/integration/test_image_tui.d

# Physical, explicitly named GPIOA_ODR probe: never executed by test-ci.
$(BUILD_DIR)/test-mmio-hardware: $(BUILD_DIR)/tests/integration/test_mmio_hardware.o $(BUILD_DIR)/src/model/mmio.o $(BUILD_DIR)/src/model/monitor.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

-include $(BUILD_DIR)/tests/integration/test_mmio.d $(BUILD_DIR)/tests/integration/test_mmio_memory.d $(BUILD_DIR)/tests/integration/test_mmio_tui.d

# Explicit physical setup validation; never run by test-ci.
$(BUILD_DIR)/test-setup-board: $(BUILD_DIR)/tests/integration/test_setup_board.o $(BUILD_DIR)/src/tui/setup_restore.o $(BUILD_DIR)/src/tui/setup_capture.o $(BUILD_DIR)/src/session/setup.o $(BUILD_DIR)/src/session/profiles.o $(BUILD_DIR)/src/layout/layout.o $(BUILD_DIR)/src/tui/demo.o $(NATIVE_OBJECTS) $(BUILD_DIR)/src/session/paths.o
	$(CC) $(LDFLAGS) -o $@ $^ $(JSON_LIBS) $(ELF_LIBS) $(LDLIBS)

-include $(BUILD_DIR)/tests/integration/test_setup_board.d

$(BUILD_DIR)/test-setup-board-tui: $(BUILD_DIR)/tests/integration/test_setup_board_tui.o $(BUILD_DIR)/tests/support/terminal.o $(BUILD_DIR)/src/tui/setup_capture.o $(BUILD_DIR)/src/session/profiles.o $(BUILD_DIR)/src/session/setup.o $(BUILD_DIR)/src/layout/layout.o $(BUILD_DIR)/src/tui/demo.o $(NATIVE_OBJECTS) $(BUILD_DIR)/src/session/paths.o
	$(CC) $(LDFLAGS) -o $@ $^ $(JSON_LIBS) $(ELF_LIBS) $(LDLIBS)

-include $(BUILD_DIR)/tests/integration/test_setup_board_tui.d

$(BUILD_DIR)/test-stack: $(BUILD_DIR)/tests/integration/test_stack.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-stack
test-stack: $(BUILD_DIR)/test-stack
	$(BUILD_DIR)/test-stack

test: test-stack

-include $(BUILD_DIR)/tests/integration/test_stack.d

$(BUILD_DIR)/stack-fixture: tests/fixtures/native/stack.cpp
	mkdir -p $(BUILD_DIR)
	$(CXX) -std=c++17 -O0 -g3 -Wall -Wextra -Werror -o $@ $<

$(BUILD_DIR)/stack-fixture-stripped: $(BUILD_DIR)/stack-fixture
	cp $< $@
	strip --strip-all $@

$(BUILD_DIR)/test-stack-native: $(BUILD_DIR)/tests/integration/test_stack_native.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-stack-native
test-stack-native: all $(BUILD_DIR)/stack-fixture $(BUILD_DIR)/stack-fixture-stripped $(BUILD_DIR)/stack-fixture-optimized $(BUILD_DIR)/context-fixture $(BUILD_DIR)/test-stack-native
	$(BUILD_DIR)/test-stack-native $(abspath $(BUILD_DIR)/stack-fixture) $(abspath $(BUILD_DIR)/stack-fixture-stripped) $(abspath $(BUILD_DIR)/stack-fixture-optimized) $(abspath $(BUILD_DIR)/context-fixture)

test-native: test-stack-native

-include $(BUILD_DIR)/tests/integration/test_stack_native.d

$(BUILD_DIR)/stack-fixture-optimized: tests/fixtures/native/stack.cpp
	mkdir -p $(BUILD_DIR)
	$(CXX) -std=c++17 -O2 -g3 -Wall -Wextra -Werror -o $@ $<

$(BUILD_DIR)/test-stack-tui: $(BUILD_DIR)/tests/integration/test_stack_tui.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-stack-tui test-stack-tmux
test-stack-tui: all $(BUILD_DIR)/stack-fixture $(BUILD_DIR)/test-stack-tui
	$(BUILD_DIR)/test-stack-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/stack-fixture)

test-stack-tmux: all $(BUILD_DIR)/stack-fixture $(BUILD_DIR)/test-stack-tui
	TB_STACK_TEST_TMUX=1 $(BUILD_DIR)/test-stack-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/stack-fixture)

test-native: test-stack-tui
test-tmux: test-stack-tmux

.PHONY: test-context-tmux
test-context-tmux: all $(BUILD_DIR)/test-context-tui $(BUILD_DIR)/context-fixture
	TB_CONTEXT_TEST_TMUX=1 $(BUILD_DIR)/test-context-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/context-fixture)
	TB_CONTEXT_TEST_TMUX=1 TB_CONTEXT_DELAY=1 $(BUILD_DIR)/test-context-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/context-fixture)
	TB_CONTEXT_TEST_TMUX=1 TB_CONTEXT_DELAY=1 TB_CONTEXT_TIMEOUT=1 $(BUILD_DIR)/test-context-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/context-fixture)

test-tmux: test-context-tmux

-include $(BUILD_DIR)/tests/integration/test_stack_tui.d

# Explicit physical F02 runner; never executed by test-ci.
$(BUILD_DIR)/test-stack-board: $(BUILD_DIR)/tests/integration/test_stack_board.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

-include $(BUILD_DIR)/tests/integration/test_stack_board.d

.PHONY: test-edit-tmux
test-edit-tmux: all $(BUILD_DIR)/test-variables-tui $(BUILD_DIR)/variables-fixture $(BUILD_DIR)/test-memory-tui $(BUILD_DIR)/memory-fixture
	TB_VARIABLES_TEST_TMUX=1 $(BUILD_DIR)/test-variables-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/variables-fixture)
	TB_MEMORY_TEST_TMUX=1 $(BUILD_DIR)/test-memory-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/memory-fixture)

test-tmux: test-edit-tmux

.PHONY: test-script-tmux
test-script-tmux: all $(BUILD_DIR)/test-openocd-tui $(BUILD_DIR)/fake-openocd $(BUILD_DIR)/fake-mi
	TB_OPENOCD_TEST_TMUX=1 $(BUILD_DIR)/test-openocd-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/fake-openocd) $(abspath $(BUILD_DIR)/fake-mi)

test-tmux: test-script-tmux

.PHONY: test-ram-tmux
test-ram-tmux: all $(BUILD_DIR)/test-mmio-tui $(BUILD_DIR)/fake-mi
	TB_RAM_TEST_TMUX=1 $(BUILD_DIR)/test-mmio-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/fake-mi)

test-tmux: test-ram-tmux

$(BUILD_DIR)/test-register-edit-native: $(BUILD_DIR)/tests/integration/test_register_edit_native.o $(NATIVE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-register-edit-native
test-register-edit-native: $(BUILD_DIR)/test-register-edit-native $(BUILD_DIR)/code-fixture
	$(BUILD_DIR)/test-register-edit-native $(abspath $(BUILD_DIR)/code-fixture)

test-native: test-register-edit-native

-include $(BUILD_DIR)/tests/integration/test_register_edit_native.d

$(BUILD_DIR)/test-register-edit: $(BUILD_DIR)/tests/integration/test_register_edit.o $(BUILD_DIR)/src/model/registers.o $(BUILD_DIR)/src/model/context.o $(BUILD_DIR)/src/model/code.o $(BUILD_DIR)/src/model/browse.o $(BUILD_DIR)/src/model/images.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o $(BUILD_DIR)/src/session/paths.o $(SYMBOL_RUNTIME_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-register-edit
test-register-edit: $(BUILD_DIR)/test-register-edit $(BUILD_DIR)/fake-mi
	$(BUILD_DIR)/test-register-edit $(abspath $(BUILD_DIR)/fake-mi)

test: test-register-edit

-include $(BUILD_DIR)/tests/integration/test_register_edit.d

$(BUILD_DIR)/test-register-edit-tui: $(BUILD_DIR)/tests/integration/test_register_edit_tui.o $(BUILD_DIR)/tests/support/terminal.o $(BUILD_DIR)/src/tui/preferences.o $(BUILD_DIR)/src/tui/keybinds.o $(BUILD_DIR)/src/tui/theme.o
	$(CC) $(LDFLAGS) -o $@ $^ $(NCURSES_LIBS) $(JSON_LIBS) $(LDLIBS)

.PHONY: test-register-edit-tui test-register-edit-tmux
test-register-edit-tui: all $(BUILD_DIR)/test-register-edit-tui $(BUILD_DIR)/code-fixture
	$(BUILD_DIR)/test-register-edit-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/code-fixture)
	TB_REGISTER_TEST_VIM=1 $(BUILD_DIR)/test-register-edit-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/code-fixture)

test-register-edit-tmux: all $(BUILD_DIR)/test-register-edit-tui $(BUILD_DIR)/code-fixture
	TB_REGISTER_TEST_VIM=1 TB_REGISTER_TEST_TMUX=1 $(BUILD_DIR)/test-register-edit-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/code-fixture)

test-native: test-register-edit-tui
test-tmux: test-register-edit-tmux

-include $(BUILD_DIR)/tests/integration/test_register_edit_tui.d

$(BUILD_DIR)/test-popups-tui: $(BUILD_DIR)/tests/integration/test_popups_tui.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-popups test-popups-tmux
test-popups: all $(BUILD_DIR)/test-popups-tui $(BUILD_DIR)/code-fixture
	$(BUILD_DIR)/test-popups-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/code-fixture)

test-popups-tmux: all $(BUILD_DIR)/test-popups-tui $(BUILD_DIR)/code-fixture
	TB_POPUPS_TMUX=1 $(BUILD_DIR)/test-popups-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/code-fixture)

test-native: test-popups
test-tmux: test-popups-tmux

-include $(BUILD_DIR)/tests/integration/test_popups_tui.d

$(BUILD_DIR)/test-symbol-primitives: $(BUILD_DIR)/tests/unit/test_symbol_primitives.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/identity.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD_DIR)/test-sha256: $(BUILD_DIR)/tests/unit/test_sha256.o $(BUILD_DIR)/src/symbol/sha256.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-primitives test-sha256
test-symbol-primitives: $(BUILD_DIR)/test-symbol-primitives
	$(BUILD_DIR)/test-symbol-primitives

test-sha256: $(BUILD_DIR)/test-sha256
	$(BUILD_DIR)/test-sha256

test: test-symbol-primitives test-sha256
-include $(BUILD_DIR)/tests/unit/test_symbol_primitives.d $(BUILD_DIR)/tests/unit/test_sha256.d

$(BUILD_DIR)/test-symbol-wire: $(BUILD_DIR)/tests/unit/test_symbol_wire.o $(BUILD_DIR)/src/symbol/wire.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc,--wrap=calloc,--wrap=recvmsg,--wrap=sendmsg,--wrap=send -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-wire
test-symbol-wire: $(BUILD_DIR)/test-symbol-wire
	$(BUILD_DIR)/test-symbol-wire

test: test-symbol-wire
-include $(BUILD_DIR)/tests/unit/test_symbol_wire.d

$(BUILD_DIR)/test-symbol-schedule: $(BUILD_DIR)/tests/unit/test_symbol_schedule.o $(BUILD_DIR)/src/symbol/schedule.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-schedule
test-symbol-schedule: $(BUILD_DIR)/test-symbol-schedule
	$(BUILD_DIR)/test-symbol-schedule

test: test-symbol-schedule
-include $(BUILD_DIR)/tests/unit/test_symbol_schedule.d

$(BUILD_DIR)/test-symbol-process: $(BUILD_DIR)/tests/unit/test_symbol_process.o $(BUILD_DIR)/src/symbol/process.o
	$(CC) $(LDFLAGS) -Wl,--wrap=syscall -Wl,--wrap=waitpid -Wl,--wrap=execve -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-process
test-symbol-process: $(BUILD_DIR)/test-symbol-process
	$(BUILD_DIR)/test-symbol-process

test: test-symbol-process
-include $(BUILD_DIR)/tests/unit/test_symbol_process.d

$(BUILD_DIR)/test-symbol-helper: $(BUILD_DIR)/tests/unit/test_symbol_helper.o $(BUILD_DIR)/src/symbol/helper.o $(BUILD_DIR)/src/symbol/worker.o $(BUILD_DIR)/src/symbol/process.o $(BUILD_DIR)/src/symbol/schedule.o $(BUILD_DIR)/src/symbol/wire.o $(BUILD_DIR)/src/symbol/budget.o $(BUILD_DIR)/src/symbol/operation.o $(BUILD_DIR)/src/symbol/native_image.o $(BUILD_DIR)/src/symbol/native_process.o $(BUILD_DIR)/src/symbol/native_maps.o $(BUILD_DIR)/src/symbol/catalog_plan.o $(BUILD_DIR)/src/symbol/acquire.o $(BUILD_DIR)/src/symbol/storage.o $(BUILD_DIR)/src/symbol/equal.o $(BUILD_DIR)/src/symbol/sha256.o $(BUILD_DIR)/src/symbol/symbols.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/companion_scan.o $(BUILD_DIR)/src/symbol/companion_receipt.o $(BUILD_DIR)/src/symbol/companion_metadata.o $(BUILD_DIR)/src/symbol/crc32.o
	$(CC) $(LDFLAGS) -Wl,--wrap=clock_gettime -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=recvmsg -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-helper
test-symbol-helper: all $(BUILD_DIR)/test-symbol-helper
	$(BUILD_DIR)/test-symbol-helper $(abspath $(BINARY))

test: test-symbol-helper
-include $(BUILD_DIR)/tests/unit/test_symbol_helper.d

$(BUILD_DIR)/test-symbol-helper-native: $(BUILD_DIR)/tests/integration/test_symbol_helper_native.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o $(BUILD_DIR)/src/symbol/helper.o $(BUILD_DIR)/src/symbol/worker.o $(BUILD_DIR)/src/symbol/process.o $(BUILD_DIR)/src/symbol/schedule.o $(BUILD_DIR)/src/symbol/wire.o $(BUILD_DIR)/src/symbol/budget.o $(BUILD_DIR)/src/symbol/operation.o $(BUILD_DIR)/src/symbol/native_image.o $(BUILD_DIR)/src/symbol/native_process.o $(BUILD_DIR)/src/symbol/native_maps.o $(BUILD_DIR)/src/symbol/catalog_plan.o $(BUILD_DIR)/src/symbol/acquire.o $(BUILD_DIR)/src/symbol/storage.o $(BUILD_DIR)/src/symbol/equal.o $(BUILD_DIR)/src/symbol/sha256.o $(BUILD_DIR)/src/symbol/symbols.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/companion_scan.o $(BUILD_DIR)/src/symbol/companion_receipt.o $(BUILD_DIR)/src/symbol/companion_metadata.o $(BUILD_DIR)/src/symbol/crc32.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-helper-native
test-symbol-helper-native: all $(BUILD_DIR)/test-symbol-helper-native $(BUILD_DIR)/test-symbol-helper
	$(BUILD_DIR)/test-symbol-helper-native gdb $(abspath $(BUILD_DIR)/test-symbol-helper)

test-native: test-symbol-helper-native
-include $(BUILD_DIR)/tests/integration/test_symbol_helper_native.d


$(BUILD_DIR)/test-symbol-admission: $(BUILD_DIR)/tests/unit/test_symbol_admission.o $(BUILD_DIR)/src/symbol/admission.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-admission
test-symbol-admission: $(BUILD_DIR)/test-symbol-admission
	$(BUILD_DIR)/test-symbol-admission

test: test-symbol-admission

-include $(BUILD_DIR)/tests/unit/test_symbol_admission.d


$(BUILD_DIR)/test-symbol-acquire: $(BUILD_DIR)/tests/unit/test_symbol_acquire.o $(BUILD_DIR)/src/symbol/acquire.o $(BUILD_DIR)/src/symbol/storage.o $(BUILD_DIR)/src/symbol/sha256.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc,--wrap=pread,--wrap=pwrite,--wrap=close,--wrap=fstatfs -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-acquire
test-symbol-acquire: $(BUILD_DIR)/test-symbol-acquire
	$(BUILD_DIR)/test-symbol-acquire

test: test-symbol-acquire

-include $(BUILD_DIR)/tests/unit/test_symbol_acquire.d


$(BUILD_DIR)/test-symbol-reflink: $(BUILD_DIR)/tests/unit/test_symbol_reflink.o $(BUILD_DIR)/src/symbol/acquire.o $(BUILD_DIR)/src/symbol/storage.o $(BUILD_DIR)/src/symbol/sha256.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=ioctl,--wrap=ftruncate -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-reflink
test-symbol-reflink: $(BUILD_DIR)/test-symbol-reflink
	$(BUILD_DIR)/test-symbol-reflink

test: test-symbol-reflink

-include $(BUILD_DIR)/tests/unit/test_symbol_reflink.d


$(BUILD_DIR)/test-symbol-equal: $(BUILD_DIR)/tests/unit/test_symbol_equal.o $(BUILD_DIR)/src/symbol/equal.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc,--wrap=pread,--wrap=memcmp,--wrap=bcmp -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-equal
test-symbol-equal: $(BUILD_DIR)/test-symbol-equal
	$(BUILD_DIR)/test-symbol-equal

test: test-symbol-equal

-include $(BUILD_DIR)/tests/unit/test_symbol_equal.d


$(BUILD_DIR)/test-symbol-storage: $(BUILD_DIR)/tests/unit/test_symbol_storage.o $(BUILD_DIR)/src/symbol/storage.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-storage
test-symbol-storage: $(BUILD_DIR)/test-symbol-storage
	$(BUILD_DIR)/test-symbol-storage

test: test-symbol-storage

-include $(BUILD_DIR)/tests/unit/test_symbol_storage.d


$(BUILD_DIR)/test-symbol-operation: $(BUILD_DIR)/tests/unit/test_symbol_operation.o $(BUILD_DIR)/src/symbol/operation.o $(BUILD_DIR)/src/symbol/native_image.o $(BUILD_DIR)/src/symbol/native_process.o $(BUILD_DIR)/src/symbol/native_maps.o $(BUILD_DIR)/src/symbol/catalog_plan.o $(BUILD_DIR)/src/symbol/acquire.o $(BUILD_DIR)/src/symbol/storage.o $(BUILD_DIR)/src/symbol/equal.o $(BUILD_DIR)/src/symbol/sha256.o $(BUILD_DIR)/src/symbol/budget.o $(BUILD_DIR)/src/symbol/symbols.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/companion_scan.o $(BUILD_DIR)/src/symbol/companion_receipt.o $(BUILD_DIR)/src/symbol/companion_metadata.o $(BUILD_DIR)/src/symbol/crc32.o
	$(CC) $(LDFLAGS) -o $@ $^ -Wl,--wrap=calloc,--wrap=fstatfs $(LDLIBS)

.PHONY: test-symbol-operation
test-symbol-operation: $(BUILD_DIR)/test-symbol-operation
	$(BUILD_DIR)/test-symbol-operation

test: test-symbol-operation

-include $(BUILD_DIR)/tests/unit/test_symbol_operation.d


$(BUILD_DIR)/test-symbol-resource: $(BUILD_DIR)/tests/unit/test_symbol_resource.o $(BUILD_DIR)/src/symbol/helper.o $(BUILD_DIR)/src/symbol/worker.o $(BUILD_DIR)/src/symbol/process.o $(BUILD_DIR)/src/symbol/schedule.o $(BUILD_DIR)/src/symbol/wire.o $(BUILD_DIR)/src/symbol/budget.o $(BUILD_DIR)/src/symbol/operation.o $(BUILD_DIR)/src/symbol/native_image.o $(BUILD_DIR)/src/symbol/native_process.o $(BUILD_DIR)/src/symbol/native_maps.o $(BUILD_DIR)/src/symbol/catalog_plan.o $(BUILD_DIR)/src/symbol/acquire.o $(BUILD_DIR)/src/symbol/storage.o $(BUILD_DIR)/src/symbol/equal.o $(BUILD_DIR)/src/symbol/sha256.o $(BUILD_DIR)/src/symbol/admission.o $(BUILD_DIR)/src/symbol/artifact.o $(BUILD_DIR)/src/symbol/symbols.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/companion_scan.o $(BUILD_DIR)/src/symbol/companion_receipt.o $(BUILD_DIR)/src/symbol/companion_metadata.o $(BUILD_DIR)/src/symbol/crc32.o
	$(CC) $(LDFLAGS) -o $@ $^ -Wl,--wrap=malloc $(LDLIBS)

.PHONY: test-symbol-resource
test-symbol-resource: all $(BUILD_DIR)/test-symbol-resource
	$(BUILD_DIR)/test-symbol-resource $(abspath $(BINARY))

test: test-symbol-resource

-include $(BUILD_DIR)/tests/unit/test_symbol_resource.d


$(BUILD_DIR)/test-symbol-artifact: $(BUILD_DIR)/tests/unit/test_symbol_artifact.o $(BUILD_DIR)/src/symbol/artifact.o $(BUILD_DIR)/src/symbol/acquire.o $(BUILD_DIR)/src/symbol/storage.o $(BUILD_DIR)/src/symbol/admission.o $(BUILD_DIR)/src/symbol/sha256.o $(BUILD_DIR)/src/symbol/budget.o $(BUILD_DIR)/src/symbol/equal.o
	$(CC) $(LDFLAGS) -o $@ $^ -Wl,--wrap=malloc,--wrap=calloc,--wrap=fstat $(LDLIBS)

.PHONY: test-symbol-artifact
test-symbol-artifact: $(BUILD_DIR)/test-symbol-artifact
	$(BUILD_DIR)/test-symbol-artifact

test: test-symbol-artifact

-include $(BUILD_DIR)/tests/unit/test_symbol_artifact.d


$(BUILD_DIR)/test-symbol-elf: $(BUILD_DIR)/tests/unit/test_symbol_elf.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-elf
test-symbol-elf: $(BUILD_DIR)/test-symbol-elf
	$(BUILD_DIR)/test-symbol-elf

test: test-symbol-elf

-include $(BUILD_DIR)/tests/unit/test_symbol_elf.d


$(BUILD_DIR)/test-symbol-elf-native: $(BUILD_DIR)/src/symbol/symbols.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/tests/integration/test_symbol_elf_native.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/acquire.o $(BUILD_DIR)/src/symbol/storage.o $(BUILD_DIR)/src/symbol/sha256.o $(BUILD_DIR)/src/symbol/admission.o $(BUILD_DIR)/src/symbol/budget.o $(BUILD_DIR)/src/symbol/units.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/abbrev.o $(BUILD_DIR)/src/symbol/leb.o $(BUILD_DIR)/src/symbol/dies.o $(BUILD_DIR)/src/symbol/form.o $(BUILD_DIR)/src/symbol/references.o $(BUILD_DIR)/src/symbol/strings.o $(BUILD_DIR)/src/symbol/string_offsets.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/text.o $(BUILD_DIR)/src/symbol/entities.o $(BUILD_DIR)/src/symbol/relations.o $(BUILD_DIR)/src/symbol/graph.o $(BUILD_DIR)/src/symbol/inherit.o $(BUILD_DIR)/src/symbol/string_order.o $(BUILD_DIR)/src/symbol/inherited_text.o $(BUILD_DIR)/src/symbol/context.o $(BUILD_DIR)/src/symbol/scope_graph.o $(BUILD_DIR)/src/symbol/constants.o $(BUILD_DIR)/src/symbol/name_order.o $(BUILD_DIR)/src/symbol/qualified.o $(BUILD_DIR)/src/symbol/inline_scope.o $(BUILD_DIR)/src/symbol/locality.o $(BUILD_DIR)/src/symbol/parameters.o $(BUILD_DIR)/src/symbol/inherited_flag.o $(BUILD_DIR)/src/symbol/inherited_reference.o $(BUILD_DIR)/src/symbol/type_recipe.o $(BUILD_DIR)/src/symbol/parameter_links.o $(BUILD_DIR)/src/symbol/parameter_source.o $(BUILD_DIR)/src/symbol/callable.o $(BUILD_DIR)/tests/support/symbol_callable.o $(BUILD_DIR)/tests/support/symbol_inline_details.o $(BUILD_DIR)/src/symbol/inline_details.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-elf-native
test-symbol-elf-native: $(BUILD_DIR)/test-symbol-elf-native $(BUILD_DIR)/debug-fixture $(BUILD_DIR)/break-fixture-library.so $(BUILD_DIR)/code-fixture-cpp $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units
	$(BUILD_DIR)/symbol-fixture-dwarf4
	$(BUILD_DIR)/symbol-fixture-dwarf5
	$(BUILD_DIR)/symbol-fixture-type-units
	$(BUILD_DIR)/test-symbol-elf-native $(abspath $(BUILD_DIR)/test-symbol-elf-native) $(abspath $(BUILD_DIR)/debug-fixture) $(abspath $(BUILD_DIR)/break-fixture-library.so) $(abspath $(BUILD_DIR)/code-fixture-cpp) --relations-dwarf4 $(abspath $(BUILD_DIR)/symbol-fixture-dwarf4) --relations-dwarf5 $(abspath $(BUILD_DIR)/symbol-fixture-dwarf5) --type-units-dwarf4 $(abspath $(BUILD_DIR)/symbol-fixture-type-units)

test: test-symbol-elf-native

-include $(BUILD_DIR)/tests/integration/test_symbol_elf_native.d


$(BUILD_DIR)/test-symbol-file: $(BUILD_DIR)/tests/unit/test_symbol_file.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-file
test-symbol-file: $(BUILD_DIR)/test-symbol-file
	$(BUILD_DIR)/test-symbol-file

test: test-symbol-file

-include $(BUILD_DIR)/tests/unit/test_symbol_file.d


$(BUILD_DIR)/test-symbol-sections: $(BUILD_DIR)/tests/unit/test_symbol_sections.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc,--wrap=malloc,--wrap=pread,--wrap=memchr -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-sections
test-symbol-sections: $(BUILD_DIR)/test-symbol-sections
	$(BUILD_DIR)/test-symbol-sections

test: test-symbol-sections

-include $(BUILD_DIR)/tests/unit/test_symbol_sections.d


$(BUILD_DIR)/test-symbol-symbols: $(BUILD_DIR)/tests/unit/test_symbol_symbols.o $(BUILD_DIR)/src/symbol/symbols.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc,--wrap=malloc,--wrap=pread,--wrap=memchr -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-symbols
test-symbol-symbols: $(BUILD_DIR)/test-symbol-symbols
	$(BUILD_DIR)/test-symbol-symbols

test: test-symbol-symbols

-include $(BUILD_DIR)/tests/unit/test_symbol_symbols.d


$(BUILD_DIR)/test-symbol-inspect: $(BUILD_DIR)/tests/unit/test_symbol_inspect.o $(BUILD_DIR)/src/symbol/helper.o $(BUILD_DIR)/src/symbol/worker.o $(BUILD_DIR)/src/symbol/process.o $(BUILD_DIR)/src/symbol/schedule.o $(BUILD_DIR)/src/symbol/wire.o $(BUILD_DIR)/src/symbol/budget.o $(BUILD_DIR)/src/symbol/operation.o $(BUILD_DIR)/src/symbol/native_image.o $(BUILD_DIR)/src/symbol/native_process.o $(BUILD_DIR)/src/symbol/native_maps.o $(BUILD_DIR)/src/symbol/catalog_plan.o $(BUILD_DIR)/src/symbol/acquire.o $(BUILD_DIR)/src/symbol/storage.o $(BUILD_DIR)/src/symbol/equal.o $(BUILD_DIR)/src/symbol/sha256.o $(BUILD_DIR)/src/symbol/admission.o $(BUILD_DIR)/src/symbol/artifact.o $(BUILD_DIR)/src/symbol/symbols.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/companion_scan.o $(BUILD_DIR)/src/symbol/companion_receipt.o $(BUILD_DIR)/src/symbol/companion_metadata.o $(BUILD_DIR)/src/symbol/crc32.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-inspect
test-symbol-inspect: all $(BUILD_DIR)/test-symbol-inspect
	$(BUILD_DIR)/test-symbol-inspect $(abspath $(BINARY))

test: test-symbol-inspect

-include $(BUILD_DIR)/tests/unit/test_symbol_inspect.d


$(BUILD_DIR)/test-symbol-dwarf: $(BUILD_DIR)/tests/unit/test_symbol_dwarf.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-dwarf
test-symbol-dwarf: $(BUILD_DIR)/test-symbol-dwarf
	$(BUILD_DIR)/test-symbol-dwarf

test: test-symbol-dwarf

-include $(BUILD_DIR)/tests/unit/test_symbol_dwarf.d


$(BUILD_DIR)/test-symbol-units: $(BUILD_DIR)/tests/unit/test_symbol_units.o $(BUILD_DIR)/src/symbol/units.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc,--wrap=malloc,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-units
test-symbol-units: $(BUILD_DIR)/test-symbol-units
	$(BUILD_DIR)/test-symbol-units

test: test-symbol-units

-include $(BUILD_DIR)/tests/unit/test_symbol_units.d


$(BUILD_DIR)/test-symbol-leb: $(BUILD_DIR)/tests/unit/test_symbol_leb.o $(BUILD_DIR)/src/symbol/leb.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-leb
test-symbol-leb: $(BUILD_DIR)/test-symbol-leb
	$(BUILD_DIR)/test-symbol-leb

test: test-symbol-leb

-include $(BUILD_DIR)/tests/unit/test_symbol_leb.d


$(BUILD_DIR)/test-symbol-abbrev: $(BUILD_DIR)/tests/unit/test_symbol_abbrev.o $(BUILD_DIR)/src/symbol/abbrev.o $(BUILD_DIR)/src/symbol/leb.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc,--wrap=malloc,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-abbrev
test-symbol-abbrev: $(BUILD_DIR)/test-symbol-abbrev
	$(BUILD_DIR)/test-symbol-abbrev

test: test-symbol-abbrev

-include $(BUILD_DIR)/tests/unit/test_symbol_abbrev.d

$(BUILD_DIR)/test-symbol-form: $(BUILD_DIR)/tests/unit/test_symbol_form.o $(BUILD_DIR)/src/symbol/form.o $(BUILD_DIR)/src/symbol/leb.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-form
test-symbol-form: $(BUILD_DIR)/test-symbol-form
	$(BUILD_DIR)/test-symbol-form

test: test-symbol-form

-include $(BUILD_DIR)/tests/unit/test_symbol_form.d

$(BUILD_DIR)/test-symbol-dies: $(BUILD_DIR)/tests/unit/test_symbol_dies.o $(BUILD_DIR)/src/symbol/dies.o $(BUILD_DIR)/src/symbol/form.o $(BUILD_DIR)/src/symbol/abbrev.o $(BUILD_DIR)/src/symbol/leb.o $(BUILD_DIR)/src/symbol/units.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc,--wrap=malloc,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-dies
test-symbol-dies: $(BUILD_DIR)/test-symbol-dies
	$(BUILD_DIR)/test-symbol-dies

test: test-symbol-dies

-include $(BUILD_DIR)/tests/unit/test_symbol_dies.d

$(BUILD_DIR)/test-symbol-references: $(BUILD_DIR)/tests/unit/test_symbol_references.o $(BUILD_DIR)/src/symbol/references.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-references
test-symbol-references: $(BUILD_DIR)/test-symbol-references
	$(BUILD_DIR)/test-symbol-references

test: test-symbol-references

-include $(BUILD_DIR)/tests/unit/test_symbol_references.d

$(BUILD_DIR)/test-symbol-strings: $(BUILD_DIR)/tests/unit/test_symbol_strings.o $(BUILD_DIR)/src/symbol/strings.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-strings
test-symbol-strings: $(BUILD_DIR)/test-symbol-strings
	$(BUILD_DIR)/test-symbol-strings

test: test-symbol-strings

-include $(BUILD_DIR)/tests/unit/test_symbol_strings.d

$(BUILD_DIR)/test-symbol-string-offsets: $(BUILD_DIR)/tests/unit/test_symbol_string_offsets.o $(BUILD_DIR)/src/symbol/string_offsets.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-string-offsets
test-symbol-string-offsets: $(BUILD_DIR)/test-symbol-string-offsets
	$(BUILD_DIR)/test-symbol-string-offsets

test: test-symbol-string-offsets

-include $(BUILD_DIR)/tests/unit/test_symbol_string_offsets.d


$(BUILD_DIR)/test-symbol-attributes: $(BUILD_DIR)/tests/unit/test_symbol_attributes.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-attributes
test-symbol-attributes: $(BUILD_DIR)/test-symbol-attributes
	$(BUILD_DIR)/test-symbol-attributes

test: test-symbol-attributes

-include $(BUILD_DIR)/tests/unit/test_symbol_attributes.d


$(BUILD_DIR)/test-symbol-text: $(BUILD_DIR)/tests/unit/test_symbol_text.o $(BUILD_DIR)/src/symbol/text.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/strings.o $(BUILD_DIR)/src/symbol/string_offsets.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-text
test-symbol-text: $(BUILD_DIR)/test-symbol-text
	$(BUILD_DIR)/test-symbol-text

test: test-symbol-text

-include $(BUILD_DIR)/tests/unit/test_symbol_text.d


$(BUILD_DIR)/test-symbol-entities: $(BUILD_DIR)/tests/unit/test_symbol_entities.o $(BUILD_DIR)/src/symbol/entities.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-entities
test-symbol-entities: $(BUILD_DIR)/test-symbol-entities
	$(BUILD_DIR)/test-symbol-entities

test: test-symbol-entities

-include $(BUILD_DIR)/tests/unit/test_symbol_entities.d


SYMBOL_FIXTURE_SOURCES := tests/fixtures/native/symbols/main.cpp tests/fixtures/native/symbols/left/definition.cpp tests/fixtures/native/symbols/right/definition.cpp

$(BUILD_DIR)/symbol-fixture-dwarf4: $(SYMBOL_FIXTURE_SOURCES) tests/fixtures/native/symbols/shared.h
	mkdir -p $(dir $@)
	$(CXX) -std=c++17 -Wall -Wextra -Wpedantic -Werror -g -gdwarf-4 -O2 -fno-omit-frame-pointer $(SYMBOL_FIXTURE_SOURCES) -o $@

$(BUILD_DIR)/symbol-fixture-type-units: tests/fixtures/native/symbols/type_units.cpp
	mkdir -p $(dir $@)
	$(CXX) -std=c++17 -Wall -Wextra -Wpedantic -Werror -g -gdwarf-4 -O2 -fno-inline -fdebug-types-section $< -o $@

$(BUILD_DIR)/symbol-fixture-dwarf5: $(SYMBOL_FIXTURE_SOURCES) tests/fixtures/native/symbols/shared.h
	mkdir -p $(dir $@)
	$(CXX) -std=c++17 -Wall -Wextra -Wpedantic -Werror -g -gdwarf-5 -O2 -fno-omit-frame-pointer $(SYMBOL_FIXTURE_SOURCES) -o $@

$(BUILD_DIR)/test-symbol-relations: $(BUILD_DIR)/tests/unit/test_symbol_relations.o $(BUILD_DIR)/src/symbol/relations.o $(BUILD_DIR)/src/symbol/references.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-relations
test-symbol-relations: $(BUILD_DIR)/test-symbol-relations
	$(BUILD_DIR)/test-symbol-relations

test: test-symbol-relations

-include $(BUILD_DIR)/tests/unit/test_symbol_relations.d


$(BUILD_DIR)/test-symbol-graph: $(BUILD_DIR)/tests/unit/test_symbol_graph.o $(BUILD_DIR)/src/symbol/graph.o $(BUILD_DIR)/src/symbol/relations.o $(BUILD_DIR)/src/symbol/references.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-graph
test-symbol-graph: $(BUILD_DIR)/test-symbol-graph
	$(BUILD_DIR)/test-symbol-graph

test: test-symbol-graph

-include $(BUILD_DIR)/tests/unit/test_symbol_graph.d


$(BUILD_DIR)/test-symbol-inherit: $(BUILD_DIR)/tests/unit/test_symbol_inherit.o $(BUILD_DIR)/src/symbol/inherit.o $(BUILD_DIR)/src/symbol/graph.o $(BUILD_DIR)/src/symbol/relations.o $(BUILD_DIR)/src/symbol/references.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-inherit
test-symbol-inherit: $(BUILD_DIR)/test-symbol-inherit
	$(BUILD_DIR)/test-symbol-inherit

test: test-symbol-inherit

-include $(BUILD_DIR)/tests/unit/test_symbol_inherit.d


$(BUILD_DIR)/test-symbol-string-order: $(BUILD_DIR)/tests/unit/test_symbol_string_order.o $(BUILD_DIR)/src/symbol/string_order.o $(BUILD_DIR)/src/symbol/strings.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc -Wl,--wrap=memcmp -Wl,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-string-order
test-symbol-string-order: $(BUILD_DIR)/test-symbol-string-order
	$(BUILD_DIR)/test-symbol-string-order

test: test-symbol-string-order

-include $(BUILD_DIR)/tests/unit/test_symbol_string_order.d


$(BUILD_DIR)/test-symbol-inherited-text: $(BUILD_DIR)/tests/unit/test_symbol_inherited_text.o $(BUILD_DIR)/src/symbol/inherited_text.o $(BUILD_DIR)/src/symbol/string_order.o $(BUILD_DIR)/src/symbol/inherit.o $(BUILD_DIR)/src/symbol/graph.o $(BUILD_DIR)/src/symbol/text.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/string_offsets.o $(BUILD_DIR)/src/symbol/strings.o $(BUILD_DIR)/src/symbol/references.o $(BUILD_DIR)/src/symbol/relations.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc -Wl,--wrap=malloc -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-inherited-text
test-symbol-inherited-text: $(BUILD_DIR)/test-symbol-inherited-text
	$(BUILD_DIR)/test-symbol-inherited-text

test: test-symbol-inherited-text

-include $(BUILD_DIR)/tests/unit/test_symbol_inherited_text.d


$(BUILD_DIR)/test-symbol-context: $(BUILD_DIR)/tests/unit/test_symbol_context.o $(BUILD_DIR)/src/symbol/context.o $(BUILD_DIR)/src/symbol/graph.o $(BUILD_DIR)/src/symbol/inherit.o $(BUILD_DIR)/src/symbol/relations.o $(BUILD_DIR)/src/symbol/references.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-context
test-symbol-context: $(BUILD_DIR)/test-symbol-context
	$(BUILD_DIR)/test-symbol-context

test: test-symbol-context

-include $(BUILD_DIR)/tests/unit/test_symbol_context.d


$(BUILD_DIR)/test-symbol-scope-graph: $(BUILD_DIR)/tests/unit/test_symbol_scope_graph.o $(BUILD_DIR)/src/symbol/scope_graph.o $(BUILD_DIR)/src/symbol/context.o $(BUILD_DIR)/src/symbol/graph.o $(BUILD_DIR)/src/symbol/relations.o $(BUILD_DIR)/src/symbol/references.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-scope-graph
test-symbol-scope-graph: $(BUILD_DIR)/test-symbol-scope-graph
	$(BUILD_DIR)/test-symbol-scope-graph

test: test-symbol-scope-graph

-include $(BUILD_DIR)/tests/unit/test_symbol_scope_graph.d


$(BUILD_DIR)/test-symbol-constants: $(BUILD_DIR)/tests/unit/test_symbol_constants.o $(BUILD_DIR)/src/symbol/constants.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/form.o $(BUILD_DIR)/src/symbol/leb.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-constants
test-symbol-constants: $(BUILD_DIR)/test-symbol-constants
	$(BUILD_DIR)/test-symbol-constants

test: test-symbol-constants

-include $(BUILD_DIR)/tests/unit/test_symbol_constants.d


$(BUILD_DIR)/test-symbol-name-order: $(BUILD_DIR)/tests/unit/test_symbol_name_order.o $(BUILD_DIR)/src/symbol/name_order.o $(BUILD_DIR)/src/symbol/strings.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/budget.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc,--wrap=memcmp,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-name-order
test-symbol-name-order: $(BUILD_DIR)/test-symbol-name-order
	$(BUILD_DIR)/test-symbol-name-order

test: test-symbol-name-order

-include $(BUILD_DIR)/tests/unit/test_symbol_name_order.d


$(BUILD_DIR)/test-symbol-qualified: $(BUILD_DIR)/tests/unit/test_symbol_qualified.o $(BUILD_DIR)/src/symbol/qualified.o $(BUILD_DIR)/src/symbol/name_order.o $(BUILD_DIR)/src/symbol/constants.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/strings.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/budget.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc,--wrap=malloc,--wrap=memcmp,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-qualified
test-symbol-qualified: $(BUILD_DIR)/test-symbol-qualified
	$(BUILD_DIR)/test-symbol-qualified

test: test-symbol-qualified

-include $(BUILD_DIR)/tests/unit/test_symbol_qualified.d


$(BUILD_DIR)/test-symbol-inline-scope: $(BUILD_DIR)/tests/unit/test_symbol_inline_scope.o $(BUILD_DIR)/src/symbol/inline_scope.o $(BUILD_DIR)/src/symbol/constants.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-inline-scope
test-symbol-inline-scope: $(BUILD_DIR)/test-symbol-inline-scope
	$(BUILD_DIR)/test-symbol-inline-scope

test: test-symbol-inline-scope

-include $(BUILD_DIR)/tests/unit/test_symbol_inline_scope.d


$(BUILD_DIR)/test-symbol-locality: $(BUILD_DIR)/tests/unit/test_symbol_locality.o $(BUILD_DIR)/src/symbol/locality.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-locality
test-symbol-locality: $(BUILD_DIR)/test-symbol-locality
	$(BUILD_DIR)/test-symbol-locality

$(BUILD_DIR)/test-symbol-roles: $(BUILD_DIR)/tests/unit/test_symbol_roles.o $(BUILD_DIR)/src/symbol/entities.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-roles
test-symbol-roles: $(BUILD_DIR)/test-symbol-roles
	$(BUILD_DIR)/test-symbol-roles

test: test-symbol-locality test-symbol-roles

-include $(BUILD_DIR)/tests/unit/test_symbol_locality.d $(BUILD_DIR)/tests/unit/test_symbol_roles.d


$(BUILD_DIR)/test-symbol-parameters: $(BUILD_DIR)/tests/unit/test_symbol_parameters.o $(BUILD_DIR)/src/symbol/parameters.o $(BUILD_DIR)/src/symbol/entities.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-parameters
test-symbol-parameters: $(BUILD_DIR)/test-symbol-parameters
	$(BUILD_DIR)/test-symbol-parameters

test: test-symbol-parameters

-include $(BUILD_DIR)/tests/unit/test_symbol_parameters.d


$(BUILD_DIR)/test-symbol-inherited-flag: $(BUILD_DIR)/tests/unit/test_symbol_inherited_flag.o $(BUILD_DIR)/src/symbol/inherited_flag.o $(BUILD_DIR)/src/symbol/graph.o $(BUILD_DIR)/src/symbol/relations.o $(BUILD_DIR)/src/symbol/references.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-inherited-flag
test-symbol-inherited-flag: $(BUILD_DIR)/test-symbol-inherited-flag
	$(BUILD_DIR)/test-symbol-inherited-flag

test: test-symbol-inherited-flag

-include $(BUILD_DIR)/tests/unit/test_symbol_inherited_flag.d

$(BUILD_DIR)/test-symbol-inherited-reference: $(BUILD_DIR)/tests/unit/test_symbol_inherited_reference.o $(BUILD_DIR)/src/symbol/inherited_reference.o $(BUILD_DIR)/src/symbol/inherit.o $(BUILD_DIR)/src/symbol/graph.o $(BUILD_DIR)/src/symbol/relations.o $(BUILD_DIR)/src/symbol/references.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-inherited-reference
test-symbol-inherited-reference: $(BUILD_DIR)/test-symbol-inherited-reference
	$(BUILD_DIR)/test-symbol-inherited-reference

test: test-symbol-inherited-reference
-include $(BUILD_DIR)/tests/unit/test_symbol_inherited_reference.d

$(BUILD_DIR)/test-symbol-type-recipe: $(BUILD_DIR)/tests/unit/test_symbol_type_recipe.o $(BUILD_DIR)/src/symbol/type_recipe.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-type-recipe
test-symbol-type-recipe: $(BUILD_DIR)/test-symbol-type-recipe
	$(BUILD_DIR)/test-symbol-type-recipe

test: test-symbol-type-recipe
-include $(BUILD_DIR)/tests/unit/test_symbol_type_recipe.d

$(BUILD_DIR)/test-symbol-parameter-links: $(BUILD_DIR)/tests/unit/test_symbol_parameter_links.o $(BUILD_DIR)/src/symbol/parameter_links.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-parameter-links
test-symbol-parameter-links: $(BUILD_DIR)/test-symbol-parameter-links
	$(BUILD_DIR)/test-symbol-parameter-links

test: test-symbol-parameter-links

-include $(BUILD_DIR)/tests/unit/test_symbol_parameter_links.d


$(BUILD_DIR)/test-symbol-parameter-source: $(BUILD_DIR)/tests/unit/test_symbol_parameter_source.o $(BUILD_DIR)/src/symbol/parameter_source.o $(BUILD_DIR)/src/symbol/parameters.o $(BUILD_DIR)/src/symbol/entities.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/graph.o $(BUILD_DIR)/src/symbol/relations.o $(BUILD_DIR)/src/symbol/references.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-parameter-source
test-symbol-parameter-source: $(BUILD_DIR)/test-symbol-parameter-source
	$(BUILD_DIR)/test-symbol-parameter-source

test: test-symbol-parameter-source

-include $(BUILD_DIR)/tests/unit/test_symbol_parameter_source.d


$(BUILD_DIR)/test-symbol-callable: $(BUILD_DIR)/tests/unit/test_symbol_callable.o $(BUILD_DIR)/src/symbol/callable.o $(BUILD_DIR)/src/symbol/constants.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-callable
test-symbol-callable: $(BUILD_DIR)/test-symbol-callable
	$(BUILD_DIR)/test-symbol-callable

test: test-symbol-callable

-include $(BUILD_DIR)/tests/unit/test_symbol_callable.d

$(BUILD_DIR)/test-symbol-inline-details: $(BUILD_DIR)/tests/unit/test_symbol_inline_details.o $(BUILD_DIR)/src/symbol/inline_details.o $(BUILD_DIR)/src/symbol/graph.o $(BUILD_DIR)/src/symbol/relations.o $(BUILD_DIR)/src/symbol/references.o $(BUILD_DIR)/src/symbol/constants.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-inline-details
test-symbol-inline-details: $(BUILD_DIR)/test-symbol-inline-details
	$(BUILD_DIR)/test-symbol-inline-details

test: test-symbol-inline-details

-include $(BUILD_DIR)/tests/unit/test_symbol_inline_details.d

$(BUILD_DIR)/test-symbol-line: $(BUILD_DIR)/tests/unit/test_symbol_line.o $(BUILD_DIR)/src/symbol/line.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/leb.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-line
test-symbol-line: $(BUILD_DIR)/test-symbol-line
	$(BUILD_DIR)/test-symbol-line

test: test-symbol-line

-include $(BUILD_DIR)/tests/unit/test_symbol_line.d

$(BUILD_DIR)/test-symbol-line-native: $(BUILD_DIR)/tests/integration/test_symbol_line_native.o $(BUILD_DIR)/src/symbol/line.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/leb.o $(BUILD_DIR)/src/symbol/line_files.o $(BUILD_DIR)/src/symbol/line_reference.o $(BUILD_DIR)/src/symbol/form.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/strings.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/units.o $(BUILD_DIR)/src/symbol/abbrev.o $(BUILD_DIR)/src/symbol/dies.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/budget.o $(BUILD_DIR)/src/symbol/ranges.o $(BUILD_DIR)/src/symbol/indexed_tables.o $(BUILD_DIR)/src/symbol/code_attributes.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-line-native
test-symbol-line-native: $(BUILD_DIR)/test-symbol-line-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5
	$(BUILD_DIR)/test-symbol-line-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5

test: test-symbol-line-native

-include $(BUILD_DIR)/tests/integration/test_symbol_line_native.d

$(BUILD_DIR)/test-symbol-line-files: $(BUILD_DIR)/tests/unit/test_symbol_line_files.o $(BUILD_DIR)/src/symbol/line_files.o $(BUILD_DIR)/src/symbol/line.o $(BUILD_DIR)/src/symbol/form.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/leb.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-line-files
test-symbol-line-files: $(BUILD_DIR)/test-symbol-line-files
	$(BUILD_DIR)/test-symbol-line-files

test: test-symbol-line-files

-include $(BUILD_DIR)/tests/unit/test_symbol_line_files.d

$(BUILD_DIR)/test-symbol-line-reference: $(BUILD_DIR)/tests/unit/test_symbol_line_reference.o $(BUILD_DIR)/src/symbol/line_reference.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-line-reference
test-symbol-line-reference: $(BUILD_DIR)/test-symbol-line-reference
	$(BUILD_DIR)/test-symbol-line-reference

test: test-symbol-line-reference

-include $(BUILD_DIR)/tests/unit/test_symbol_line_reference.d

$(BUILD_DIR)/test-symbol-indexed-tables: $(BUILD_DIR)/tests/unit/test_symbol_indexed_tables.o $(BUILD_DIR)/src/symbol/indexed_tables.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-indexed-tables
test-symbol-indexed-tables: $(BUILD_DIR)/test-symbol-indexed-tables
	$(BUILD_DIR)/test-symbol-indexed-tables

test: test-symbol-indexed-tables

-include $(BUILD_DIR)/tests/unit/test_symbol_indexed_tables.d

$(BUILD_DIR)/test-symbol-ranges: $(BUILD_DIR)/tests/unit/test_symbol_ranges.o $(BUILD_DIR)/src/symbol/ranges.o $(BUILD_DIR)/src/symbol/indexed_tables.o $(BUILD_DIR)/src/symbol/leb.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-ranges
test-symbol-ranges: $(BUILD_DIR)/test-symbol-ranges
	$(BUILD_DIR)/test-symbol-ranges

test: test-symbol-ranges

-include $(BUILD_DIR)/tests/unit/test_symbol_ranges.d

$(BUILD_DIR)/symbol-fixture-ranges-dwarf4: tests/fixtures/native/symbols/main.cpp tests/fixtures/native/symbols/left/definition.cpp tests/fixtures/native/symbols/right/definition.cpp
	mkdir -p $(dir $@)
	$(CXX) -std=c++17 -Wall -Wextra -Wpedantic -Werror -g -gdwarf-4 -O2 -fno-omit-frame-pointer -ffunction-sections -Wl,--sort-section=name $^ -o $@

$(BUILD_DIR)/symbol-fixture-ranges-dwarf5: tests/fixtures/native/symbols/main.cpp tests/fixtures/native/symbols/left/definition.cpp tests/fixtures/native/symbols/right/definition.cpp
	mkdir -p $(dir $@)
	$(CXX) -std=c++17 -Wall -Wextra -Wpedantic -Werror -g -gdwarf-5 -O2 -fno-omit-frame-pointer -ffunction-sections -Wl,--sort-section=name $^ -o $@

.PHONY: test-symbol-ranges-native
test-symbol-ranges-native: $(BUILD_DIR)/test-symbol-line-native $(BUILD_DIR)/symbol-fixture-ranges-dwarf4 $(BUILD_DIR)/symbol-fixture-ranges-dwarf5
	$(BUILD_DIR)/test-symbol-line-native $(BUILD_DIR)/symbol-fixture-ranges-dwarf4 $(BUILD_DIR)/symbol-fixture-ranges-dwarf5 --disjoint

test: test-symbol-ranges-native

$(BUILD_DIR)/test-symbol-code-attributes: $(BUILD_DIR)/tests/unit/test_symbol_code_attributes.o $(BUILD_DIR)/src/symbol/code_attributes.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-code-attributes
test-symbol-code-attributes: $(BUILD_DIR)/test-symbol-code-attributes
	$(BUILD_DIR)/test-symbol-code-attributes

test: test-symbol-code-attributes
-include $(BUILD_DIR)/tests/unit/test_symbol_code_attributes.d

$(BUILD_DIR)/test-symbol-tables: $(BUILD_DIR)/tests/unit/test_symbol_tables.o $(BUILD_DIR)/src/symbol/tables.o $(BUILD_DIR)/src/symbol/indexed_tables.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS) -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=pread

.PHONY: test-symbol-tables
test-symbol-tables: $(BUILD_DIR)/test-symbol-tables
	$(BUILD_DIR)/test-symbol-tables

test: test-symbol-tables
-include $(BUILD_DIR)/tests/unit/test_symbol_tables.d

$(BUILD_DIR)/test-symbol-tables-native: $(BUILD_DIR)/src/symbol/code_locations.o $(BUILD_DIR)/src/symbol/range_index.o $(BUILD_DIR)/src/symbol/ranges.o $(BUILD_DIR)/tests/integration/test_symbol_tables_native.o $(BUILD_DIR)/src/symbol/tables.o $(BUILD_DIR)/src/symbol/indexed_tables.o $(BUILD_DIR)/src/symbol/code_attributes.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/budget.o $(BUILD_DIR)/src/symbol/units.o $(BUILD_DIR)/src/symbol/abbrev.o $(BUILD_DIR)/src/symbol/dies.o $(BUILD_DIR)/src/symbol/form.o $(BUILD_DIR)/src/symbol/leb.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-tables-native
test-symbol-tables-native: $(BUILD_DIR)/test-symbol-tables-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-ranges-dwarf4 $(BUILD_DIR)/symbol-fixture-ranges-dwarf5
	$(BUILD_DIR)/test-symbol-tables-native $(BUILD_DIR)/symbol-fixture-dwarf4
	$(BUILD_DIR)/test-symbol-tables-native $(BUILD_DIR)/symbol-fixture-dwarf5
	$(BUILD_DIR)/test-symbol-tables-native $(BUILD_DIR)/symbol-fixture-ranges-dwarf4
	$(BUILD_DIR)/test-symbol-tables-native $(BUILD_DIR)/symbol-fixture-ranges-dwarf5

test: test-symbol-tables-native
-include $(BUILD_DIR)/tests/integration/test_symbol_tables_native.d

$(BUILD_DIR)/test-symbol-range-index: $(BUILD_DIR)/tests/unit/test_symbol_range_index.o $(BUILD_DIR)/src/symbol/range_index.o $(BUILD_DIR)/src/symbol/leb.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-range-index
test-symbol-range-index: $(BUILD_DIR)/test-symbol-range-index
	$(BUILD_DIR)/test-symbol-range-index

test: test-symbol-range-index
-include $(BUILD_DIR)/tests/unit/test_symbol_range_index.d

$(BUILD_DIR)/test-symbol-code-locations: $(BUILD_DIR)/tests/unit/test_symbol_code_locations.o $(BUILD_DIR)/src/symbol/code_locations.o $(BUILD_DIR)/src/symbol/range_index.o $(BUILD_DIR)/src/symbol/ranges.o $(BUILD_DIR)/src/symbol/indexed_tables.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/leb.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-code-locations
test-symbol-code-locations: $(BUILD_DIR)/test-symbol-code-locations
	$(BUILD_DIR)/test-symbol-code-locations

test: test-symbol-code-locations
-include $(BUILD_DIR)/tests/unit/test_symbol_code_locations.d

$(BUILD_DIR)/test-symbol-source-path: $(BUILD_DIR)/tests/unit/test_symbol_source_path.o $(BUILD_DIR)/src/symbol/source_path.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-source-path
test-symbol-source-path: $(BUILD_DIR)/test-symbol-source-path
	$(BUILD_DIR)/test-symbol-source-path

test: test-symbol-source-path
-include $(BUILD_DIR)/tests/unit/test_symbol_source_path.d

$(BUILD_DIR)/test-symbol-md5: $(BUILD_DIR)/tests/unit/test_symbol_md5.o $(BUILD_DIR)/src/symbol/md5.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-md5
test-symbol-md5: $(BUILD_DIR)/test-symbol-md5
	$(BUILD_DIR)/test-symbol-md5

test: test-symbol-md5
-include $(BUILD_DIR)/tests/unit/test_symbol_md5.d

$(BUILD_DIR)/test-symbol-source-file: $(BUILD_DIR)/tests/unit/test_symbol_source_file.o $(BUILD_DIR)/src/symbol/source_file.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-source-file
test-symbol-source-file: $(BUILD_DIR)/test-symbol-source-file
	$(BUILD_DIR)/test-symbol-source-file

test: test-symbol-source-file
-include $(BUILD_DIR)/tests/unit/test_symbol_source_file.d

$(BUILD_DIR)/test-symbol-source-native: $(BUILD_DIR)/src/symbol/source_context.o $(BUILD_DIR)/src/symbol/source_prepare.o $(BUILD_DIR)/src/symbol/source_check.o $(BUILD_DIR)/src/symbol/constants.o $(BUILD_DIR)/src/symbol/code_attributes.o $(BUILD_DIR)/src/symbol/code_locations.o $(BUILD_DIR)/src/symbol/range_index.o $(BUILD_DIR)/src/symbol/ranges.o $(BUILD_DIR)/src/symbol/indexed_tables.o $(BUILD_DIR)/tests/integration/test_symbol_source_native.o $(BUILD_DIR)/src/symbol/source_file.o $(BUILD_DIR)/src/symbol/source_path.o $(BUILD_DIR)/src/symbol/md5.o $(BUILD_DIR)/src/symbol/line.o $(BUILD_DIR)/src/symbol/line_files.o $(BUILD_DIR)/src/symbol/line_reference.o $(BUILD_DIR)/src/symbol/text.o $(BUILD_DIR)/src/symbol/strings.o $(BUILD_DIR)/src/symbol/string_offsets.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/budget.o $(BUILD_DIR)/src/symbol/units.o $(BUILD_DIR)/src/symbol/abbrev.o $(BUILD_DIR)/src/symbol/dies.o $(BUILD_DIR)/src/symbol/form.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/leb.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-source-native
test-symbol-source-native: $(BUILD_DIR)/test-symbol-source-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-ranges-dwarf4 $(BUILD_DIR)/symbol-fixture-ranges-dwarf5
	$(BUILD_DIR)/test-symbol-source-native $(BUILD_DIR)/symbol-fixture-dwarf4
	$(BUILD_DIR)/test-symbol-source-native $(BUILD_DIR)/symbol-fixture-dwarf5
	$(BUILD_DIR)/test-symbol-source-native $(BUILD_DIR)/symbol-fixture-ranges-dwarf4
	$(BUILD_DIR)/test-symbol-source-native $(BUILD_DIR)/symbol-fixture-ranges-dwarf5

test: test-symbol-source-native
-include $(BUILD_DIR)/tests/integration/test_symbol_source_native.d


$(BUILD_DIR)/test-symbol-source-context: $(BUILD_DIR)/tests/unit/test_symbol_source_context.o $(BUILD_DIR)/src/symbol/source_context.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-source-context
test-symbol-source-context: $(BUILD_DIR)/test-symbol-source-context
	$(BUILD_DIR)/test-symbol-source-context

test: test-symbol-source-context
-include $(BUILD_DIR)/tests/unit/test_symbol_source_context.d

$(BUILD_DIR)/test-symbol-source-check: $(BUILD_DIR)/tests/unit/test_symbol_source_check.o $(BUILD_DIR)/src/symbol/source_check.o $(BUILD_DIR)/src/symbol/md5.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-source-check
test-symbol-source-check: $(BUILD_DIR)/test-symbol-source-check
	$(BUILD_DIR)/test-symbol-source-check

test: test-symbol-source-check
-include $(BUILD_DIR)/tests/unit/test_symbol_source_check.d

$(BUILD_DIR)/test-symbol-source-prepare: $(BUILD_DIR)/tests/unit/test_symbol_source_prepare.o $(BUILD_DIR)/src/symbol/source_prepare.o $(BUILD_DIR)/src/symbol/constants.o $(BUILD_DIR)/src/symbol/attributes.o $(BUILD_DIR)/src/symbol/code_locations.o $(BUILD_DIR)/src/symbol/range_index.o $(BUILD_DIR)/src/symbol/ranges.o $(BUILD_DIR)/src/symbol/indexed_tables.o $(BUILD_DIR)/src/symbol/dwarf.o $(BUILD_DIR)/src/symbol/leb.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-source-prepare
test-symbol-source-prepare: $(BUILD_DIR)/test-symbol-source-prepare
	$(BUILD_DIR)/test-symbol-source-prepare

test: test-symbol-source-prepare
-include $(BUILD_DIR)/tests/unit/test_symbol_source_prepare.d


$(BUILD_DIR)/test-crc32: $(BUILD_DIR)/tests/unit/test_crc32.o $(BUILD_DIR)/src/symbol/crc32.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-crc32
test-crc32: $(BUILD_DIR)/test-crc32
	$(BUILD_DIR)/test-crc32

test: test-crc32
-include $(BUILD_DIR)/tests/unit/test_crc32.d

$(BUILD_DIR)/test-symbol-companion-metadata: $(BUILD_DIR)/tests/unit/test_symbol_companion_metadata.o $(BUILD_DIR)/src/symbol/companion_metadata.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-companion-metadata
test-symbol-companion-metadata: $(BUILD_DIR)/test-symbol-companion-metadata
	$(BUILD_DIR)/test-symbol-companion-metadata

test: test-symbol-companion-metadata
-include $(BUILD_DIR)/tests/unit/test_symbol_companion_metadata.d

$(BUILD_DIR)/companion-fixture: tests/fixtures/native/companion.c
	mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(PROJECT_CPPFLAGS) -O0 -g $(PROJECT_CFLAGS) -Wl,--build-id=sha1 -o $@ $<

$(BUILD_DIR)/companion-pair.stamp: $(BUILD_DIR)/companion-fixture
	mkdir -p "$(BUILD_DIR)/companion pair"
	objcopy --only-keep-debug $< "$(BUILD_DIR)/companion pair/fixture with spaces.debug"
	objcopy --strip-debug --add-gnu-debuglink="$(BUILD_DIR)/companion pair/fixture with spaces.debug" $< "$(BUILD_DIR)/companion pair/primary"
	touch $@

$(BUILD_DIR)/test-symbol-companion-native: $(BUILD_DIR)/tests/integration/test_symbol_companion_native.o $(BUILD_DIR)/src/symbol/companion_metadata.o $(BUILD_DIR)/src/symbol/crc32.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-companion-native
test-symbol-companion-native: $(BUILD_DIR)/test-symbol-companion-native $(BUILD_DIR)/companion-pair.stamp
	$(BUILD_DIR)/test-symbol-companion-native "$(BUILD_DIR)/companion pair/primary" "$(BUILD_DIR)/companion pair/fixture with spaces.debug"

test: test-symbol-companion-native
-include $(BUILD_DIR)/tests/integration/test_symbol_companion_native.d

$(BUILD_DIR)/test-symbol-companion-paths: $(BUILD_DIR)/tests/unit/test_symbol_companion_paths.o $(BUILD_DIR)/src/symbol/companion_paths.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-companion-paths
test-symbol-companion-paths: $(BUILD_DIR)/test-symbol-companion-paths
	$(BUILD_DIR)/test-symbol-companion-paths

test: test-symbol-companion-paths
-include $(BUILD_DIR)/tests/unit/test_symbol_companion_paths.d

$(BUILD_DIR)/test-symbol-companion-scan: $(BUILD_DIR)/tests/unit/test_symbol_companion_scan.o $(BUILD_DIR)/src/symbol/companion_scan.o $(BUILD_DIR)/src/symbol/companion_receipt.o $(BUILD_DIR)/src/symbol/companion_metadata.o $(BUILD_DIR)/src/symbol/crc32.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc,--wrap=calloc -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-companion-scan
test-symbol-companion-scan: $(BUILD_DIR)/test-symbol-companion-scan
	$(BUILD_DIR)/test-symbol-companion-scan

test: test-symbol-companion-scan
-include $(BUILD_DIR)/tests/unit/test_symbol_companion_scan.d

$(BUILD_DIR)/test-symbol-companion-discovery: $(BUILD_DIR)/tests/integration/test_symbol_companion_discovery.o $(BUILD_DIR)/src/symbol/helper.o $(BUILD_DIR)/src/symbol/worker.o $(BUILD_DIR)/src/symbol/process.o $(BUILD_DIR)/src/symbol/schedule.o $(BUILD_DIR)/src/symbol/wire.o $(BUILD_DIR)/src/symbol/budget.o $(BUILD_DIR)/src/symbol/operation.o $(BUILD_DIR)/src/symbol/native_image.o $(BUILD_DIR)/src/symbol/native_process.o $(BUILD_DIR)/src/symbol/native_maps.o $(BUILD_DIR)/src/symbol/catalog_plan.o $(BUILD_DIR)/src/symbol/acquire.o $(BUILD_DIR)/src/symbol/storage.o $(BUILD_DIR)/src/symbol/equal.o $(BUILD_DIR)/src/symbol/sha256.o $(BUILD_DIR)/src/symbol/admission.o $(BUILD_DIR)/src/symbol/artifact.o $(BUILD_DIR)/src/symbol/symbols.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/companion_scan.o $(BUILD_DIR)/src/symbol/companion_receipt.o $(BUILD_DIR)/src/symbol/companion_metadata.o $(BUILD_DIR)/src/symbol/crc32.o $(BUILD_DIR)/src/symbol/companion_paths.o
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-companion-discovery
test-symbol-companion-discovery: $(BUILD_DIR)/test-symbol-companion-discovery $(BINARY) $(BUILD_DIR)/companion-pair.stamp
	$(BUILD_DIR)/test-symbol-companion-discovery $(abspath $(BINARY)) "$(abspath $(BUILD_DIR))/companion pair/primary" "$(abspath $(BUILD_DIR))/companion pair/fixture with spaces.debug"

test: test-symbol-companion-discovery
-include $(BUILD_DIR)/tests/integration/test_symbol_companion_discovery.d

$(BUILD_DIR)/test-symbol-companion-owner: $(BUILD_DIR)/tests/unit/test_symbol_companion_owner.o $(addprefix $(BUILD_DIR)/src/symbol/,query_scope.o evidence.o identity.o) $(BUILD_DIR)/src/symbol/companion.o $(BUILD_DIR)/src/symbol/companion_load.o $(BUILD_DIR)/src/symbol/companion_receipt.o $(BUILD_DIR)/src/symbol/companion_scan.o $(BUILD_DIR)/src/symbol/companion_metadata.o $(BUILD_DIR)/src/symbol/crc32.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/artifact.o $(BUILD_DIR)/src/symbol/admission.o $(BUILD_DIR)/src/symbol/budget.o $(BUILD_DIR)/src/symbol/sha256.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc,--wrap=tb_symbol_artifact_revise -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-companion-owner
test-symbol-companion-owner: $(BUILD_DIR)/test-symbol-companion-owner
	$(BUILD_DIR)/test-symbol-companion-owner

test: test-symbol-companion-owner
-include $(BUILD_DIR)/tests/unit/test_symbol_companion_owner.d

$(BUILD_DIR)/test-symbol-companion-attach: $(BUILD_DIR)/tests/integration/test_symbol_companion_attach.o $(BUILD_DIR)/src/symbol/helper.o $(BUILD_DIR)/src/symbol/worker.o $(BUILD_DIR)/src/symbol/process.o $(BUILD_DIR)/src/symbol/schedule.o $(BUILD_DIR)/src/symbol/wire.o $(BUILD_DIR)/src/symbol/budget.o $(BUILD_DIR)/src/symbol/operation.o $(BUILD_DIR)/src/symbol/native_image.o $(BUILD_DIR)/src/symbol/native_process.o $(BUILD_DIR)/src/symbol/native_maps.o $(BUILD_DIR)/src/symbol/catalog_plan.o $(BUILD_DIR)/src/symbol/acquire.o $(BUILD_DIR)/src/symbol/storage.o $(BUILD_DIR)/src/symbol/equal.o $(BUILD_DIR)/src/symbol/sha256.o $(BUILD_DIR)/src/symbol/admission.o $(BUILD_DIR)/src/symbol/artifact.o $(BUILD_DIR)/src/symbol/symbols.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/companion_scan.o $(BUILD_DIR)/src/symbol/companion_receipt.o $(BUILD_DIR)/src/symbol/companion_metadata.o $(BUILD_DIR)/src/symbol/crc32.o $(BUILD_DIR)/src/symbol/companion_paths.o $(BUILD_DIR)/src/symbol/companion.o $(BUILD_DIR)/src/symbol/companion_load.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-companion-attach
test-symbol-companion-attach: $(BUILD_DIR)/test-symbol-companion-attach $(BINARY) $(BUILD_DIR)/companion-pair.stamp
	$(BUILD_DIR)/test-symbol-companion-attach $(abspath $(BINARY)) "$(abspath $(BUILD_DIR))/companion pair/primary" "$(abspath $(BUILD_DIR))/companion pair/fixture with spaces.debug"

test: test-symbol-companion-attach
-include $(BUILD_DIR)/tests/integration/test_symbol_companion_attach.d

$(BUILD_DIR)/test-symbol-search: $(BUILD_DIR)/tests/unit/test_symbol_search.o $(BUILD_DIR)/src/symbol/match.o $(BUILD_DIR)/src/symbol/index.o $(BUILD_DIR)/src/symbol/order.o $(BUILD_DIR)/src/symbol/search.o $(BUILD_DIR)/src/symbol/identity.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc,--wrap=calloc -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-search
test-symbol-search: $(BUILD_DIR)/test-symbol-search
	$(BUILD_DIR)/test-symbol-search

test: test-symbol-search
-include $(BUILD_DIR)/tests/unit/test_symbol_search.d

$(BUILD_DIR)/search-fixture: tests/fixtures/native/companion.c
	mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(PROJECT_CPPFLAGS) -O0 -g $(PROJECT_CFLAGS) -rdynamic -o $@ $<

$(BUILD_DIR)/test-symbol-search-native: $(BUILD_DIR)/tests/integration/test_symbol_search_native.o $(BUILD_DIR)/src/symbol/match.o $(BUILD_DIR)/src/symbol/index.o $(BUILD_DIR)/src/symbol/order.o $(BUILD_DIR)/src/symbol/search.o $(BUILD_DIR)/src/symbol/identity.o $(BUILD_DIR)/src/symbol/budget.o $(BUILD_DIR)/src/symbol/symbols.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/elf_catalog.o $(BUILD_DIR)/src/symbol/window.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-search-native
test-symbol-search-native: $(BUILD_DIR)/test-symbol-search-native $(BUILD_DIR)/search-fixture
	$(BUILD_DIR)/test-symbol-search-native $(BUILD_DIR)/search-fixture

test: test-symbol-search-native
-include $(BUILD_DIR)/tests/integration/test_symbol_search_native.d

$(BUILD_DIR)/test-symbol-window: $(BUILD_DIR)/tests/unit/test_symbol_window.o $(BUILD_DIR)/src/symbol/window.o $(BUILD_DIR)/src/symbol/match.o $(BUILD_DIR)/src/symbol/index.o $(BUILD_DIR)/src/symbol/order.o $(BUILD_DIR)/src/symbol/search.o $(BUILD_DIR)/src/symbol/identity.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc,--wrap=calloc -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-window
test-symbol-window: $(BUILD_DIR)/test-symbol-window
	$(BUILD_DIR)/test-symbol-window

test: test-symbol-window
-include $(BUILD_DIR)/tests/unit/test_symbol_window.d

$(BUILD_DIR)/test-symbol-elf-catalog: $(BUILD_DIR)/tests/unit/test_symbol_elf_catalog.o $(BUILD_DIR)/src/symbol/elf_catalog.o $(BUILD_DIR)/src/symbol/index.o $(BUILD_DIR)/src/symbol/order.o $(BUILD_DIR)/src/symbol/match.o $(BUILD_DIR)/src/symbol/symbols.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/identity.o $(BUILD_DIR)/src/symbol/budget.o
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc,--wrap=calloc,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-elf-catalog
test-symbol-elf-catalog: $(BUILD_DIR)/test-symbol-elf-catalog
	$(BUILD_DIR)/test-symbol-elf-catalog

test: test-symbol-elf-catalog
-include $(BUILD_DIR)/tests/unit/test_symbol_elf_catalog.d

SYMBOL_DWARF_SOURCE_OBJECTS := $(addprefix $(BUILD_DIR)/src/symbol/,dwarf_sources.o references.o units.o dies.o abbrev.o form.o leb.o dwarf.o reader.o sections.o elf.o file.o budget.o)

$(BUILD_DIR)/test-symbol-dwarf-sources: $(BUILD_DIR)/tests/unit/test_symbol_dwarf_sources.o $(SYMBOL_DWARF_SOURCE_OBJECTS)
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc,--wrap=calloc,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-dwarf-sources
test-symbol-dwarf-sources: $(BUILD_DIR)/test-symbol-dwarf-sources
	$(BUILD_DIR)/test-symbol-dwarf-sources

test: test-symbol-dwarf-sources
-include $(BUILD_DIR)/tests/unit/test_symbol_dwarf_sources.d

$(BUILD_DIR)/test-symbol-dwarf-sources-native: $(BUILD_DIR)/tests/integration/test_symbol_dwarf_sources_native.o $(SYMBOL_DWARF_SOURCE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-dwarf-sources-native
test-symbol-dwarf-sources-native: $(BUILD_DIR)/test-symbol-dwarf-sources-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units
	$(BUILD_DIR)/test-symbol-dwarf-sources-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units

test: test-symbol-dwarf-sources-native
-include $(BUILD_DIR)/tests/integration/test_symbol_dwarf_sources_native.d

SYMBOL_DWARF_SEMANTIC_OBJECTS := $(SYMBOL_DWARF_SOURCE_OBJECTS) $(addprefix $(BUILD_DIR)/src/symbol/,dwarf_semantics.o entities.o attributes.o graph.o relations.o context.o scope_graph.o locality.o inline_scope.o constants.o)

$(BUILD_DIR)/test-symbol-dwarf-semantics: $(BUILD_DIR)/tests/unit/test_symbol_dwarf_semantics.o $(SYMBOL_DWARF_SEMANTIC_OBJECTS)
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc,--wrap=calloc,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-dwarf-semantics
test-symbol-dwarf-semantics: $(BUILD_DIR)/test-symbol-dwarf-semantics
	$(BUILD_DIR)/test-symbol-dwarf-semantics

test: test-symbol-dwarf-semantics
-include $(BUILD_DIR)/tests/unit/test_symbol_dwarf_semantics.d

$(BUILD_DIR)/test-symbol-dwarf-semantics-native: $(BUILD_DIR)/tests/integration/test_symbol_dwarf_semantics_native.o $(SYMBOL_DWARF_SEMANTIC_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-dwarf-semantics-native
test-symbol-dwarf-semantics-native: $(BUILD_DIR)/test-symbol-dwarf-semantics-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units
	$(BUILD_DIR)/test-symbol-dwarf-semantics-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units

test: test-symbol-dwarf-semantics-native
-include $(BUILD_DIR)/tests/integration/test_symbol_dwarf_semantics_native.d

SYMBOL_DWARF_NAME_OBJECTS := $(SYMBOL_DWARF_SEMANTIC_OBJECTS) $(addprefix $(BUILD_DIR)/src/symbol/,dwarf_names.o qualified.o inherited_text.o inherit.o string_order.o name_order.o text.o strings.o string_offsets.o)

$(BUILD_DIR)/test-symbol-dwarf-names: $(BUILD_DIR)/tests/unit/test_symbol_dwarf_names.o $(SYMBOL_DWARF_NAME_OBJECTS)
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc,--wrap=calloc,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-dwarf-names
test-symbol-dwarf-names: $(BUILD_DIR)/test-symbol-dwarf-names
	$(BUILD_DIR)/test-symbol-dwarf-names

test: test-symbol-dwarf-names
-include $(BUILD_DIR)/tests/unit/test_symbol_dwarf_names.d

$(BUILD_DIR)/test-symbol-dwarf-names-native: $(BUILD_DIR)/tests/integration/test_symbol_dwarf_names_native.o $(SYMBOL_DWARF_NAME_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-dwarf-names-native
test-symbol-dwarf-names-native: $(BUILD_DIR)/test-symbol-dwarf-names-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units
	$(BUILD_DIR)/test-symbol-dwarf-names-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units

test: test-symbol-dwarf-names-native
-include $(BUILD_DIR)/tests/integration/test_symbol_dwarf_names_native.d

SYMBOL_DWARF_PARAMETER_OBJECTS := $(SYMBOL_DWARF_SEMANTIC_OBJECTS) $(addprefix $(BUILD_DIR)/src/symbol/,dwarf_parameters.o parameters.o parameter_links.o parameter_source.o)

$(BUILD_DIR)/test-symbol-dwarf-parameters-native: $(BUILD_DIR)/tests/integration/test_symbol_dwarf_parameters_native.o $(SYMBOL_DWARF_PARAMETER_OBJECTS)
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=pread -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-dwarf-parameters-native
test-symbol-dwarf-parameters-native: $(BUILD_DIR)/test-symbol-dwarf-parameters-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units
	$(BUILD_DIR)/test-symbol-dwarf-parameters-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units

test: test-symbol-dwarf-parameters-native
-include $(BUILD_DIR)/tests/integration/test_symbol_dwarf_parameters_native.d

$(BUILD_DIR)/test-symbol-dwarf-parameters: $(BUILD_DIR)/tests/unit/test_symbol_dwarf_parameters.o $(SYMBOL_DWARF_PARAMETER_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-dwarf-parameters
test-symbol-dwarf-parameters: $(BUILD_DIR)/test-symbol-dwarf-parameters
	$(BUILD_DIR)/test-symbol-dwarf-parameters

test: test-symbol-dwarf-parameters
-include $(BUILD_DIR)/tests/unit/test_symbol_dwarf_parameters.d

SYMBOL_DWARF_TYPE_OBJECTS := $(SYMBOL_DWARF_NAME_OBJECTS) $(addprefix $(BUILD_DIR)/src/symbol/,dwarf_references.o dwarf_types.o type_recipe.o)

$(BUILD_DIR)/test-symbol-dwarf-types-native: $(BUILD_DIR)/tests/integration/test_symbol_dwarf_types_native.o $(SYMBOL_DWARF_TYPE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-dwarf-types-native
test-symbol-dwarf-types-native: $(BUILD_DIR)/test-symbol-dwarf-types-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units
	$(BUILD_DIR)/test-symbol-dwarf-types-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units

test: test-symbol-dwarf-types-native
-include $(BUILD_DIR)/tests/integration/test_symbol_dwarf_types_native.d

$(BUILD_DIR)/test-symbol-dwarf-types: $(BUILD_DIR)/tests/unit/test_symbol_dwarf_types.o $(SYMBOL_DWARF_TYPE_OBJECTS)
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-dwarf-types
test-symbol-dwarf-types: $(BUILD_DIR)/test-symbol-dwarf-types
	$(BUILD_DIR)/test-symbol-dwarf-types

test: test-symbol-dwarf-types
-include $(BUILD_DIR)/tests/unit/test_symbol_dwarf_types.d

SYMBOL_DWARF_CALLABLE_OBJECTS := $(SYMBOL_DWARF_TYPE_OBJECTS) $(addprefix $(BUILD_DIR)/src/symbol/,dwarf_callable.o dwarf_parameters.o parameters.o parameter_links.o parameter_source.o callable.o inherited_flag.o)

$(BUILD_DIR)/test-symbol-dwarf-callable-native: $(BUILD_DIR)/tests/integration/test_symbol_dwarf_callable_native.o $(BUILD_DIR)/src/symbol/policy.o $(SYMBOL_DWARF_CALLABLE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-dwarf-callable-native
test-symbol-dwarf-callable-native: $(BUILD_DIR)/test-symbol-dwarf-callable-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units
	$(BUILD_DIR)/test-symbol-dwarf-callable-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units

test: test-symbol-dwarf-callable-native
-include $(BUILD_DIR)/tests/integration/test_symbol_dwarf_callable_native.d

$(BUILD_DIR)/test-symbol-dwarf-callable: $(BUILD_DIR)/tests/unit/test_symbol_dwarf_callable.o $(SYMBOL_DWARF_CALLABLE_OBJECTS)
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-dwarf-callable
test-symbol-dwarf-callable: $(BUILD_DIR)/test-symbol-dwarf-callable
	$(BUILD_DIR)/test-symbol-dwarf-callable

test: test-symbol-dwarf-callable
-include $(BUILD_DIR)/tests/unit/test_symbol_dwarf_callable.d

SYMBOL_DWARF_PROVENANCE_OBJECTS := $(SYMBOL_DWARF_NAME_OBJECTS) $(addprefix $(BUILD_DIR)/src/symbol/,dwarf_provenance.o dwarf_line.o source_file.o source_path.o source_context.o source_prepare.o line_reference.o line_files.o line.o code_locations.o code_attributes.o range_index.o ranges.o indexed_tables.o)

$(BUILD_DIR)/test-symbol-dwarf-provenance-native: $(BUILD_DIR)/tests/integration/test_symbol_dwarf_provenance_native.o $(SYMBOL_DWARF_PROVENANCE_OBJECTS) $(BUILD_DIR)/src/symbol/source_locations.o $(BUILD_DIR)/src/symbol/source_locations_wire.o $(BUILD_DIR)/src/symbol/identity.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-dwarf-provenance-native
test-symbol-dwarf-provenance-native: $(BUILD_DIR)/test-symbol-dwarf-provenance-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units
	$(BUILD_DIR)/test-symbol-dwarf-provenance-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units

test: test-symbol-dwarf-provenance-native
-include $(BUILD_DIR)/tests/integration/test_symbol_dwarf_provenance_native.d

$(BUILD_DIR)/test-symbol-dwarf-provenance: $(BUILD_DIR)/tests/unit/test_symbol_dwarf_provenance.o $(SYMBOL_DWARF_PROVENANCE_OBJECTS)
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-dwarf-provenance
test-symbol-dwarf-provenance: $(BUILD_DIR)/test-symbol-dwarf-provenance
	$(BUILD_DIR)/test-symbol-dwarf-provenance

test: test-symbol-dwarf-provenance
-include $(BUILD_DIR)/tests/unit/test_symbol_dwarf_provenance.d

SYMBOL_DWARF_CATALOG_OBJECTS := $(SYMBOL_DWARF_PROVENANCE_OBJECTS) $(addprefix $(BUILD_DIR)/src/symbol/,dwarf_catalog.o index.o order.o identity.o match.o search.o window.o)

$(BUILD_DIR)/test-symbol-source-index: $(BUILD_DIR)/tests/unit/test_symbol_source_index.o $(addprefix $(BUILD_DIR)/src/symbol/,index.o order.o identity.o match.o search.o window.o budget.o)
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc -Wl,--wrap=calloc -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-source-index
test-symbol-source-index: $(BUILD_DIR)/test-symbol-source-index
	$(BUILD_DIR)/test-symbol-source-index

test: test-symbol-source-index
-include $(BUILD_DIR)/tests/unit/test_symbol_source_index.d

$(BUILD_DIR)/test-symbol-dwarf-catalog-native: $(BUILD_DIR)/tests/integration/test_symbol_dwarf_catalog_native.o $(SYMBOL_DWARF_CATALOG_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-dwarf-catalog-native
test-symbol-dwarf-catalog-native: $(BUILD_DIR)/test-symbol-dwarf-catalog-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units
	$(BUILD_DIR)/test-symbol-dwarf-catalog-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units

test: test-symbol-dwarf-catalog-native
-include $(BUILD_DIR)/tests/integration/test_symbol_dwarf_catalog_native.d

$(BUILD_DIR)/test-symbol-dwarf-catalog: $(BUILD_DIR)/tests/unit/test_symbol_dwarf_catalog.o $(SYMBOL_DWARF_CATALOG_OBJECTS)
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=pread -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-dwarf-catalog
test-symbol-dwarf-catalog: $(BUILD_DIR)/test-symbol-dwarf-catalog
	$(BUILD_DIR)/test-symbol-dwarf-catalog

test: test-symbol-dwarf-catalog
-include $(BUILD_DIR)/tests/unit/test_symbol_dwarf_catalog.d

SYMBOL_QUERY_SCOPE_OBJECTS := $(addprefix $(BUILD_DIR)/src/symbol/,query_scope.o evidence.o scalar.o scalar_decimal.o companion.o companion_receipt.o artifact.o admission.o budget.o identity.o reader.o companion_metadata.o)

$(BUILD_DIR)/test-symbol-query-scope: $(BUILD_DIR)/tests/unit/test_symbol_query_scope.o $(SYMBOL_QUERY_SCOPE_OBJECTS) $(BUILD_DIR)/src/symbol/prepared.o $(BUILD_DIR)/src/symbol/runtime.o $(BUILD_DIR)/src/symbol/runtime_images.o
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-query-scope
test-symbol-query-scope: $(BUILD_DIR)/test-symbol-query-scope
	$(BUILD_DIR)/test-symbol-query-scope

test: test-symbol-query-scope
-include $(BUILD_DIR)/tests/unit/test_symbol_query_scope.d

SYMBOL_DISCOVERY_OBJECTS := $(sort $(SYMBOL_DWARF_CATALOG_OBJECTS) $(SYMBOL_DWARF_CALLABLE_OBJECTS) $(BUILD_DIR)/src/symbol/record_details.o $(BUILD_DIR)/src/symbol/record_prepare.o $(BUILD_DIR)/src/symbol/scalar_type.o $(BUILD_DIR)/src/symbol/scalar.o $(BUILD_DIR)/src/symbol/scalar_decimal.o $(BUILD_DIR)/src/symbol/preparation_wire.o $(BUILD_DIR)/src/symbol/tables.o $(BUILD_DIR)/src/symbol/location.o $(BUILD_DIR)/src/symbol/identity.o $(BUILD_DIR)/src/symbol/inline_details.o $(BUILD_DIR)/src/symbol/policy.o $(addprefix $(BUILD_DIR)/src/symbol/,discovery.o discovery_wire.o merged.o sha256.o elf_catalog.o storage.o symbols.o)) $(addprefix $(BUILD_DIR)/src/symbol/,source_locations.o source_locations_wire.o)
SYMBOL_OPERATION_TESTS := test-symbol-helper test-symbol-helper-native test-symbol-operation \
  test-symbol-resource test-symbol-inspect test-symbol-companion-discovery test-symbol-companion-attach
$(addprefix $(BUILD_DIR)/,$(SYMBOL_OPERATION_TESTS)): $(SYMBOL_DISCOVERY_OBJECTS)

$(BUILD_DIR)/test-symbol-discovery-native: $(BUILD_DIR)/tests/integration/test_symbol_discovery_native.o $(SYMBOL_DISCOVERY_OBJECTS) $(addprefix $(BUILD_DIR)/src/symbol/,helper.o worker.o process.o schedule.o wire.o operation.o native_image.o native_process.o native_maps.o catalog_plan.o acquire.o equal.o sha256.o companion_scan.o companion_receipt.o companion_metadata.o crc32.o)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-discovery-native
test-symbol-discovery-native: $(BUILD_DIR)/test-symbol-discovery-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units
	$(BUILD_DIR)/test-symbol-discovery-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-type-units

test: test-symbol-discovery-native
-include $(BUILD_DIR)/tests/integration/test_symbol_discovery_native.d

$(BUILD_DIR)/test-symbol-discovery: $(BUILD_DIR)/tests/unit/test_symbol_discovery.o $(SYMBOL_DISCOVERY_OBJECTS)
	$(CC) $(LDFLAGS) -Wl,--wrap=calloc -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-discovery
test-symbol-discovery: $(BUILD_DIR)/test-symbol-discovery
	$(BUILD_DIR)/test-symbol-discovery

test: test-symbol-discovery
-include $(BUILD_DIR)/tests/unit/test_symbol_discovery.d

# Both index sorting and combined queries use the same full-field ordering.

SYMBOL_MERGED_OBJECTS := $(addprefix $(BUILD_DIR)/src/symbol/,merged.o order.o window.o search.o index.o match.o identity.o sha256.o budget.o)
$(BUILD_DIR)/test-symbol-merged: $(BUILD_DIR)/tests/unit/test_symbol_merged.o $(SYMBOL_MERGED_OBJECTS)
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc,--wrap=calloc -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-merged
test-symbol-merged: $(BUILD_DIR)/test-symbol-merged
	$(BUILD_DIR)/test-symbol-merged

test: test-symbol-merged
-include $(BUILD_DIR)/tests/unit/test_symbol_merged.d

SYMBOL_RESULTS_OBJECTS := $(SYMBOL_DISCOVERY_OBJECTS) $(SYMBOL_QUERY_SCOPE_OBJECTS) $(addprefix $(BUILD_DIR)/src/symbol/,results.o detail_results.o prepared.o prepare_results.o source_results.o runtime.o runtime_images.o native_profiles.o native_results.o helper.o worker.o process.o schedule.o wire.o operation.o native_image.o native_process.o native_maps.o catalog_plan.o acquire.o equal.o sha256.o companion_scan.o crc32.o)
$(BUILD_DIR)/test-symbol-results-native: $(BUILD_DIR)/tests/integration/test_symbol_results_native.o $(sort $(SYMBOL_RESULTS_OBJECTS))
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-results-native
test-symbol-results-native: $(BUILD_DIR)/test-symbol-results-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5
	$(BUILD_DIR)/test-symbol-results-native $(BUILD_DIR)/symbol-fixture-dwarf4 $(BUILD_DIR)/symbol-fixture-dwarf5

test: test-symbol-results-native
-include $(BUILD_DIR)/tests/integration/test_symbol_results_native.d

# Explicit developer measurements; never part of the automatic test baseline.
$(BUILD_DIR)/symbol-measure: $(BUILD_DIR)/tests/support/symbol_measure.o $(BUILD_DIR)/src/symbol/policy.o $(sort $(SYMBOL_RESULTS_OBJECTS))
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(JSON_LIBS) $(LDLIBS)

.PHONY: symbol-measure
symbol-measure: $(BUILD_DIR)/symbol-measure
-include $(BUILD_DIR)/tests/support/symbol_measure.d

$(BUILD_DIR)/test-symbol-policy: $(BUILD_DIR)/tests/unit/test_symbol_policy.o $(BUILD_DIR)/src/symbol/policy.o $(sort $(SYMBOL_RESULTS_OBJECTS))
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-policy
test-symbol-policy: $(BUILD_DIR)/test-symbol-policy
	$(BUILD_DIR)/test-symbol-policy

test: test-symbol-policy
-include $(BUILD_DIR)/tests/unit/test_symbol_policy.d

$(BUILD_DIR)/test-interactions-tui: $(BUILD_DIR)/tests/integration/test_interactions_tui.o $(BUILD_DIR)/tests/support/terminal.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-interactions test-interactions-tmux
test-interactions: all $(BUILD_DIR)/test-interactions-tui $(BUILD_DIR)/debug-fixture
	$(BUILD_DIR)/test-interactions-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/debug-fixture)

test-interactions-tmux: all $(BUILD_DIR)/test-interactions-tui $(BUILD_DIR)/debug-fixture
	TB_INTERACTIONS_TMUX=1 $(BUILD_DIR)/test-interactions-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/debug-fixture)

test-native: test-interactions
test-tmux: test-interactions-tmux

-include $(BUILD_DIR)/tests/integration/test_interactions_tui.d


$(BUILD_DIR)/test-symbol-catalog-plan: $(BUILD_DIR)/tests/unit/test_symbol_catalog_plan.o $(addprefix $(BUILD_DIR)/src/symbol/,catalog_plan.o file.o reader.o budget.o)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-catalog-plan
test-symbol-catalog-plan: $(BUILD_DIR)/test-symbol-catalog-plan
	$(BUILD_DIR)/test-symbol-catalog-plan

test: test-symbol-catalog-plan

-include $(BUILD_DIR)/tests/unit/test_symbol_catalog_plan.d


$(BUILD_DIR)/test-symbol-browser: $(BUILD_DIR)/tests/integration/test_symbol_browser.o $(BUILD_DIR)/src/model/symbol_browser.o $(BUILD_DIR)/src/model/source_preview.o $(BUILD_DIR)/src/symbol/companion_load.o $(BUILD_DIR)/src/symbol/companion_paths.o $(BUILD_DIR)/src/symbol/source_check.o $(BUILD_DIR)/src/symbol/md5.o $(BUILD_DIR)/src/symbol/policy.o $(sort $(SYMBOL_RESULTS_OBJECTS)) $(addprefix $(BUILD_DIR)/src/,model/code.o model/browse.o model/monitor.o model/mmio.o model/images.o model/context.o gdb/controller.o gdb/mi.o session/paths.o)
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(LDLIBS)

.PHONY: test-symbol-browser
test-symbol-browser: $(BUILD_DIR)/test-symbol-browser $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/companion-pair.stamp
	$(BUILD_DIR)/test-symbol-browser $(BUILD_DIR)/symbol-fixture-dwarf5 "$(BUILD_DIR)/companion pair/primary"

test: test-symbol-browser

-include $(BUILD_DIR)/tests/integration/test_symbol_browser.d

$(BUILD_DIR)/test-symbol-browser-tui: $(BUILD_DIR)/tests/integration/test_symbol_browser_tui.o $(BUILD_DIR)/tests/support/terminal.o $(BUILD_DIR)/src/tui/preferences.o $(BUILD_DIR)/src/tui/keybinds.o $(BUILD_DIR)/src/tui/theme.o
	$(CC) $(LDFLAGS) -o $@ $^ $(NCURSES_LIBS) $(JSON_LIBS) $(LDLIBS)

.PHONY: test-symbol-browser-tui
test-symbol-browser-tui: all $(BUILD_DIR)/test-symbol-browser-tui $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/fake-mi
	$(BUILD_DIR)/test-symbol-browser-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/symbol-fixture-dwarf5) $(abspath $(BUILD_DIR)/fake-mi)
	TB_SYMBOL_UI_KEYS=1 TB_SYMBOL_UI_VIM=1 $(BUILD_DIR)/test-symbol-browser-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/symbol-fixture-dwarf5) $(abspath $(BUILD_DIR)/fake-mi)

test: test-symbol-browser-tui
-include $(BUILD_DIR)/tests/integration/test_symbol_browser_tui.d

.PHONY: test-symbol-browser-tmux
test-symbol-browser-tmux: all $(BUILD_DIR)/test-symbol-browser-tui $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/fake-mi
	TB_SYMBOL_UI_TMUX=1 TB_SYMBOL_UI_KEYS=1 TB_SYMBOL_UI_VIM=1 $(BUILD_DIR)/test-symbol-browser-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/symbol-fixture-dwarf5) $(abspath $(BUILD_DIR)/fake-mi)

test-tmux: test-symbol-browser-tmux

$(BUILD_DIR)/test-symbol-location: $(BUILD_DIR)/tests/unit/test_symbol_location.o $(addprefix $(BUILD_DIR)/src/symbol/,location.o preparation_wire.o scalar.o scalar_decimal.o identity.o code_locations.o range_index.o ranges.o indexed_tables.o dwarf.o leb.o reader.o)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-location
test-symbol-location: $(BUILD_DIR)/test-symbol-location
	$(BUILD_DIR)/test-symbol-location

test: test-symbol-location
-include $(BUILD_DIR)/tests/unit/test_symbol_location.d

.PHONY: test-symbol-preparation
test-symbol-preparation: $(BUILD_DIR)/test-symbol-browser $(BUILD_DIR)/symbol-fixture-dwarf5
	TB_SYMBOL_PREPARATION_ONLY=1 $(BUILD_DIR)/test-symbol-browser $(BUILD_DIR)/symbol-fixture-dwarf5 unused


$(BUILD_DIR)/test-symbol-scalar: $(BUILD_DIR)/tests/unit/test_symbol_scalar.o $(BUILD_DIR)/src/symbol/scalar.o $(BUILD_DIR)/src/symbol/scalar_decimal.o
	$(CC) $(LDFLAGS) -o $@ $^ -lm $(LDLIBS)

.PHONY: test-symbol-scalar
test-symbol-scalar: $(BUILD_DIR)/test-symbol-scalar
	$(BUILD_DIR)/test-symbol-scalar

test: test-symbol-scalar

-include $(BUILD_DIR)/tests/unit/test_symbol_scalar.d

$(BUILD_DIR)/test-native-watch: $(BUILD_DIR)/tests/integration/test_native_watch.o $(BUILD_DIR)/src/tui/setup_capture.o $(BUILD_DIR)/src/session/setup.o $(BUILD_DIR)/src/session/profiles.o $(BUILD_DIR)/src/layout/layout.o $(BUILD_DIR)/src/tui/demo.o $(BUILD_DIR)/src/model/breakpoints.o $(BUILD_DIR)/src/model/variables.o $(NATIVE_WATCH_OBJECTS) $(BUILD_DIR)/src/model/memory.o $(BUILD_DIR)/src/model/context.o $(BUILD_DIR)/src/model/code.o $(BUILD_DIR)/src/model/browse.o $(BUILD_DIR)/src/model/monitor.o $(BUILD_DIR)/src/model/mmio.o $(BUILD_DIR)/src/model/images.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o $(BUILD_DIR)/src/session/paths.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(JSON_LIBS) $(LDLIBS)

.PHONY: test-native-watch
test-native-watch: $(BUILD_DIR)/test-native-watch $(BUILD_DIR)/fake-mi
	$(BUILD_DIR)/test-native-watch $(abspath $(BUILD_DIR)/fake-mi)

test: test-native-watch
-include $(BUILD_DIR)/tests/integration/test_native_watch.d

.PHONY: test-native-memory
test-native-memory: $(BUILD_DIR)/test-native-watch $(BUILD_DIR)/fake-mi
	TB_NATIVE_MEMORY_ONLY=1 $(BUILD_DIR)/test-native-watch $(abspath $(BUILD_DIR)/fake-mi)

test: test-native-memory

$(BUILD_DIR)/test-mi-rejection: $(BUILD_DIR)/tests/unit/test_mi_rejection.o $(BUILD_DIR)/src/gdb/mi.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-mi-rejection
test-mi-rejection: $(BUILD_DIR)/test-mi-rejection
	$(BUILD_DIR)/test-mi-rejection

test: test-mi-rejection
-include $(BUILD_DIR)/tests/unit/test_mi_rejection.d

$(BUILD_DIR)/test-native-break: $(BUILD_DIR)/tests/integration/test_native_break.o $(BUILD_DIR)/src/model/breakpoints.o $(BUILD_DIR)/src/model/memory.o $(BUILD_DIR)/src/model/context.o $(BUILD_DIR)/src/model/code.o $(BUILD_DIR)/src/model/browse.o $(BUILD_DIR)/src/model/monitor.o $(BUILD_DIR)/src/model/mmio.o $(BUILD_DIR)/src/model/images.o $(BUILD_DIR)/src/gdb/controller.o $(BUILD_DIR)/src/gdb/mi.o $(BUILD_DIR)/src/session/paths.o $(SYMBOL_RUNTIME_OBJECTS) $(BUILD_DIR)/src/tui/setup_capture.o $(BUILD_DIR)/src/session/setup.o $(BUILD_DIR)/src/tui/demo.o $(BUILD_DIR)/src/layout/layout.o $(BUILD_DIR)/src/model/variables.o $(BUILD_DIR)/src/model/native_watch.o
	$(CC) $(LDFLAGS) -o $@ $^ $(ELF_LIBS) $(JSON_LIBS)

.PHONY: test-native-break
test-native-break: $(BUILD_DIR)/test-native-break $(BUILD_DIR)/fake-mi
	$(BUILD_DIR)/test-native-break $(abspath $(BUILD_DIR)/fake-mi)

test: test-native-break

-include $(BUILD_DIR)/tests/integration/test_native_break.d

$(BUILD_DIR)/test-setup-native: $(BUILD_DIR)/tests/unit/test_setup_native.o $(BUILD_DIR)/src/session/setup.o
	$(CC) $(LDFLAGS) -o $@ $^ $(JSON_LIBS) $(LDLIBS)

.PHONY: test-setup-native
test-setup-native: $(BUILD_DIR)/test-setup-native
	$(BUILD_DIR)/test-setup-native

test: test-setup-native
-include $(BUILD_DIR)/tests/unit/test_setup_native.d

$(BUILD_DIR)/test-symbol-native-maps: $(BUILD_DIR)/tests/unit/test_symbol_native_maps.o $(BUILD_DIR)/src/symbol/native_maps.o $(BUILD_DIR)/src/symbol/reader.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-native-maps
test-symbol-native-maps: $(BUILD_DIR)/test-symbol-native-maps
	$(BUILD_DIR)/test-symbol-native-maps

test: test-symbol-native-maps
-include $(BUILD_DIR)/tests/unit/test_symbol_native_maps.d

$(BUILD_DIR)/test-symbol-native-process: $(BUILD_DIR)/tests/integration/test_symbol_native_process.o $(BUILD_DIR)/src/symbol/native_process.o $(BUILD_DIR)/src/symbol/native_maps.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/budget.o $(BUILD_DIR)/src/symbol/storage.o
	$(CC) $(LDFLAGS) -Wl,--wrap=uname -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-native-process
test-symbol-native-process: $(BUILD_DIR)/test-symbol-native-process
	$(BUILD_DIR)/test-symbol-native-process

test: test-symbol-native-process
-include $(BUILD_DIR)/tests/integration/test_symbol_native_process.d

SYMBOL_NATIVE_IMAGE_OBJECTS := $(SYMBOL_DISCOVERY_OBJECTS) $(addprefix $(BUILD_DIR)/src/symbol/,operation.o catalog_plan.o acquire.o storage.o sha256.o symbols.o companion_scan.o companion_receipt.o companion_metadata.o crc32.o) $(BUILD_DIR)/tests/integration/test_symbol_native_image.o $(BUILD_DIR)/src/symbol/native_image.o $(BUILD_DIR)/src/symbol/native_process.o $(BUILD_DIR)/src/symbol/native_maps.o $(BUILD_DIR)/src/symbol/sections.o $(BUILD_DIR)/src/symbol/file.o $(BUILD_DIR)/src/symbol/elf.o $(BUILD_DIR)/src/symbol/equal.o $(BUILD_DIR)/src/symbol/reader.o $(BUILD_DIR)/src/symbol/budget.o

$(BUILD_DIR)/test-symbol-native-image: $(SYMBOL_NATIVE_IMAGE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD_DIR)/test-symbol-native-image-exec: $(SYMBOL_NATIVE_IMAGE_OBJECTS)
	$(CC) $(LDFLAGS) -no-pie -o $@ $^ $(LDLIBS)

.PHONY: test-symbol-native-image
test-symbol-native-image: $(BUILD_DIR)/test-symbol-native-image $(BUILD_DIR)/test-symbol-native-image-exec
	$(BUILD_DIR)/test-symbol-native-image
	$(BUILD_DIR)/test-symbol-native-image-exec

test: test-symbol-native-image
-include $(BUILD_DIR)/tests/integration/test_symbol_native_image.d

SYMBOL_NATIVE_BINDING_OBJECTS := $(filter-out $(BUILD_DIR)/src/main.o $(BUILD_DIR)/src/tui/app.o,$(OBJECTS))
$(BUILD_DIR)/test-symbol-native-binding: $(BUILD_DIR)/tests/integration/test_symbol_native_binding.o $(SYMBOL_NATIVE_BINDING_OBJECTS)
	$(CC) $(LDFLAGS) -Wl,--wrap=tb_gdb_request,--wrap=tb_gdb_request_guarded,--wrap=tb_gdb_request_rejectable,--wrap=tb_gdb_request_rejectable_guarded,--wrap=tb_gdb_cli_request -o $@ $^ $(NCURSES_LIBS) $(ELF_LIBS) $(JSON_LIBS) $(LDLIBS)

.PHONY: test-symbol-native-binding
$(BUILD_DIR)/symbol-fixture-source-rows: tests/fixtures/native/symbols/source_rows.S
	mkdir -p $(dir $@)
	$(CC) -nostdlib -no-pie -Wl,-e,native_source_256 $< -o $@

test-symbol-native-binding: $(BUILD_DIR)/test-symbol-native-binding $(BUILD_DIR)/symbol-fixture-dwarf5 $(BUILD_DIR)/symbol-fixture-source-rows $(BUILD_DIR)/debug-fixture
	$(BUILD_DIR)/test-symbol-native-binding $(abspath $(BUILD_DIR)/symbol-fixture-dwarf5) $(abspath $(BUILD_DIR)/symbol-fixture-source-rows) $(abspath $(BUILD_DIR)/debug-fixture)

test-native: test-symbol-native-binding

.PHONY: test-symbol-native-source-tui
test-symbol-native-source-tui: all $(BUILD_DIR)/test-symbol-browser-tui $(BUILD_DIR)/symbol-fixture-dwarf5
	$(BUILD_DIR)/test-symbol-browser-tui $(abspath $(BINARY)) $(abspath $(BUILD_DIR)/symbol-fixture-dwarf5) --native-source

test-native: test-symbol-native-source-tui
