#include "tui/editor.h"
#include "tui/terminal.h"
#include "the_bugger/tui.h"
#include "the_bugger/version.h"
#include "tui/demo.h"
#include "tui/render.h"
#include "tui/theme.h"
#include "tui/preferences.h"
#include "session/session.h"
#include "session/profiles.h"
#include "session/host_paths.h"
#include "tui/setup_capture.h"
#include "tui/setup_restore.h"
#include "model/images.h"
#include "symbol/helper.h"
#include "symbol/artifact.h"
#include "model/symbol_browser.h"
#include "model/symbol_adapters.h"
#include "symbol/wire.h"

#include <curses.h>
#include <errno.h>
#include <limits.h>
#include <poll.h>
#include <locale.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wchar.h>
#include <wctype.h>

enum {
    MAX_CONTROLS = 1024,
    FIELD_SIZE   = 256,
    FORM_FIELDS  = 9,
    SYMBOL_TEXT_PAGE = 256,
    SYMBOL_TEXT_ROW = 16,
    KEYBIND_HALF = (TB_BIND_COUNT + 1) / 2
};

/* Application key codes, separate from ncurses' standard/extended keys. */
enum {
    CONTENT_LEFT = 0x1000,
    CONTENT_DOWN,
    CONTENT_UP,
    CONTENT_RIGHT,
    SGR_MOUSE,
    PASTE_BEGIN,
    WORD_BACK,
    WORD_FORWARD,
    PEEK_FIRST,
    PEEK_SECOND,
    PEEK_THIRD
};

typedef enum {
    LAUNCHER,
    CONFIGURE,
    REVIEW,
    WORKSPACE,
    RESET_CONFIRM,
    SAVE_INPUT,
    CLOSE_CONFIRM,
    CODE_MENU,
    CODE_INPUT,
    CODE_FILES,
    SOURCE_SETTINGS,
    BREAK_MENU,
    BREAK_INPUT,
    MEMORY_MENU,
    MEMORY_INPUT,
    VARIABLE_MENU,
    WATCH_INPUT,
    DATA_WATCH_INPUT,
    CONFIG_MENU,
    THEMES,
    THEME_PREVIEW,
    KEYBINDS,
    PROFILE_LIST,
    PROFILE_OPTIONS,
    PROFILE_ITEMS,
    PROFILE_TEXT,
    PROFILE_CONFIRM,
    SCRIPT_LIST,
    SCRIPT_FILTER,
    MEMORY_RANGES,
    MEMORY_RANGE,
    MEMORY_CONSENT,
    MEMORY_RANGE_INPUT,
    MMIO_SETUP,
    IMAGE_REVIEW,
    VARIABLE_EDIT,
    REGISTER_EDIT,
    RAM_REVIEW,
    SETUP_MENU,
    SETUP_SAVE,
    SETUP_INFO,
    SETUP_RESTORE_REVIEW,
    STACK_MENU,
    STACK_INPUT,
    STACK_DETAILS,
    STACK_NAMES_PAGE,
    STACK_POINTS_PAGE,
    STACK_BOUNDS,
    STACK_GUARD_PAGE,
    ROW_MENU,
    HELP_MENU,
    TRANSFER_REVIEW,
    ROW_DETAILS,
    SYMBOL_MENU,
    SYMBOL_ARTIFACTS,
    SYMBOL_DETAILS,
    SYMBOL_INPUT,
    CONSOLE_REVIEW,
    NATIVE_SOURCE_REVIEW,
    NATIVE_BREAK_MENU
} Page_e;

typedef enum {
    RANGE_ADD,
    RANGE_PREVIOUS,
    RANGE_NEXT,
    RANGE_BEGIN,
    RANGE_END,
    RANGE_POLICY,
    RANGE_WIDTH,
    RANGE_RISKS,
    RANGE_AUTHORIZE,
    RANGE_CONFIRM,
    RANGE_REVOKE,
    RANGE_REVIEW_PREVIOUS,
    RANGE_REVIEW_NEXT,
    RANGE_BROWSE,
    RANGE_SETUP,
    RANGE_SETUP_CONFIRM
} RangeAction_e;

typedef enum {
    CODE_CHOOSE_FILE,
    CODE_FIND,
    CODE_LINE,
    CODE_ADDRESS,
    CODE_STOPPED,
    CODE_MIXED,
    CODE_SOURCE_SETTINGS,
    CODE_DIRECTORY_ADD,
    CODE_RULE_FROM,
    CODE_RULE_TO,
    CODE_SETTINGS_CLEAR,
    CODE_RAW,
    CODE_RUN_TO,
    CODE_FULLSCREEN,
    CODE_ASSEMBLY_STOP,
    CODE_FOLLOW_FRAME,
    CODE_IMAGE_MAP
} CodeAction_e;

typedef enum {
    INTERACTION,
    TRANSFER_ACTION,
    DETAILS_ACTION,
    MENU_NOTE,
    CONFIG_OPEN,
    THEME_ACTION,
    KEY_ACTION,
    CHOOSE_SESSION,
    QUIT,
    SESSION_MENU,
    FIELD,
    SUBMIT,
    BACK,
    PREVIEW,
    TOOL,
    TAB,
    MENU,
    BODY,
    SHOW_VIEW,
    FOCUS_PANE,
    CANCEL_RESET,
    CONFIRM_RESET,
    MENU_SECTION,
    PANE_ACTION,
    DIVIDER,
    LOWER_TOGGLE,
    NEXT_PANE,
    PREVIOUS_PANE,
    SCROLLBAR,
    KEY_SCROLLBAR,
    SCRIPT_SCROLLBAR,
    THEME_PICK,
    THEME_SCROLLBAR,
    POPUP_SCROLLBAR,
    COMMAND_FIELD,
    COMMAND_SEND,
    CONSOLE_REVIEW_ACTION,
    NATIVE_SOURCE_ACTION,
    NATIVE_BREAK_ACTION,
    SAVE_OPEN,
    INPUT_SUBMIT,
    CLOSE_ACCEPT,
    CONTEXT_REFRESH,
    CONTEXT_ARGUMENTS,
    CONTEXT_PAGE,
    CODE_ACTIONS,
    CODE_ACTION,
    CODE_PAGE,
    CODE_FILE_PICK,
    CODE_FILE_PAGE,
    CODE_SOURCE_TAB,
    CODE_SOURCE_CLOSE,
    CODE_SOURCE_CYCLE,
    HSCROLLBAR,
    CODE_IMAGE_CONTROL,
    BREAK_OPEN,
    BREAK_ACTION,
    REGISTER_REFRESH,
    REGISTER_FORMAT,
    REGISTER_EDIT_ACTION,
    MEMORY_ACTION,
    SYMBOL_ACTION,
    MEMORY_FIELD,
    MEMORY_RANGE_ACTION,
    MEMORY_RANGE_PICK,
    VARIABLE_OPEN,
    VARIABLE_ACTION,
    DATA_WATCH_OPTION,
    PROFILE_OPEN,
    PROFILE_PICK,
    PROFILE_ACTION,
    PROFILE_ITEM,
    SCRIPT_OPEN,
    SCRIPT_PICK,
    SCRIPT_ACTION,
    REVIEW_PAGE,
    CLOSE_POLICY,
    SETUP_ACTION,
    STACK_ACTION,
    FRAME_DETAILS,
    RAM_ACTION
} ControlKind_e;

typedef enum {
    ST_READ,
    ST_FOLLOW,
    ST_NAVIGATE,
    ST_GROUP,
    ST_SIZE,
    ST_DETAILS,
    ST_FRAME,
    ST_NAMES,
    ST_BOUNDS,
    ST_CACHE_PREV,
    ST_CACHE_NEXT,
    ST_CANCEL,
    ST_POINTS,
    ST_PERMISSIONS,
    ST_PREV_WINDOW,
    ST_NEXT_WINDOW,
    ST_LOW,
    ST_HIGH,
    ST_DIRECTION,
    ST_DECLARE,
    ST_UNDECLARE,
    ST_NAME_PICK,
    ST_POINT_REMOVE,
    ST_GUARD,
    ST_GUARD_CONFIRM,
    ST_PREVIOUS_PAGE,
    ST_NEXT_PAGE,
    ST_OPEN
} StackAction_e;

typedef struct {
    TbRect_t      rect;
    ControlKind_e kind;
    int           value;
    int           pane;
} Control_t;

typedef struct {
    char          label[160];
    ControlKind_e kind;
    int           value;
    int           pane;
    int           shortcut;
    const char   *unavailable;
} PopupItem_t;


typedef struct {
    wchar_t values[FORM_FIELDS][FIELD_SIZE];
    bool    alternate;
    bool    start_server;
} Form_t;

typedef struct {
    const char *label;
    int         index;
    bool        toggle;
} Field_t;

typedef enum {
    SYMBOL_OFFLINE,
    SYMBOL_OPTIONS,
    SYMBOL_ARTIFACT_LIST,
    SYMBOL_OPEN,
    SYMBOL_SELECT,
    SYMBOL_CLOSE,
    SYMBOL_RESTART,
    SYMBOL_CLEANUP,
    SYMBOL_DISCOVER,
    SYMBOL_ATTACH,
    SYMBOL_DETACH,
    SYMBOL_NAME,
    SYMBOL_PATH,
    SYMBOL_SEARCH,
    SYMBOL_MODE,
    SYMBOL_CASE,
    SYMBOL_PROVIDER,
    SYMBOL_KIND,
    SYMBOL_ROLE,
    SYMBOL_ORIGIN,
    SYMBOL_SCOPE,
    SYMBOL_PREVIOUS,
    SYMBOL_NEXT,
    SYMBOL_RECONSTRUCT,
    SYMBOL_CANCEL,
    SYMBOL_DETAIL,
    SYMBOL_SECTION,
    SYMBOL_ITEM_NEXT,
    SYMBOL_ITEM_PREVIOUS,
    SYMBOL_TEXT_NEXT,
    SYMBOL_TEXT_PREVIOUS,
    SYMBOL_SOURCE,
    SYMBOL_MAPPING,
    SYMBOL_RETURN,
    SYMBOL_SOURCE_CANCEL,
    SYMBOL_ARTIFACT_PREVIOUS,
    SYMBOL_ARTIFACT_NEXT,
    SYMBOL_OPEN_CANCEL,
    SYMBOL_COMPANION_CANCEL,
    SYMBOL_SOURCE_OPTIONS,
    SYMBOL_SOURCE_CLEANUP,
    SYMBOL_COVERAGE,
    SYMBOL_ARTIFACT_INFO,
    SYMBOL_ATTACH_ID,
    SYMBOL_WATCH,
    SYMBOL_MEMORY,
    SYMBOL_BREAKPOINT,
    SYMBOL_RUN_TO,
    SYMBOL_NATIVE_BREAKS,
    SYMBOL_CODE_BREAK,
    SYMBOL_CODE_VIEW,
    SYMBOL_BIND
} SymbolAction_e;

typedef struct {
    TbSymbolBrowserSearch_t draft;
    char                    name[TB_SYMBOL_BROWSER_TEXT + 1];
    char                    path[TB_SYMBOL_BROWSER_TEXT + 1];
    uint64_t                publication;
    uint64_t                begin;
    uint64_t                source;
    uint64_t                pane_identity;
    uint64_t                revision;
    uint64_t                detail_context;
    TbSymbolRecordId_t      detail_record;
    TbSymbolRecordId_t      watch_record;
    TbView_e                watch_target;
    uint64_t               watch_query;
    uint64_t               watch_previous;
    uint64_t               setup_identity;
    uint64_t               setup_revision;
    int                    watch_row;
    bool                   watch_pending;
    bool                   setup_source_pending;
    char                   watch_label[256];
    bool                    query_visible;
    bool                    query_historical;
    bool                    source_visible;
    bool                    source_historical;
    int                     saved_scroll;
    int                     saved_row;
    int                     saved_horizontal;
    bool                    preview;
    bool                    all;
    TbSymbolOutcome_e       query_outcome;
    TbSymbolOutcome_e       detail_outcome;
    TbSymbolOutcome_e       source_outcome;
    TbSymbolOutcome_e       bind_outcome;
} SymbolPane_t;

typedef struct {
    TbSymbolBudget_t      storage;
    TbSymbolHelper_t     *helper;
    TbSymbolArtifacts_t  *artifacts;
    TbSymbolBrowser_t    *browser;
    TbSymbolArtifactIds_t identities;
    SymbolPane_t         *panes[TB_MAX_PANES];
    int                   pane;
    int                   input;
    int                   detail_section;
    size_t                detail_item;
    size_t                detail_byte;
    size_t                artifact_page;
    uint64_t              selected;
    uint64_t              cleanup_grace_ms;
    bool                  offline;
    bool                  closing;
    char                  status[256];
} SymbolFrontend_t;


// one heap-owned application object; field grouping follows subsystem ownership.
// NOLINTNEXTLINE(clang-analyzer-optin.performance.Padding)
typedef struct {
    Page_e     page;
    struct {
        bool        active;
        bool        restore;
        bool        list;
        bool        stack_feedback;
        Page_e      base;
        int         form_scroll;
        Control_t   trigger;
        int         content;
        int         selected;
        int         offset;
        int         count;
        int         drag;
        TbRect_t    rect;
        TbRect_t    card;
        char        title[96];
        PopupItem_t items[128];
    } popup;
    TbDemo_t   demo;
    TbLayout_t layout;
    Form_t     forms[3];
    struct {
        TbSymbolPreparedFact_t *source;
        uint64_t snapshot;
        uint64_t line;
        uint64_t proposed;
        TbSymbolRuntimeContext_t runtime;
        uint64_t pane_identity;
        int pane;
        bool run_to;
        bool hardware;
        bool preparing;
        bool ready;
        char thread[32];
    } native_source;
    TbSetupNative_t *setup_native_review;
    uint64_t         setup_native_draft_revision;
    uint64_t         setup_native_revision;
    uint64_t native_break_selected;
    size_t native_break_page;
    int        console_review_pane;
    size_t     console_review_offset;
    size_t     console_review_location;
    bool       console_review_locations;
    bool       console_review_pending;
    bool       console_review_insert;
    bool       console_review_restore;
    int        session;
    int        focus;
    int        count;
    int        menu;
    int        form_scroll;
    size_t     cursor;
    bool       quit;
    bool       previewed;
    bool       menu_focus;
    bool       menu_actions;
    bool       resizing;
    bool       keyboard_focus;
    bool       synchronized_output;
    bool       redraw_pending;
    WINDOW    *input_window;
    int        row_pane;
    struct {
        uint64_t          identity;
        uint64_t          revision;
        TbView_e          view;
        int               row;
        TbSessionState_e  state;
        TbGdbGeneration_t generation;
    } row_context;
    struct {
        char text[32768];
        int  offset;
    } details;
    struct {
        bool       active;
        TbLayout_t layout;
        int        pane;
        int        content;
        int        fullscreen;
        Control_t  control;
        int        lower;
        int        execution_pane;
        bool       instruction_mode;
    } peek;
    struct {
        TbView_e          view;
        int               source;
        TbView_e          source_view;
        int               row;
        uint64_t          identity;
        TbGdbGeneration_t generation;
        char              text[FIELD_SIZE];
        TbSymbolPreparedFact_t *native;
        uint64_t          native_definition;
        uint64_t          destinations[TB_MAX_PANES];
    } transfer;
    struct {
        bool               active;
        int                from;
        int                to;
        char               thread[32];
        TbGdbGeneration_t  origin;
        uint64_t           started;
        WINDOW            *panes[TB_MAX_PANES];
        TbRect_t           rectangles[TB_MAX_PANES];
        TbView_e           views[TB_MAX_PANES];
        uint64_t           identities[TB_MAX_PANES];
    } frame_display;
    bool             mouse_reading;
    bool             mouse_rejected;
    int              mouse_values[3];
    int              mouse_field;
    int              mouse_digits;
    int              mouse_bytes;
    uint64_t         mouse_deadline;
    int              drag;
    int              resize_divider;
    int              drag_node;
    int              resize_node;
    int              scroll_drag_pane;
    int              scroll_drag_grab;
    bool             scroll_drag_horizontal;
    Control_t        last_control;
    Control_t        viewport_focus;
    bool             viewport_refocus;
    Control_t        controls[MAX_CONTROLS];
    TbRect_t         panes[TB_MAX_PANES];
    int              content_pane; /* -1 navigates controls; a pane ID navigates its content. */
    int              fullscreen_source; /* -1 keeps the ordinary tiled rendering. */
    const char      *colors;
    TbPreferences_t  preferences;
    size_t           theme_draft;
    int              theme_menu;
    int              theme_selected;
    int              theme_offset;
    int              theme_drag_grab;
    TbRect_t         theme_list_rect;
    int              key_draft[TB_BIND_COUNT];
    int              key_selected;
    int              key_capture;
    int              key_scroll;
    int              key_confirm;
    int              key_history[128][TB_BIND_COUNT];
    int              key_history_count;
    int              key_drag_grab;
    bool             vim_draft;
    bool             vim_history[128];
    bool             field_insert;
    bool             field_tracking;
    bool             field_delete_pending;
    Control_t        field_identity;
    Page_e           field_page;
    bool             paste_active;
    bool             paste_target;
    bool             paste_truncated;
    size_t           paste_end;
    Page_e           paste_page;
    Control_t        paste_control;
    char             status[160];
    SymbolFrontend_t symbols;

    TbSession_t     *debugger;
    bool             demo_mode;
    bool             live;
    bool             leave_session;
    bool             exit_after_close;
    bool             follow_log[TB_MAX_PANES];
    wchar_t          input[TB_CODE_PATH];
    bool             instruction_mode;
    int              code_pane;
    int              file_page;
    int              file_rows;
    int                 horizontal[TB_MAX_PANES][TB_VIEW_COUNT];
    int                 body_width[TB_MAX_PANES];
    int                 body_height[TB_MAX_PANES];
    TbScroll_t          horizontal_scroll[TB_MAX_PANES];
    TbAssemblyColumns_t assembly_columns[TB_MAX_PANES];
    CodeAction_e     code_action;
    char             rule_from[FIELD_SIZE * 4];
    uint64_t         source_revision[TB_MAX_PANES];
    uint64_t         assembly_revision[TB_MAX_PANES];
    int              assembly_boundary[TB_MAX_PANES];
    int              assembly_boundary_offset[TB_MAX_PANES];
    int              assembly_boundary_maximum[TB_MAX_PANES];
    struct {
        int      scroll;
        int      row;
        int      horizontal;
        uint64_t stop;
        uint64_t context;
    } source_tabs[TB_MAX_PANES][TB_CODE_TABS];
    bool assembly_tail[TB_MAX_PANES];
    char assembly_previous[TB_MAX_PANES][48];
    int  assembly_scroll_up[TB_MAX_PANES];
    int  execution_pane;
    int  break_pane;
    int  break_action;
    int  memory_pane;
    bool memory_return_workspace;
    int  variable_pane;
    struct {
        bool              open;
        TbFrame_t         frame;
        TbGdbGeneration_t generation;
        char              thread[32];
        int               offset;
        int               list_horizontal;
        bool              stale;
    } frame_details[TB_MAX_PANES];
    bool                  break_hardware;
    bool                  memory_length_input;
    int                   stack_pane;
    int                   stack_page;
    int                   stack_offset;
    int                   register_pane;
    int                   register_offset;
    int                   register_rows;
    bool                  register_confirm;
    int                   stack_input;
    uint64_t              stack_low;
    uint64_t              stack_high;
    uint64_t              stack_declaration_lifetime;
    bool                  stack_upward;
    unsigned              memory_range;
    int                   memory_range_page;
    int                   memory_range_rows;
    int                   memory_range_review;
    RangeAction_e         memory_range_input;
    TbSessionRamReview_t  ram_review;
    int                   ram_offset;
    TbMemoryBackend_t     mmio_review;
    TbCodeImageReview_t   image_review;
    char                  memory_input_error[192];
    wchar_t               memory_input[TB_MAX_PANES][FIELD_SIZE];
    size_t                memory_cursor[TB_MAX_PANES];
    bool                  memory_edit_input;
    bool                  memory_edit_confirm;
    wchar_t               command_input[TB_MAX_PANES][FIELD_SIZE];
    size_t                command_cursor[TB_MAX_PANES];
    int                   command_caret_x;
    int                   command_caret_y;
    char                  break_id[32];
    TbWatchMode_e         watch_mode;
    bool                  watch_address;
    unsigned              watch_width;
    int                   image_review_row;
    TbGdbGeneration_t     watch_context;
    TbProfiles_t         *profiles;
    TbProfile_t          *profile;
    TbOpenOcdPlan_t      *server_plan;
    TbOpenOcdCatalog_t   *catalog;
    bool                  script_refocus;
    int                   script_drag_grab;
    char                  script_filter[FIELD_SIZE];
    int                   script_kind;
    int                   script_offset;
    int                   script_selected;
    int                   review_offset;
    bool                  close_resume;
    bool                  variable_edit_confirm;
    Page_e                profile_return;
    int                   profile_group;
    int                   profile_selected;
    int                   profile_offset;
    int                   profile_text;
    bool                  profile_replacing;
    bool                  recent_pending;
    char                  profile_from[TB_PROFILE_PATH];
    char                  profile_original_name[TB_PROFILE_NAME];
    TbSetupCapture_t     *setup;
    TbProfile_t          *session_profile;
    TbProfile_t          *review_paths;
    char                  review_directory[TB_SETUP_PATH];
    char                  review_stamp[256];
    bool                  review_ready;
    TbProfile_t          *setup_review_connection;
    TbSetup_t            *setup_review;
    char                  setup_profile[TB_PROFILE_NAME];
    char                  launch_directory[TB_SETUP_PATH];
    bool                  setup_skipped;
    int                   setup_information;
    int                   setup_offset;
    TbBreakDefinition_t   import_definition;
    char                  import_backend[32];
    uint64_t              import_revision;
    int                   import_hardware;
    int                   import_ignore;
    TbSetupRestore_t     *restoration;
    TbSetup_t            *restore_definition;
    TbProfile_t          *restore_connection;
    char                  restore_directory[TB_SETUP_PATH];
    char                  restore_saved_directory[TB_SETUP_PATH];
    char                  restore_stamp[256];
    char                  restore_saved_stamp[256];
    bool                  restore_selected;
    bool                  restore_confirmed;
} App_t;

static SymbolPane_t *symbol_pane(App_t *app, int pane);
static bool symbol_preview(const App_t *app, int pane);
static void symbol_choices(App_t *app);
static void draw_symbol_pane(App_t *app, int pane, TbRect_t rect);
static void prepare_symbol_pane(App_t *app, int pane, TbRect_t rect);
static void symbol_action(App_t *app, Control_t control);
static const char *symbol_unavailable(const App_t *app, Control_t control);
static void symbol_input_submit(App_t *app, const char *text);
static bool symbol_service(App_t *app);
static bool field_utf8(const wchar_t *value, char *target, size_t capacity);

static void draw_vim_fields(App_t *app, bool underlay);
static void interaction(App_t *app, Control_t control);
static void transfer_destinations(App_t *app);
static void transfer_action(App_t *app, Control_t control);
static bool content_accelerator(App_t *app, wint_t key, bool special);
static const char *action_unavailable(const App_t *app, Control_t control);
static int action_shortcut(Control_t control);
static const char *variable_edit_label(const App_t *app, int pane);
static void row_choices(App_t *app);
static void row_details(App_t *app, int pane);
static void help_choices(App_t *app);
static bool start_session(App_t *app);
static bool profile_capture(App_t *app);
static bool profile_load(App_t *app, const TbProfile_t *profile);
static void draw_profiles(App_t *app);
static void profile_edit(App_t *app, int operation, const char *initial);
static void profile_activate(App_t *app, Control_t control);
static void draw_server_review(App_t *app);
static void draw_scripts(App_t *app);
static bool prepare_server(App_t *app);
static bool prepare_paths(App_t *app);
static TbScroll_t axis_scroll(int total, int visible, int offset);
static void draw_setup(App_t *app);
static bool setup_capture(App_t *app);
static const TbSetupNative_t *setup_native_entry(App_t *app, uint64_t identity);
// action code and entry index come from separate control fields.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static void setup_activate(App_t *app, int action, int entry);

static bool editing_page(const App_t *app)
{
    return app->page == SCRIPT_FILTER || app->page == SAVE_INPUT || app->page == CODE_INPUT ||
           app->page == CODE_FILES || app->page == BREAK_INPUT || app->page == MEMORY_INPUT ||
           app->page == WATCH_INPUT || app->page == DATA_WATCH_INPUT || app->page == PROFILE_TEXT ||
           app->page == MEMORY_RANGE_INPUT || app->page == STACK_INPUT || app->page == VARIABLE_EDIT ||
           app->page == REGISTER_EDIT || app->page == SYMBOL_INPUT;
}


/* Signal handler communicates only through this flag; cleanup runs normally. */
static volatile sig_atomic_t interrupted;

static const char *const session_names[] = {
    "Linux application",
    "Embedded target - OpenOCD",
    "Connect to GDB server"
};

static void handle_signal(int number)
{
    interrupted = number;
}


static void status(App_t *app, const char *message)
{
    (void)snprintf(app->status, sizeof(app->status), "%.*s", (int)sizeof(app->status) - 1, message);
}


/* Connection setup and persistent preferences remain independent workflows. */
static bool contextual_page(Page_e current)
{
    return current == RESET_CONFIRM || current == SAVE_INPUT || current == CLOSE_CONFIRM ||
           (current >= CODE_MENU && current <= DATA_WATCH_INPUT) ||
           (current >= MEMORY_RANGES && current <= NATIVE_BREAK_MENU);
}


static bool dropdown_page(Page_e current)
{
    return current == CODE_MENU || current == MEMORY_MENU || current == VARIABLE_MENU ||
           current == BREAK_MENU || current == STACK_MENU || current == STACK_NAMES_PAGE ||
           current == STACK_POINTS_PAGE || current == ROW_MENU || current == HELP_MENU ||
           current == TRANSFER_REVIEW || current == SYMBOL_MENU || current == SYMBOL_ARTIFACTS ||
           current == SYMBOL_DETAILS || current == NATIVE_BREAK_MENU;
}


static void page(App_t *app, Page_e next)
{
    if (app->page == NATIVE_SOURCE_REVIEW && next != NATIVE_SOURCE_REVIEW) {
        tb_symbol_prepared_release(app->native_source.source);
        app->native_source.source = NULL;
    }
    if (app->page == CONSOLE_REVIEW && next != CONSOLE_REVIEW && app->debugger) {
        tb_session_console_cancel(app->debugger);
        app->console_review_pending = false;
        app->console_review_restore = true;
    }
    if (app->page == TRANSFER_REVIEW && next != TRANSFER_REVIEW) {
        tb_symbol_prepared_release(app->transfer.native);
        app->transfer.native = NULL;
    }
    memset(app->assembly_boundary, 0, sizeof(app->assembly_boundary));
    if (app->page == REGISTER_EDIT && next != REGISTER_EDIT && app->debugger) {
        TbRegisters_t *registers = tb_session_registers(app->debugger);
        TbRegisterEditState_e state = tb_registers_edit(registers)->state;
        if (state == TB_REGISTER_EDIT_PROBING || state == TB_REGISTER_EDIT_READY ||
            state == TB_REGISTER_EDIT_CHECKING || state == TB_REGISTER_EDIT_FAILED) {
            tb_registers_edit_cancel(registers);
        }
    }

    if (next == REVIEW) {
        if (app->page == CONFIGURE) {
            app->popup.trigger = app->controls[app->focus];
            app->popup.form_scroll = app->form_scroll;
        } else if (!app->popup.active || app->popup.base != CONFIGURE) {
            app->popup.trigger = (Control_t) {
                .kind = SUBMIT
            };
            app->popup.form_scroll = 0;
        }
        app->popup.base = CONFIGURE;
        app->popup.active = true;
    } else if (app->page == WORKSPACE && contextual_page(next)) {
        app->popup.base = WORKSPACE;
        app->popup.active = true;
    }
    bool restore_form = next == CONFIGURE && app->popup.active && app->popup.base == CONFIGURE;
    if (next == app->popup.base && app->popup.active)
        app->popup.restore = true;
    if (!contextual_page(next) && next != REVIEW)
        app->popup.active = false;
    app->popup.title[0] = 0;
    app->popup.list     = false;
    app->popup.selected = 0;
    app->popup.offset   = 0;
    app->popup.drag     = -1;

    app->status[0]            = 0;
    app->key_drag_grab        = app->script_drag_grab = -1;
    app->field_tracking       = app->field_insert = false;
    app->field_delete_pending = false;

    app->theme_menu   = 0;
    app->page         = next;
    app->count        = 0;
    app->content_pane = -1;
    if (next == LAUNCHER)
        app->fullscreen_source = -1;

    app->focus            = 0;
    app->cursor           = 0;
    app->form_scroll      = restore_form ? app->popup.form_scroll : 0;
    app->menu             = -1;
    app->drag             = -1;
    app->scroll_drag_pane = -1;
    app->resizing         = false;
}


/* Operation results may accompany their destination; navigation drops old notices. */
static void page_result(App_t *app, Page_e next)
{
    char message[sizeof(app->status)];

    memcpy(message, app->status, sizeof(message));
    page(app, next);
    status(app, message);
}


static const char *operation_message(const App_t *app)
{
    if (app->live && app->popup.stack_feedback) {
        const TbStackView_t *view = tb_stack_view(tb_session_stack(app->debugger), app->stack_pane);
        if (view) {
            if (*view->annotation_error)
                return view->annotation_error;
            if (*view->message)
                return view->message;
        }
    }
    return app->status;
}


static const char *footer_message(const App_t *app)
{
    if (*operation_message(app))
        return operation_message(app);

    switch (app->page) {
    case LAUNCHER:
        return app->demo_mode ? "DEMO only. No debugger connected; Config saves personal preferences."
                              : "Choose native launch/attach, an OpenOCD setup or an existing GDB server.";
    case CONFIG_MENU:
        return app->demo_mode ? "Choose personal theme and keyboard preferences."
                              : "Choose personal preferences or saved connection profiles.";
    case THEMES:
        return "Preview a theme and variant. Only Save keeps your selection.";
    case CONFIGURE:
        return "Edit this session's settings, then review the configuration.";
    case REVIEW:
        return app->demo_mode ? "Review the simulated session settings. No debugger will be started."
                              : "Review the session settings before starting; Back returns to editing.";
    case PROFILE_LIST:
        return "Open a saved connection profile or configure a new session.";
    case PROFILE_OPTIONS:
    case PROFILE_ITEMS:
        return "Edit connection profile settings. Save profile persists changes.";
    case PROFILE_TEXT:
        return app->profile_text == 6
                   ? "Name a copy of the saved profile and setup. Unsaved edits are excluded."
               : app->profile_text == 0 ? "Name this connection profile. Apply saves the profile."
                                        : "Edit this profile field; Apply updates the draft.";
    case PROFILE_CONFIRM:
        return "Confirm this profile change or Cancel to keep the existing profile.";
    case SETUP_MENU:
        return "Save definitions for the associated profile. Values and permissions are excluded.";
    case SETUP_SAVE:
        return "Review the setup and connection differences. Save setup leaves the connection "
               "profile unchanged.";
    case SETUP_INFO:
        return "Setup definitions and restoration information.";
    case SCRIPT_LIST:
        return "Choose an installed OpenOCD script; browsing does not execute scripts.";
    case SCRIPT_FILTER:
        return "Filter installed OpenOCD scripts by filename or path.";
    case CODE_MENU:
        return "Choose a code navigation action; browsing does not change execution.";
    case SOURCE_SETTINGS:
        return "Manage source directories and build-to-local path mappings.";
    case CODE_FILES:
        return "Choose a GDB-known source file to open in a Source tab.";
    case CODE_INPUT:
        return "Enter the requested code location or source setting. Esc cancels.";
    case BREAK_MENU:
        return "Manage breakpoints and hardware data watchpoints.";
    case BREAK_INPUT:
        return "Enter the breakpoint setting for GDB to validate.";
    case STACK_MENU:
    case STACK_NAMES_PAGE:
    case STACK_POINTS_PAGE:
        return "Stack actions: navigation is read-free; queries and byte reads are explicit.";
    case STACK_DETAILS:
        return "Complete selected-row fields and provenance. This page never reads the target.";
    case STACK_INPUT:
        return "Enter literal Stack settings; applying them does not read bytes.";
    case STACK_BOUNDS:
        return "Declarations are session-only and grant no read permission or verified ownership.";
    case STACK_GUARD_PAGE:
        return "Review the session-wide no-call setting change before confirming.";
    case MEMORY_MENU:
        return "Configure Memory inspection; reads are explicit and bounded.";
    case MEMORY_INPUT:
        return "Enter the requested Memory address or byte count. Esc cancels.";
    case MEMORY_RANGES:
    case MEMORY_RANGE:
        return "Temporary permissions belong to this Memory view. Managing them never reads hardware.";
    case MEMORY_CONSENT:
        return "Review the bounds and risks before authorizing. Consent is not proof of safety.";
    case MMIO_SETUP:
        return "Confirm only if every documented setup detail matches. This is your assertion, not "
               "automatic verification.";
    case IMAGE_REVIEW:
        return "Review the configured ELF and runtime addresses. Confirmation is not byte "
               "verification or permission to read memory.";
    case MEMORY_RANGE_INPUT:
        return "Edit this temporary range; applying an edit revokes its permission. No read is performed.";
    case VARIABLE_MENU:
        return "Choose an explicit variable inspection action.";
    case REGISTER_EDIT:
        return "CPU register bits | Review / Apply | Verify explicitly | Escape closes without retry.";
    case VARIABLE_EDIT:
        return app->variable_edit_confirm
                   ? "Review the variable edit, then Apply or Cancel."
                   : "Enter a new integer or boolean value. Enter reviews the edit; Escape cancels.";
    case WATCH_INPUT:
        return "Add a watch expression; adding does not read memory.";
    case DATA_WATCH_INPUT:
        return "Configure a hardware data watchpoint before creating it.";
    case SAVE_INPUT:
        return "Choose a new destination for the retained session log.";
    case RESET_CONFIRM:
        return "Confirm Reset or Cancel to leave execution unchanged.";
    case CLOSE_CONFIRM:
        return "Review the disconnect policy before closing the session.";
    default:
        return "";
    }
}


static void draw_footer_spaced(const char *message, const char *hints, TbStyle_e message_style,
                               TbStyle_e hint_style, bool padding)
{
    int  width         = COLS - 2;
    int  message_width = (int)strlen(message);
    int  hint_width    = (int)strlen(hints);
    bool single        = message_width + hint_width + 3 <= width;
    int  message_y     = padding || !single ? LINES - 2 : LINES - 1;
    int  hint_x        = hint_width < width ? COLS - 1 - hint_width : 1;

    tb_fill((TbRect_t) {
        0,
        LINES - 2,
        COLS,
        2
    }, TB_WORKSPACE);
    tb_text(message_y, 1, width, message_style, 0, message);
    tb_text(single && padding ? LINES - 2 : LINES - 1, hint_x, width, hint_style, 0, hints);
}


static void draw_footer(const char *message, const char *hints, TbStyle_e message_style, TbStyle_e hint_style)
{
    draw_footer_spaced(message, hints, message_style, hint_style, false);
}


static void workspace_message(const App_t *app, char text[256])
{
    if (app->live) {
        char target[32] = "not started";
        if (tb_session_target_pid(app->debugger) > 0)
            (void)snprintf(target, sizeof(target), "%ld", (long)tb_session_target_pid(app->debugger));
        if (app->session) {
            (void)snprintf(target, sizeof(target), "%.31s",
                           tb_session_capabilities(app->debugger)->target_id);
        }
        (void)snprintf(text, 256,
                       app->session ? "LIVE | %s | target %s | %.159s" : "LIVE | %s | PID %s | %.159s",
                       tb_session_state_name(app->debugger), target, operation_message(app));
    } else if (app->symbols.offline) {
        (void)snprintf(text, 256, "OFFLINE | retained metadata and inert intent | %.159s",
                       operation_message(app));
    } else {
        (void)snprintf(text, 256, "DEMO | %s | PC 0x%08X | %.16s | %.159s",
                       app->demo.running ? "Running / stale" : "Paused",
                       0x0800042aU + (unsigned)app->demo.step * 2U, app->colors, operation_message(app));
    }
}


static int form_card_width(void)
{
    return COLS - 4 < 84 ? COLS - 4 : 84;
}


static int review_card_width(void)
{
    /* Reserve visible configuration labels on both sides of the review. */
    return form_card_width() - 16;
}


static TbRect_t menu_card(App_t *app, int width, int height)
{
    if (app->popup.active && app->popup.base == CONFIGURE) {
        int review_width = review_card_width();
        if (width > review_width)
            width = review_width;
    }

    if (width > COLS - 4)
        width = COLS - 4;
    if (height > LINES - 7)
        height = LINES - 7;

    TbRect_t card = {
        (COLS - width) / 2,
        4 + (LINES - 7 - height) / 2,
        width,
        height
    };

    if (app->popup.active) {
        card.y = (LINES - height - 3) / 2 + 2;
        app->popup.card = (TbRect_t) {
            .x = card.x - 1,
            .y = card.y - 2,
            .w = card.w + 2,
            .h = card.h + 3
        };
        tb_fill(app->popup.card, TB_PANEL);
    }
    tb_fill(card, TB_PANEL);

    return card;
}


static int paragraph_chunk(const char *text, int width)
{
    if (width < 1)
        return *text ? 1 : 0;

    int count = 0;
    while (count < width && text[count] && text[count] != '\n')
        ++count;
    if (text[count] == '\n')
        return count ? count : 1;
    if (!text[count])
        return count;

    int boundary = count;
    while (boundary > 0 && text[boundary] != ' ')
        --boundary;

    return boundary ? boundary : count;
}


static int paragraph_rows(const char *text, int width)
{
    int rows = 0;
    while (*text) {
        text += paragraph_chunk(text, width);
        while (*text == ' ' || *text == '\n')
            ++text;
        ++rows;
    }

    return rows;
}


/* Cached frame metadata only. Hard wrapping preserves long paths completely. */
static int frame_detail_lines(const App_t *app, int pane, TbRect_t area, int first)
{
    int              width  = area.w;
    const TbFrame_t *f      = &app->frame_details[pane].frame;
    char             raw[25000];
    char             text[40000];
    char             line_number[32];
    char             path[16384];
    const char      *source = *f->path ? f->path : *f->file ? f->file : "unavailable";

    tb_code_safe(path, sizeof(path), source, strlen(source));
    if (f->line > 0) {
        (void)snprintf(line_number, sizeof(line_number), "%d", f->line);
    } else {
        (void)snprintf(line_number, sizeof(line_number), "unavailable");
    }

    const TbContextSnapshot_t *c     = tb_context_snapshot(tb_session_context(app->debugger));
    TbGdbGeneration_t          saved = app->frame_details[pane].generation;
    bool                      stale = app->frame_details[pane].stale || c->stale || !c->ready ||
                                      c->generation.session != saved.session ||
                                      c->generation.stop != saved.stop ||
                                      c->generation.context != saved.context;

    (void)snprintf(raw, sizeof(raw),
                   "%s cached frame details\nThread: %s\nFrame: #%d\nFunction: %s\nArguments (%s): %s\n"
                   "Full source path: %s\nLine: %s\nCode address: %s\nObject: %s\nArchitecture: %s\n"
                   "Session: %llu; stop: %llu; context: %llu\n"
                   "Read-only snapshot; no queries on open. Esc returns to frames.",
                   stale ? "STALE" : "LIVE", app->frame_details[pane].thread, f->level,
                   *f->function ? f->function : "unavailable",
                   f->arguments_read ? "explicitly read" : "names only",
                   *f->arguments ? f->arguments : "unavailable", path, line_number,
                   *f->address ? f->address : "unavailable", *f->from ? f->from : "unavailable",
                   *f->architecture ? f->architecture : "unavailable", (unsigned long long)saved.session,
                   (unsigned long long)saved.stop, (unsigned long long)saved.context);

    /* Escape each field's bytes, retaining our own line separators. */
    int row = 0;
    if (width < 1)
        return 0;

    for (const char *line = raw; *line;) {
        size_t length = strcspn(line, "\n");
        tb_code_safe(text, sizeof(text), line, length);
        size_t total = strlen(text);
        for (size_t at = 0; at < total || (!at && !total);) {
            size_t    end   = at;
            int       cells = 0;
            mbstate_t state = {0};
            while (end < total) {
                wchar_t character;
                size_t  bytes = mbrtowc(&character, text + end, total - end, &state);
                if (!bytes || bytes == (size_t)-1 || bytes == (size_t)-2) {
                    bytes     = 1;
                    character = L'?';
                    memset(&state, 0, sizeof(state));
                }
                int columns = wcwidth(character);
                if (columns < 0)
                    columns = 1;
                if (cells + columns > width)
                    break;

                cells += columns;
                end   += bytes;
            }
            if (row >= first && row < first + area.h) {
                char part[40000];
                (void)snprintf(part, sizeof(part), "%.*s", (int)(end - at), text + at);
                tb_text(area.y + row - first, area.x, width, TB_PANEL, 0, part);
            }
            ++row;
            if (end == at)
                break;

            at = end;
        }
        line += length;
        if (*line == '\n')
            ++line;
    }

    return row;
}


static void menu_paragraph(TbRect_t card, int row, int lines, const char *text, TbStyle_e style)
{
    int width = card.w - 4;
    for (int line = 0; *text && line < lines && row + line < card.h; ++line) {
        int  count = paragraph_chunk(text, width);
        char part[512];
        (void)snprintf(part, sizeof(part), "%.*s", count, text);
        tb_text(card.y + row + line, card.x + 2, width, style, 0, part);
        text += count;
        while (*text == ' ' || *text == '\n')
            ++text;
    }
}


static int add_control(App_t *app, TbRect_t rect, ControlKind_e kind, int value, int pane)
{
    if (app->count >= MAX_CONTROLS)
        return -1;

    int index = app->count++;

    if (app->viewport_refocus && app->viewport_focus.kind == kind &&
        app->viewport_focus.value == value && app->viewport_focus.pane == pane)
        app->focus = index;

    app->controls[index] = (Control_t) {
        rect,
        kind,
        value,
        pane
    };

    return index;
}


static void button(App_t *app, int y, int x, int width, const char *label, ControlKind_e kind, int value,
                   int pane)
{
    int index = add_control(app, (TbRect_t) {
        x,
        y,
        width,
        1
    }, kind, value, pane);
    if (index < 0)
        return;

    tb_fill((TbRect_t) {
        x,
        y,
        width,
        1
    }, index == app->focus ? TB_SELECTED : TB_SURFACE);

    /* Action labels have centered padding; full-row choices stay left aligned. */
    bool choice = dropdown_page(app->page) || kind == SHOW_VIEW || kind == PANE_ACTION ||
                  kind == MENU_SECTION;
    if (!choice && (label[0] == '[' || label[0] == ' ')) {
        while (*label == ' ')
            ++label;
        int length = (int)strlen(label);
        while (length > 0 && label[length - 1] == ' ')
            --length;
        int padding = width > length ? (width - length) / 2 : 0;

        x     += padding;
        width  = length < width ? length : width;
    }
    bool unavailable = action_unavailable(app, app->controls[index]) != NULL;
    tb_text(y, x, width, index == app->focus ? TB_SELECTED : TB_SURFACE,
            (index == app->focus ? A_UNDERLINE | A_BOLD : 0U) | (unavailable ? A_DIM : 0U), label);
}


static int fields(const App_t *app, Field_t list[FORM_FIELDS])
{
    int           n    = 0;
    const Form_t *form = &app->forms[app->session];
    if (app->session == 0) {
        list[n++] = (Field_t) {
            "Mode",
            0,
            true
        };

        list[n++] = (Field_t) {
            form->alternate ? (app->demo_mode ? "PID (preview only)" : "PID") : "Executable / ELF",
            form->alternate && !app->demo_mode ? 6 : 1,
            false
        };
        if (!form->alternate) {
            list[n++] = (Field_t) {
                app->demo_mode ? "Arguments (preview)" : "Arguments (quoted)",
                2,
                false
            };

            list[n++] = (Field_t) {
                "Working directory",
                3,
                false
            };

            if (!app->demo_mode) {
                list[n++] = (Field_t) {
                    "Environment (NAME=value)",
                    7,
                    false
                };
            }
        }
        if (form->alternate && !app->demo_mode) {
            list[n++] = (Field_t) {
                "Symbols ELF (optional)",
                4,
                false
            };
        }
        list[n++] = (Field_t) {
            "GDB binary",
            5,
            false
        };
    } else if (app->session == 1) {
        list[n++] = (Field_t) {
            "OpenOCD setup",
            0,
            true
        };

        if (form->alternate) {
            list[n++] = (Field_t) {
                "Adapter script",
                2,
                false
            };

            list[n++] = (Field_t) {
                "Target script",
                3,
                false
            };
        } else {
            list[n++] = (Field_t) {
                app->demo_mode ? "Board script (sample)" : "Board script",
                1,
                false
            };
        }
        list[n++] = (Field_t) {
            "Symbols (ELF)",
            4,
            false
        };

        list[n++] = (Field_t) {
            "GDB binary",
            5,
            false
        };

        list[n++] = (Field_t) {
            "GDB endpoint",
            6,
            false
        };

        list[n++] = (Field_t) {
            "OpenOCD binary",
            7,
            false
        };

        list[n++] = (Field_t) {
            "Start OpenOCD",
            8,
            true
        };
    } else {
        list[n++] = (Field_t) {
            "Mode",
            3,
            true
        };

        list[n++] = (Field_t) {
            "GDB endpoint",
            0,
            false
        };

        list[n++] = (Field_t) {
            "Symbols (ELF)",
            1,
            false
        };

        list[n++] = (Field_t) {
            "GDB binary",
            2,
            false
        };
    }

    return n;
}


static const wchar_t *field_value(const App_t *app, Field_t field)
{

    const Form_t *form = &app->forms[app->session];
    if (!field.toggle)
        return form->values[field.index];

    if (app->session == 0)
        return form->alternate ? L"< Attach to PID >" : L"< Launch executable >";

    if (field.index == 8) {
        return form->start_server
                   ? (app->demo_mode ? L"< Yes - preview only >" : L"< Yes - managed process >")
                   : L"< No - existing server >";
    }
    if (app->session == 2 && field.index == 3)
        return L"< Connect to existing server >";

    return form->alternate ? L"< Adapter + target (advanced) >" : L"< Board script >";
}


static void wide_text(int y, int x, int width, const wchar_t *text, size_t start, bool selected)
{
    if (y < 0 || y >= LINES || x < 0 || x >= COLS || width < 1)
        return;

    int available = COLS - x - 1;
    if (width > available)
        width = available;

    tb_style(selected ? TB_SELECTED : TB_SURFACE, selected ? A_UNDERLINE : 0);
    (void)move(y, x);
    int used = 0;
    for (size_t i = start; text[i] != L'\0'; ++i) {
        int cells = wcwidth(text[i]);
        if (cells < 1)
            cells = 1;
        if (used + cells > width)
            break;

        wchar_t character[2] = {text[i], L'\0'};
        (void)addnwstr(character, 1);
        used += cells;
    }
}


/* The control, fill, placeholder and caret use exactly the same field rectangle. */
static void inline_field(App_t *app, TbRect_t rect, ControlKind_e kind, int pane,
                         const wchar_t *value, size_t cursor, const char *placeholder)
{
    int  control = add_control(app, rect, kind, 0, pane);
    bool focused = control >= 0 && control == app->focus;
    tb_fill(rect, focused ? TB_SELECTED : TB_SURFACE);

    size_t start = 0;
    int    cells = 0;
    for (size_t at = cursor; at > 0; --at) {
        int width = wcwidth(value[at - 1]);
        cells += width > 0 ? width : 1;
        if (cells >= rect.w) {
            start = at;
            break;
        }
    }
    if (*value) {
        wide_text(rect.y, rect.x, rect.w, value, start, focused);
    } else {
        TbStyle_e style = focused ? TB_SELECTED : TB_SURFACE;
        tb_text(rect.y, rect.x, rect.w, style, A_DIM, placeholder);
    }

    if (focused) {
        int x = rect.x;
        for (size_t at = start; at < cursor; ++at) {
            int width = wcwidth(value[at]);
            x += width > 0 ? width : 1;
        }
        app->command_caret_y = rect.y;
        app->command_caret_x = x;
    }
}


static void draw_header(App_t *app, const char *subtitle)
{
    if (app->popup.active) {
        (void)snprintf(app->popup.title, sizeof(app->popup.title), "%s", subtitle);
        return;
    }

    char text[160];

    tb_fill((TbRect_t) {
        0,
        0,
        COLS,
        1
    }, TB_CHROME);
    tb_text(0, 1, 12, TB_BRAND, A_BOLD, "THE BUGGER");

    (void)snprintf(text, sizeof(text), "v%s  |  %s", THE_BUGGER_VERSION, subtitle);
    tb_text(0, 14, COLS - 14, TB_CHROME, 0, text);

    tb_fill((TbRect_t) {
        0,
        2,
        COLS,
        1
    }, TB_NOTICE);
    tb_text(2, 2, COLS - 4, TB_NOTICE, A_BOLD,
            app->live ? (app->session == 1   ? "LIVE OPENOCD | Console / Call Stack / Threads"
                         : app->session == 2 ? "LIVE REMOTE | Console / Call Stack / Threads"
                                             : "LIVE NATIVE | Console / Call Stack / Threads")
            : !app->demo_mode && app->session == 1
                ? "OpenOCD | reviewed configuration; no automatic programming or reset"
            : !app->demo_mode && app->session == 2
                ? "Remote GDB server | existing endpoint; no server ownership"
            : app->demo_mode || app->session != 0 ? "DEMO / VISUAL REFERENCE - no debugger connected"
                                                  : "Native Linux | launch or attach through GDB");

    draw_footer(footer_message(app),
                "Tab / arrows / Enter | Esc back (outside text fields) | Ctrl+Q quit app", TB_STATUS_TEXT,
                TB_HINT_TEXT);
}


static void draw_launcher(App_t *app)
{
    bool compact = LINES < 28;
    int  width   = COLS > 108 ? 100 : COLS - 8;
    int  left    = (COLS - width) / 2;
    int  height  = compact ? 15 : 23;
    int  top     = (LINES - 2 - height) / 2;

    tb_fill((TbRect_t) {
        left,
        top,
        width,
        height
    }, TB_PANEL);

    int title = top + (compact ? 0 : 1);
    tb_text(title, left + 2, width - 16, TB_PINK, A_BOLD, "THE BUGGER");

    char version[32];
    (void)snprintf(version, sizeof(version), "v%s", THE_BUGGER_VERSION);
    tb_text(title, left + width - 2 - (int)strlen(version), (int)strlen(version), TB_MUTED, 0, version);
    tb_style(TB_BORDER, 0);
    (void)mvhline(top + (compact ? 2 : 3), left + 2, ACS_HLINE, width - 4);
    tb_text(top + (compact ? 3 : 5), left + 2, width - 4, TB_PANEL, A_BOLD, "Start a debugging session");

    const char *const descriptions[] = {
        "Launch or attach to a native process",
        "Choose a board or configure adapter + target",
        "Use an existing remote debugging endpoint"
    };
    const char *const icons[]   = {">_", "[]", "<>"};
    const TbStyle_e   accents[] = {TB_GREEN, TB_CYAN, TB_ORANGE};

    for (int i = 0; i < 3; ++i) {
        int stride = compact ? 2 : 3;
        int y      = top + (compact ? 5 : 7) + i * stride;
        int control = add_control(app, (TbRect_t) {
            left + 1,
            y,
            width - 2,
            stride
        }, CHOOSE_SESSION, i, 0);
        bool      selected = control == app->focus;
        TbStyle_e surface  = selected ? TB_SELECTED : TB_PANEL;

        tb_fill((TbRect_t) {
            left + 1,
            y,
            width - 2,
            stride
        }, surface);
        tb_text(y, left + 1, 1, surface, A_BOLD, selected ? ">" : " ");
        tb_text(y, left + 3, 2, selected ? tb_selected_style(accents[i]) : accents[i], A_BOLD, icons[i]);
        tb_text(y, left + 7, width - 12, surface, selected ? A_BOLD : 0, session_names[i]);
        tb_text(y + 1, left + 7, width - 12, selected ? tb_selected_style(TB_MUTED) : TB_MUTED, 0,
                descriptions[i]);
        tb_text(y, left + width - 4, 1, selected ? tb_selected_style(TB_GREEN) : TB_MUTED, 0, ">");
    }

    int rule = top + (compact ? 11 : 17);
    tb_style(TB_BORDER, 0);
    (void)mvhline(rule, left + 2, ACS_HLINE, width - 4);

    const char *recent = app->profiles ? tb_profiles_recent(app->profiles, 0) : NULL;
    if (!app->demo_mode && recent) {
        char label[128];
        (void)snprintf(label, sizeof(label), "Recent: %s", recent);
        button(app, rule + 1, left + 2, width - 4, label, PROFILE_PICK, -1, 0);
    } else {
        tb_text(rule + 1, left + 2, width - 4, TB_MUTED, 0,
                app->demo_mode ? "Recent sessions: none saved in this preview."
                    : "Recent sessions: none yet. Save a named profile to retain its setup.");
    }

    tb_text(rule + 2, left + 2, width - 4, TB_MUTED, 0,
            app->demo_mode ? "DEMO / VISUAL REFERENCE - no debugger connected"
                : "Native Linux | Server flows remain previews");

    int actions = top + height - 1;
    button(app, actions, left + 2, 12, "[ Config ]", CONFIG_OPEN, 0, 0);
    button(app, rule + 2, left + width - 23, 21, "[ Offline artifacts ]", SYMBOL_ACTION, 0, 0);
    if (app->previewed)
        button(app, actions, left + 15, width - 28, "[ Return to preview ]", BACK, 0, 0);

    button(app, actions, left + width - 12, 10, "[ Quit ]", QUIT, 0, 0);
    draw_footer(footer_message(app), "Tab / arrows / Enter or click | Ctrl+Q quit app", TB_STATUS_TEXT,
                TB_HINT_TEXT);
}


/* Global presentation preferences never participate in debugger/session state. */
static void apply_theme(App_t *app, size_t palette)
{
    (void)tb_theme_select(palette);
    app->colors = tb_theme_init();
    (void)clearok(stdscr, TRUE);
}


static size_t theme_family(size_t palette)
{
    const TbPalette_t *selected = tb_theme_palette(palette);
    for (size_t i = 0; i < tb_theme_family_count(); ++i) {
        if (strcmp(selected->family, tb_theme_family(i)) == 0)
            return i;
    }

    return 0;
}


static void theme_cycle(App_t *app, bool family, int direction)
{
    size_t current = app->theme_draft;
    if (family) {
        size_t next =
            (theme_family(current) + tb_theme_family_count() +
             (direction < 0 ? tb_theme_family_count() - 1 : 1)) % tb_theme_family_count();
        const char *name = tb_theme_family(next);

        for (size_t i = 0; i < tb_theme_count(); ++i) {
            if (strcmp(tb_theme_palette(i)->family, name) == 0) {
                app->theme_draft = i;
                break;
            }
        }

        if (strcmp(name, "catppuccin") == 0)
            app->theme_draft = tb_theme_find(name, "macchiato");
    } else {
        const char *name = tb_theme_palette(current)->family;
        for (size_t step = 1; step <= tb_theme_count(); ++step) {
            size_t i = (current + (direction < 0 ? tb_theme_count() - step : step)) % tb_theme_count();
            if (strcmp(tb_theme_palette(i)->family, name) == 0) {
                app->theme_draft = i;
                break;
            }
        }
    }
}


static int theme_choices(const App_t *app, size_t choices[64])
{
    int         count  = 0;
    const char *family = tb_theme_palette(app->theme_draft)->family;
    if (app->theme_menu == 1) {
        for (size_t f = 0; f < tb_theme_family_count() && count < 64; ++f) {
            for (size_t i = 0; i < tb_theme_count(); ++i) {
                if (strcmp(tb_theme_palette(i)->family, tb_theme_family(f)) == 0) {
                    choices[count++] = i;
                    break;
                }
            }
        }

        return count;
    }

    for (size_t i = 0; i < tb_theme_count() && count < 64; ++i) {
        const TbPalette_t *palette = tb_theme_palette(i);
        if (strcmp(palette->family, family) != 0)
            continue;

        choices[count++] = i;
    }

    return count;
}


static void theme_list_close(App_t *app, bool choose)
{
    size_t choices[64];
    int    count = theme_choices(app, choices);
    if (choose && app->theme_selected >= 0 && app->theme_selected < count) {
        size_t selected = choices[app->theme_selected];
        if (app->theme_menu == 2 || strcmp(tb_theme_palette(selected)->family,
                                          tb_theme_palette(app->theme_draft)->family) != 0) {
            app->theme_draft = selected;
            if (app->theme_menu == 1 &&
                strcmp(tb_theme_palette(selected)->family, "catppuccin") == 0)
                app->theme_draft = tb_theme_find("catppuccin", "macchiato");
        }
    }

    app->focus      = app->theme_menu - 1;
    app->theme_menu = 0;
    app->count      = 0;
}


static TbRect_t theme_dropdown_rect(const App_t *app, int count)
{
    int    width      = 24;
    TbRect_t trigger = app->popup.trigger.rect;
    for (int i = 0; i < app->count; ++i) {
        if (app->controls[i].kind == THEME_ACTION && app->controls[i].value == app->theme_menu) {
            trigger = app->controls[i].rect;
            trigger.x += 12;
            trigger.w -= 12;
            break;
        }
    }
    size_t choices[64];

    (void)theme_choices(app, choices);
    for (int i = 0; i < count; ++i) {
        size_t      index  = choices[i];
        const char *label  = app->theme_menu == 1 ? tb_theme_name(theme_family(index))
                                                 : tb_theme_palette(index)->variant;
        int         needed = (int)strlen(label) + 4;
        if (needed > width)
            width = needed;
    }

    TbRect_t bounds = {
        .x = 1,
        .y = 1,
        .w = COLS - 2,
        .h = LINES - 3
    };
    return tb_dropdown_rect(trigger, bounds, width, count);
}


static void theme_list_open(App_t *app, int menu)
{
    if (app->focus >= 0 && app->focus < app->count) {
        app->popup.trigger = app->controls[app->focus];
        app->popup.trigger.rect.x += 12;
        app->popup.trigger.rect.w -= 12;
    }
    app->theme_menu      = menu;
    app->theme_selected  = 0;
    app->theme_offset    = 0;
    app->theme_drag_grab = -1;

    size_t choices[64];
    int    count = theme_choices(app, choices);
    for (int i = 0; i < count; ++i) {
        if ((menu == 1 && strcmp(tb_theme_palette(choices[i])->family,
                                tb_theme_palette(app->theme_draft)->family) == 0) ||
            (menu == 2 && choices[i] == app->theme_draft))
            app->theme_selected = i;
    }

    int visible = theme_dropdown_rect(app, count).h - 2;
    if (app->theme_selected >= visible)
        app->theme_offset = app->theme_selected - visible + 1;
}


static void draw_theme_list(App_t *app)
{
    size_t     choices[64];
    int        count   = theme_choices(app, choices);
    TbRect_t   card    = theme_dropdown_rect(app, count);
    int        visible = card.h - 2;

    /* Geometry changes reveal the retained choice; ordinary scrolling stays independent. */
    if (card.x != app->theme_list_rect.x || card.y != app->theme_list_rect.y ||
        card.w != app->theme_list_rect.w || card.h != app->theme_list_rect.h) {
        if (app->theme_selected < app->theme_offset)
            app->theme_offset = app->theme_selected;
        if (app->theme_selected >= app->theme_offset + visible)
            app->theme_offset = app->theme_selected - visible + 1;
    }

    TbScroll_t bar = axis_scroll(count, visible, app->theme_offset);
    app->theme_offset    = bar.offset;
    app->theme_list_rect = card;
    app->count          = 0;
    app->focus          = app->theme_selected - app->theme_offset;

    tb_fill(card, TB_PANEL);
    tb_border(card, TB_BORDER, false);
    tb_text(card.y, card.x + 2, card.w - 4, TB_PINK, A_BOLD,
            app->theme_menu == 1 ? "Choose theme" : "Choose variant");
    for (int row = 0; row < visible; ++row) {
        size_t      index = choices[app->theme_offset + row];
        const char *label = app->theme_menu == 1 ? tb_theme_name(theme_family(index))
                                                : tb_theme_palette(index)->variant;
        button(app, card.y + 1 + row, card.x + 1, card.w - 3, label,
               THEME_PICK, app->theme_offset + row, 0);
    }

    if (bar.maximum > 0) {
        TbRect_t track = tb_scrollbar_track(card, false);
        tb_render_scrollbar(track, bar, false);
        (void)add_control(app, track, THEME_SCROLLBAR, 0, 0);
    }

    if (app->focus < 0 || app->focus >= visible)
        app->focus = add_control(app, (TbRect_t) {0}, THEME_PICK, app->theme_selected, 0);
}


static void draw_config(App_t *app)
{
    bool themes = app->page == THEMES;
    int  width  = COLS > 80 ? 72 : COLS - 8;
    int  height = 14;
    int  left   = (COLS - width) / 2;
    int  top    = (LINES - 2 - height) / 2;

    tb_fill((TbRect_t) {
        left,
        top,
        width,
        height
    }, TB_PANEL);
    tb_text(top + 1, left + 2, width - 4, TB_PINK, A_BOLD, themes ? "Themes" : "Configuration");
    tb_style(TB_BORDER, 0);
    (void)mvhline(top + 3, left + 2, ACS_HLINE, width - 4);
    if (themes) {
        char label[128];
        (void)snprintf(label, sizeof(label), "Theme       < %s >",
                       tb_theme_name(theme_family(app->theme_draft)));
        button(app, top + 5, left + 2, width - 4, label, THEME_ACTION, 1, 0);
        (void)snprintf(label, sizeof(label), "Variant     < %s >",
                       tb_theme_palette(app->theme_draft)->variant);
        button(app, top + 7, left + 2, width - 4, label, THEME_ACTION, 2, 0);
        tb_text(top + 9, left + 2, width - 4, TB_MUTED, 0,
                "Enter opens a dropdown; Left/Right cycles. Preview before saving.");
        button(app, top + 12, left + 2, 10, "[ Back ]", BACK, 0, 0);
        button(app, top + 12, left + 14, 13, "[ Preview ]", THEME_ACTION, 3, 0);
        button(app, top + 12, left + width - 11, 9, "[ Save ]", THEME_ACTION, 4, 0);
    } else {
        if (!app->demo_mode)
            button(app, top + 5, left + 2, width - 4, "Profiles", PROFILE_OPEN, 0, 0);

        button(app, top + 7, left + 2, width - 4, "Themes", THEME_ACTION, 0, 0);
        button(app, top + 9, left + 2, width - 4, "Keybinds", KEY_ACTION, 0, 0);
        button(app, top + 12, left + 2, 10, "[ Back ]", BACK, 0, 0);
    }

    draw_footer(footer_message(app), "Tab / arrows / Enter or click | Esc back | Ctrl+Q quit app",
                TB_STATUS_TEXT, TB_HINT_TEXT);
    if (app->theme_menu)
        draw_theme_list(app);

}


static bool keybind_dirty(const App_t *app)
{
    return app->vim_draft != app->preferences.vim ||
           memcmp(app->key_draft, app->preferences.keys, sizeof(app->key_draft)) != 0;
}


static bool keybind_factory(const App_t *app)
{
    int keys[TB_BIND_COUNT];
    tb_keybind_defaults(keys);

    return !app->vim_draft && memcmp(app->key_draft, keys, sizeof(keys)) == 0;
}


static void keybind_remember(App_t *app)
{
    if (app->key_history_count == 128) {
        memmove(app->key_history, app->key_history + 1, sizeof(app->key_history[0]) * 127);
        memmove(app->vim_history, app->vim_history + 1, sizeof(app->vim_history[0]) * 127);
        --app->key_history_count;
    }

    app->vim_history[app->key_history_count] = app->vim_draft;
    memcpy(app->key_history[app->key_history_count++], app->key_draft, sizeof(app->key_draft));
}



/* Leave breathing room on large screens, retaining compact access on small ones. */
static int selection_menu_limit(void)
{
    int available = LINES - 7;

    return LINES >= 40 ? available * 3 / 4 : available;
}


static int keybind_chrome(void)
{
    return LINES < 26 ? (COLS < 64 ? 8 : 6) : (COLS < 64 ? 13 : 11);
}


static int keybind_rows(void)
{
    int total = COLS >= 112 ? KEYBIND_HALF : TB_BIND_COUNT;
    int rows  = (selection_menu_limit() - keybind_chrome()) / 3;

    return rows < 1 ? 1 : rows < total ? rows : total;
}


static int selection_menu_height(void)
{
    return keybind_rows() * 3 + keybind_chrome();
}


static void keybind_select(App_t *app, int action)
{
    if (action < 0 || action >= TB_BIND_COUNT)
        return;

    int rows  = keybind_rows();
    int local = COLS >= 112 ? action % KEYBIND_HALF : action;

    if (local < app->key_scroll)
        app->key_scroll = local;

    if (local >= app->key_scroll + rows)
        app->key_scroll = local - rows + 1;

    app->key_selected = action;
    app->count        = 0;      /* Rebuild focus for rows entering the viewport. */
    app->focus        = (COLS >= 112 ? action / KEYBIND_HALF * rows : 0) + local - app->key_scroll;
}


static void keybind_scroll(App_t *app, int offset)
{
    int rows    = keybind_rows();
    int total   = COLS >= 112 ? KEYBIND_HALF : TB_BIND_COUNT;
    int maximum = total - rows;

    app->key_scroll = offset < 0 ? 0 : offset > maximum ? maximum : offset;
}


static void keybind_capture(App_t *app, wint_t input, bool special)
{
    if (!special && input == 27) {
        app->key_capture = -1;
        status(app, "Capture cancelled.");
        return;
    }

    int key = INT_MAX;
    if (special && input == KEY_DC) {
        key = 0;
    } else if (special && input == KEY_BACKSPACE) {
        key = -8;
    } else if (special) {
        for (int i = 1; i <= 24; ++i) {
            if ((int)input == KEY_F(i)) {
                key = i;
                break;
            }
        }
    } else if (input >= 1 && input <= 26) {
        key = -(int)input;
    } else if (input >= 33 && input <= 126) {
        key = 256 + (int)input;
    }

    if (!tb_keybind_allowed((size_t)app->key_capture, key)) {
        status(app, "Key unavailable or reserved. Press another key; Esc cancels, Delete clears.");
        return;
    }

    for (int i = 0; key && i < TB_BIND_COUNT; ++i) {
        if (i != app->key_capture && app->key_draft[i] == key) {
            char message[160];
            (void)snprintf(message, sizeof(message), "Already assigned to %s. Clear it first.",
                           tb_keybind_action((size_t)i));
            status(app, message);
            return;
        }
    }

    if (app->key_draft[app->key_capture] != key) {
        keybind_remember(app);
        app->key_draft[app->key_capture] = key;
    }

    app->key_capture = -1;
    status(app, "Binding captured. Save to apply your changes.");
}


static void keybind_button(App_t *app, TbRect_t rect, const char *label, int action, bool enabled)
{
    if (enabled) {
        button(app, rect.y, rect.x, rect.w, label, KEY_ACTION, action, 0);
    } else {
        tb_text(rect.y, rect.x, rect.w, TB_MUTED, A_DIM, label);
    }
}


static void draw_keybinds(App_t *app)
{
    if (app->key_confirm) {
        int      width  = COLS > 76 ? 72 : COLS - 4;
        int      height = 10;
        TbRect_t card   = menu_card(app, width, height);
        int      left   = card.x;
        int      top    = card.y;

        tb_text(top + 1, left + 2, width - 4, TB_ORANGE, A_BOLD,
                app->key_confirm == 2 ? "Restore default keybinds?" : "Unsaved keybind changes");
        tb_text(top + 3, left + 2, width - 4, TB_PANEL, 0,
                app->key_confirm == 2 ? "Replace your draft with the factory bindings?"
                    : "Discard changes that have not been saved?");
        tb_text(top + 4, left + 2, width - 4, TB_MUTED, 0,
                app->key_confirm == 2 ? "Only Save persists this change. Undo can reverse it."
                    : "Cancel keeps your draft for further editing.");
        button(app, top + 7, left + 2, 12, "[ Cancel ]", KEY_ACTION, 5, 0);
        button(app, top + 7, left + width - 25, 23,
               app->key_confirm == 2 ? "[ Restore Defaults ]"
                   : app->key_confirm == 3 ? "[ Discard and quit ]"
                   : "[ Discard changes ]",
               KEY_ACTION, 6, 0);
        return;
    }

    bool dual  = COLS >= 112, compact = COLS < 64, dense = LINES < 26;
    int  rows  = keybind_rows();
    int  total = dual ? KEYBIND_HALF : TB_BIND_COUNT;

    if (app->key_scroll > total - rows)
        app->key_scroll = total - rows;

    if (app->key_scroll < 0)
        app->key_scroll = 0;

    if (app->key_selected < 0 || app->key_selected >= TB_BIND_COUNT)
        app->key_selected = 0;

    int      width     = dual ? 80 : (COLS > 60 ? 56 : COLS - 4);
    int      height    = selection_menu_height();
    TbRect_t card      = menu_card(app, width, height);
    int      left      = card.x;
    int      top       = card.y;
    int      first_row = dense ? 5 : 7;

    tb_text(top + (dense ? 0 : 1), left + 2, width - 4, TB_PINK, A_BOLD, "Keybinds");
    tb_text(top + (dense ? 1 : 2), left + 2, width - 4, app->key_capture >= 0 ? TB_ORANGE : TB_MUTED, 0,
            app->key_capture >= 0 ? "Press a key | Esc cancels | Delete clears"
                : "Click a Key cell or press Enter to capture");

    int table_width  = 34;
    int tables_width = dual ? table_width * 2 + 4 : table_width;

    for (int table = 0; table < (dual ? 2 : 1); ++table) {
        int x         = left + (width - tables_width) / 2 + table * (table_width + 4);
        int key_width = 12;
        int key_x     = x + table_width - key_width;

        tb_text(top + (dense ? 3 : 5), x, table_width - key_width, TB_CYAN, A_BOLD, "Action");
        tb_text(top + (dense ? 3 : 5), key_x + 1, key_width - 2, TB_CYAN, A_BOLD, "Key");
        for (int row = 0; row < rows; ++row) {
            int action = table * KEYBIND_HALF + app->key_scroll + row;
            int y      = top + first_row + row * 3;

            if (action < 0 || action >= TB_BIND_COUNT)
                continue;

            int index = add_control(app, (TbRect_t) {
                key_x,
                y - 1,
                key_width,
                3
            }, KEY_ACTION, 1, action);
            bool capture = app->key_capture == action;
            bool changed = app->key_draft[action] != app->preferences.keys[action];
            TbStyle_e border = capture ? TB_ORANGE
                : changed ? TB_CYAN
                : index == app->focus ? TB_PINK
                : TB_BORDER;

            tb_text(y, x, table_width - key_width - 1, TB_PANEL, 0, tb_keybind_action((size_t)action));
            tb_style(border, capture ? A_BOLD | A_REVERSE : (changed || index == app->focus ? A_BOLD : 0));
            (void)mvhline(y - 1, key_x, ACS_HLINE, key_width);
            (void)mvhline(y + 1, key_x, ACS_HLINE, key_width);
            (void)mvaddch(y - 1, key_x, ACS_ULCORNER);
            (void)mvaddch(y - 1, key_x + key_width - 1, ACS_URCORNER);
            (void)mvaddch(y + 1, key_x, ACS_LLCORNER);
            (void)mvaddch(y + 1, key_x + key_width - 1, ACS_LRCORNER);
            (void)mvaddch(y, key_x, ACS_VLINE);
            (void)mvaddch(y, key_x + key_width - 1, ACS_VLINE);

            char name[24];
            tb_keybind_name(app->key_draft[action], name, sizeof(name));
            tb_text(y, key_x + 1, key_width - 2, TB_PANEL, 0, capture ? "" : name);
        }
    }

    if (rows < total) {
        TbScroll_t bar = axis_scroll(total * 3, rows * 3, app->key_scroll * 3);
        TbRect_t frame = card;
        frame.y += first_row - 2;
        frame.h -= first_row - 2;
        TbRect_t track = tb_scrollbar_track(frame, false);
        tb_render_scrollbar(track, bar, false);
        (void)add_control(app, track, KEY_SCROLLBAR, 0, 0);
    }

    int buttons_y = top + height - (compact ? 4 : dense ? 2 : 3);
    keybind_button(app, (TbRect_t) {
        left + 2,
        buttons_y,
        8,
        1
    }, "[ Back ]", 7, true);
    keybind_button(app, (TbRect_t) {
        left + 12,
        buttons_y,
        8,
        1
    }, "[ Undo ]", 2, app->key_history_count > 0);
    keybind_button(app, (TbRect_t) {
        compact ? left + 2 : left + 22,
        buttons_y + (compact ? 2 : 0),
        20,
        1
    },
                   "[ Restore Defaults ]", 3, !keybind_factory(app));
    keybind_button(app, (TbRect_t) {
        left + width - 10,
        buttons_y + (compact ? 2 : 0),
        8,
        1
    }, "[ Save ]", 4,
                   keybind_dirty(app));
    button(app, top + (dense ? 2 : 3), left + 2, width - 4,
           app->vim_draft ? "Vim-like input   [ On ]" : "Vim-like input   [ Off ]", KEY_ACTION, 8, 0);

    char progress[128];
    (void)snprintf(progress, sizeof(progress),
                   "Rows %d-%d/%d | capture: orange | edited: cyan | PgUp/PgDn / wheel", app->key_scroll + 1,
                   app->key_scroll + rows, total);
    draw_footer(app->key_capture >= 0 || *app->status ? app->status : progress,
                "Personal keybinds | Only Save persists | Esc back | Ctrl+Q quit", TB_HINT_TEXT,
                TB_HINT_TEXT);
}


static void draw_panel_borders(const TbRect_t *panes, size_t count, TbRect_t active)
{
    const TbPalette_t *palette = tb_theme_palette(tb_theme_current());
    if (strcmp(palette->family, "ashen") == 0 && strcmp(palette->variant, "high-contrast") == 0)
        tb_pane_frames(panes, count, active);
}


static void draw_theme_preview(App_t *app)
{
    TbDemo_t   sample;
    TbLayout_t layout;

    tb_demo_init(&sample);
    tb_layout_init(&layout);

    char label[128];
    (void)snprintf(label, sizeof(label), "THEME PREVIEW | %s / %s | simulated data",
                   tb_theme_name(theme_family(app->theme_draft)),
                   tb_theme_palette(app->theme_draft)->variant);
    tb_text(1, 1, COLS - 2, TB_BRAND, A_BOLD, label);
    tb_text(2, 1, COLS - 2, TB_MUTED, 0, "No debugger connected. Preview does not save your selection.");
    (void)tb_layout_arrange(&layout, (TbRect_t) {
        1,
        4,
        COLS - 2,
        LINES - 7
    }, 0);
    for (int i = 0; i < layout.count; ++i) {
        int      pane = layout.order[i];
        TbRect_t rect = layout.panes[pane];

        tb_fill(rect, TB_PANEL);
        tb_text(rect.y, rect.x, rect.w, TB_ACTIVE_TAB, A_BOLD | A_UNDERLINE,
                tb_view_names[sample.panes[pane].tabs[0]]);
        if (rect.h > 1) {
            tb_render_demo(&sample, pane, (TbRect_t) {
                rect.x,
                rect.y + 1,
                rect.w,
                rect.h - 1
            });
        }
    }

    draw_panel_borders(layout.panes, TB_MAX_PANES, (TbRect_t) {0});

    button(app, LINES - 2, 1, 12, "[ Back ]", BACK, 0, 0);
}


static void draw_form(App_t *app, bool review)
{
    if (app->session < 0 || app->session >= 3)
        return;

    if (review && !app->demo_mode && app->session == 1) {
        draw_server_review(app);
        return;
    }

    bool native = !app->demo_mode && app->session == 0;
    bool remote = !app->demo_mode && app->session == 2;

    draw_header(app, review ? (native ? "Review native session"
        : remote ? "Review remote session"
        : "Review session preview")
        : "Configure session");

    Field_t list[FORM_FIELDS];
    int     n       = fields(app, list);
    bool    scripts = !review && !app->demo_mode && app->session == 1;
    const char *note =
        review
            ? (native ? (app->forms[0].alternate
                ? "Will attach and halt. Exit detaches/resumes; inputs remain on failure."
                : "Will load the ELF. Continue runs it; exit terminates a launched program.")
                : remote
                ? "Connect may halt the target. Server stays externally owned; symbol loading does not "
                   "flash."
                : "Preview only. Nothing will be launched, connected or saved.")
            : (native ? "Quotes group arguments/NAME=value entries. Paths accept ~/; no shell expansion."
                : remote
                ? "TCP host:port (IPv6 in brackets). Optional ELF supplies symbols. Protocol is in "
                   "profile options."
                : (app->demo_mode
                       ? "Sample configuration only; no tool is launched."
                       : "Choose installed scripts or enter literal paths. Ordered scripts/search paths "
                          "are in Profile options."));
    int form_width   = form_card_width();
    if (review && app->popup.active && app->popup.base == CONFIGURE)
        form_width = review_card_width();
    int note_lines   = paragraph_rows(note, form_width - 4);
    int gap          = LINES >= 24 ? 1 : 0;
    int mode_gap     = list[0].toggle ? gap : 0;
    int last_gap     = n > 1 && list[n - 1].toggle ? gap : 0;
    int profile_rows = app->demo_mode || review ? 0 : 1 + gap + (COLS < 64 ? 1 : 0);
    int overhead =
        3 + mode_gap + last_gap + (scripts ? 1 + gap : 0) + gap + note_lines + gap + 1 + profile_rows + 1;
    int visible = LINES - 7 - overhead;

    if (visible < 1)
        visible = 1;

    if (visible > n)
        visible = n;

    TbRect_t card      = menu_card(app, form_width, visible + overhead);
    int      left      = card.x + 2;
    int      width     = card.w - 4;
    int      first     = card.y + 3;
    int      script_y  = first + visible + mode_gap + last_gap + (scripts ? gap : 0);
    int      note_y    = script_y + (scripts ? 1 : 0) + gap;
    int      action_y  = note_y + note_lines + gap;
    int      profile_y = action_y + 1 + gap;

    tb_text(card.y + 1, left, width, TB_CYAN, A_BOLD, session_names[app->session]);

    int cursor_y = -1;
    int cursor_x = 0;

    if (!review && app->focus >= 0 && app->focus < n) {
        if (app->focus < app->form_scroll) {
            app->form_scroll = app->focus;
        } else if (app->focus >= app->form_scroll + visible) {
            app->form_scroll = app->focus - visible + 1;
        }
    }

    for (int i = 0; i < n; ++i) {
        int  y       = first + i - app->form_scroll + (i > 0 ? mode_gap : 0) + (i == n - 1 ? last_gap : 0);
        bool shown   = i >= app->form_scroll && i < app->form_scroll + visible;
        int  input_x = left + 25;
        TbRect_t rect = shown ? (TbRect_t) {
            input_x,
            y,
            left + width - input_x,
            1
        } : (TbRect_t) {0};
        int index = review ? -1 : add_control(app, rect, FIELD, list[i].index, 0);

        if (!shown)
            continue;

        tb_text(y, left, input_x - left - 1, TB_MUTED, 0, list[i].label);

        const wchar_t *value = field_value(app, list[i]);
        wchar_t        effective_value[TB_PROFILE_PATH];
        if (review && !app->demo_mode && app->review_ready && !list[i].toggle) {
            const TbProfile_t *paths     = app->review_paths;
            const char        *effective = NULL;
            int                field     = list[i].index;
            if (app->session == 0) {
                if (field == 1 || field == 4)
                    effective = paths->executable;
                else if (field == 3)
                    effective = paths->directory;
                else if (field == 5)
                    effective = paths->gdb;
            } else if (app->session == 2) {
                if (field == 1)
                    effective = paths->executable;
                else if (field == 2)
                    effective = paths->gdb;
            }

            if (effective && mbstowcs(effective_value, effective, TB_PROFILE_PATH) < TB_PROFILE_PATH)
                value = effective_value;
        }

        size_t         length   = wcslen(value);
        size_t         start    = 0;
        bool           selected = index == app->focus && !review;

        if (selected && !list[i].toggle) {
            if (app->cursor > length)
                app->cursor = length;

            /* Keep the editing point visible, including wide characters. */
            int cells = 0;
            for (size_t p = app->cursor; p > 0; --p) {
                int w = wcwidth(value[p - 1]);
                cells += w > 0 ? w : 1;
                if (cells >= rect.w - 1) {
                    start = p;
                    break;
                }
            }
        }

        tb_fill(rect, selected ? TB_SELECTED : TB_SURFACE);
        wide_text(y, input_x, rect.w, value, start, selected);
        if (selected && !list[i].toggle) {
            cursor_x = input_x;
            for (size_t p = start; p < app->cursor; ++p) {
                int w = wcwidth(value[p]);
                cursor_x += w > 0 ? w : 1;
            }

            cursor_y = y;
        }
    }

    menu_paragraph(card, note_y - card.y, note_lines, note, review ? TB_ORANGE : TB_MUTED);
    if (review) {
        button(app, action_y, left, 23,
               native ? "[ Start native ]"
                   : remote ? "[ Connect ]"
                   : "[ Preview workspace ]",
               PREVIEW, 0, 0);
    } else {
        button(app, action_y, left, 21, !app->demo_mode ? "[ Review session ]" : "[ Review preview ]", SUBMIT,
               0, 0);
    }

    button(app, action_y, card.x + card.w - 12, 10, "[ Back ]", BACK, 0, 0);
    if (!app->demo_mode && !review) {
        button(app, profile_y, left, 18, "[ Save profile ]", PROFILE_OPEN, 2, 0);
        button(app, profile_y, left + 20, 16, "[ Profile... ]", PROFILE_OPEN, 1, 0);
        button(app, profile_y + (COLS < 64 ? 1 : 0), card.x + card.w - 12, 10, "[ Delete ]", PROFILE_OPEN, 3,
               0);
    }

    if (scripts) {
        button(app, script_y, left, 20, app->forms[1].alternate ? "[ Browse adapter ]" : "[ Browse boards ]",
               SCRIPT_OPEN, app->forms[1].alternate ? 1 : 0, 0);
        if (app->forms[1].alternate)
            button(app, script_y, left + 22, 20, "[ Browse target ]", SCRIPT_OPEN, 2, 0);
    }

    if (cursor_y >= 0) {
        app->command_caret_y = cursor_y;
        app->command_caret_x = cursor_x;
    }
}


static int assembly_rows(const TbCodeView_t *view);
static void context_row(const TbContextSnapshot_t *snapshot, TbView_e view, int item, char *text,
                        size_t capacity, bool *selected);
static void mixed_summary(const App_t *app, int index, const TbInstruction_t *instruction, char *summary,
                          size_t capacity)
{
    char text[1024] = {0};
    bool available =
        tb_code_mixed_line(tb_session_code(app->debugger), index, instruction, text, sizeof(text));

    const char *source = available ? text + strspn(text, " \t") : "<source text unavailable>";
    (void)snprintf(summary, capacity, "%s", source);
}


// content length, viewport length, then position on that axis.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static TbScroll_t axis_scroll(int total, int visible, int offset)
{
    TbScroll_t scroll = {
        .total   = total,
        .visible = visible
    };

    if (visible <= 0)
        return scroll;

    scroll.maximum    = total > visible ? total - visible : 0;
    scroll.offset     = offset < 0 ? 0 : offset > scroll.maximum ? scroll.maximum : offset;
    scroll.thumb_size = scroll.maximum ? visible * visible / total : visible;
    if (scroll.thumb_size < 1)
        scroll.thumb_size = 1;

    scroll.thumb_start = scroll.maximum ? scroll.offset * (visible - scroll.thumb_size) / scroll.maximum : 0;

    return scroll;
}


static bool native_model_view(const App_t *app, TbView_e view)
{
    return app->live || (app->symbols.offline && (view == TB_WATCHES || view == TB_MEMORY));
}


static const char *variable_edit_label(const App_t *app, int pane)
{
    const TbDemoPane_t *tile = &app->demo.panes[pane];
    TbView_e view = tile->tabs[tile->active];
    const TbVariable_t *row = tb_variables_row(tb_session_variables(app->debugger),
        view == TB_LOCALS ? TB_VARIABLE_LOCALS : TB_VARIABLE_WATCHES, (size_t)tile->row[view]);

    return row && row->native ? "Review native scalar edit" : "Edit selected integer/bool";
}


static TbScroll_t workspace_scroll(const App_t *app, const TbDemoPane_t *pane, int visible)
{
    int index = (int)(pane - app->demo.panes);
    TbView_e selected_view = pane->tabs[pane->active];
    if (selected_view == TB_SYMBOLS) {
        TbSymbolMergedView_t window;
        bool historical;
        int rows = tb_symbol_browser_view(app->symbols.browser, (size_t)index, &window, &historical)
            ? (int)(window.end - window.begin) : 0;
        return axis_scroll(rows, app->body_height[index], pane->scroll[selected_view]);
    }
    if (symbol_preview(app, index)) {
        TbSourcePreviewView_t source;
        int rows = tb_symbol_browser_source_view(app->symbols.browser, (size_t)index, &source)
            ? (int)source.lines : 0;
        return axis_scroll(rows, app->body_height[index], pane->scroll[selected_view]);
    }
    if (app->symbols.offline && selected_view != TB_WATCHES && selected_view != TB_MEMORY)
        return axis_scroll(0, visible, 0);
    if (!native_model_view(app, selected_view))
        return tb_demo_scrollbar(&app->demo, pane, visible);
    /* A prepared zero-row viewport must not borrow the fallback pane height. */
    if (app->body_width[index] > 0)
        visible = app->body_height[index];

    TbView_e view = pane->tabs[pane->active];
    if (view == TB_CALL_STACK && app->frame_details[index].open) {
        return axis_scroll(frame_detail_lines(app, index, (TbRect_t) {.w = app->panes[index].w - 2}, 0),
                           visible, app->frame_details[index].offset);
    }

    const TbContextSnapshot_t *context = tb_context_snapshot(tb_session_context(app->debugger));
    const TbCodeView_t        *code =
        tb_code_view(tb_session_code(app->debugger), (int)(pane - app->demo.panes));
    int total = view == TB_CONSOLE ? (int)tb_session_log_count(app->debugger)
        : view == TB_BREAKPOINTS ? (int)tb_break_count(tb_session_breakpoints(app->debugger))
        : view == TB_REGISTERS ? (int)tb_registers_count(tb_session_registers(app->debugger))
        : view == TB_LOCALS || view == TB_WATCHES
        ? (int)tb_variables_count(tb_session_variables(app->debugger),
                                              view == TB_LOCALS ? TB_VARIABLE_LOCALS : TB_VARIABLE_WATCHES)
        : view == TB_STACK ? (int)tb_stack_rows(tb_session_stack(app->debugger), index)
        : view == TB_MEMORY ? (int)tb_memory_rows(tb_session_memory(app->debugger), index)
        : view == TB_SOURCE ? (int)code->line_count
        : view == TB_DISASSEMBLY ? assembly_rows(code)
        : view == TB_CALL_STACK && context->ready && !context->stale ? (int)context->frame_count
        : view == TB_THREADS && context->ready && !context->stale ? (int)context->thread_count
        : 0;

    return axis_scroll(total, visible, pane->scroll[view]);
}


static void break_text(const TbBreakpoint_t *bp, char *text, size_t capacity)
{
    char raw[1800];
    (void)snprintf(raw, sizeof(raw), "%s%s %c %s%s %.500s | %s | %.500s:%u | ignore %u hit %llu | %.500s",
                   bp->child ? "  " : "", bp->id, bp->enabled ? 'o' : '-', bp->hardware ? "HW " : "",
                   bp->watchpoint ? tb_break_watch_mode(bp->watch_mode)
                       : bp->pending ? "PENDING"
                       : bp->multiple ? "MULTIPLE"
                       : "",
                   bp->location, bp->address, bp->file, bp->line, bp->ignore, (unsigned long long)bp->hits,
                   bp->condition);
    tb_code_safe(text, capacity, raw, strlen(raw));
}


static void register_text(const TbRegister_t *row, char *text, size_t capacity)
{
    (void)snprintf(text, capacity, "%c %-16s %s%s%s", row->changed && row->fresh ? '*' : ' ', row->name,
                   *row->value ? row->value : "Awaiting read", row->fresh ? "" : " [stale]",
                   row->truncated ? " [bounded]" : "");
}


static TbAssemblyColumns_t assembly_columns(const TbCodeView_t *view)
{
    TbAssemblyColumns_t columns = {
        10,
        11,
        7
    };

    for (size_t i = 0; i < view->instruction_count; ++i) {
        const TbInstruction_t *instruction = &view->instructions[i];
        int                    address     = (int)strlen(instruction->address);
        int                    bytes       = (int)strlen(instruction->opcodes);
        int                    mnemonic    = (int)strcspn(instruction->text, " \t");

        if (address > columns.address)
            columns.address = address;

        if (bytes > columns.bytes)
            columns.bytes = bytes;

        if (mnemonic > columns.mnemonic)
            columns.mnemonic = mnemonic;
    }

    return columns;
}


static void variable_text(const TbVariable_t *row, char *text, size_t capacity)
{
    char state = (char)(row->changed && row->fresh ? '*' : !row->available ? '!' : !row->fresh ? '?' : ' ');
    char tree  = (char)(row->expanded ? '-' : row->children ? '+' : ' ');

    (void)snprintf(text, capacity, "%c %*s%c %-24s %-18s %s%s%s%s", state, (int)row->depth * 2, "", tree,
                   row->name, row->type, row->value, row->fresh ? "" : " [read required]",
                   row->limited ? " [bounded]" : "",
                   row->format_pending ? " [natural; format read required]" : "");
}


static void assembly_gap_text(const App_t *app, int index, const TbCodeRow_t *row, char *out, size_t capacity)
{
    (void)snprintf(out, capacity, "%llu bytes %s | 0x%llx..0x%llx",
                   (unsigned long long)(row->end - row->begin),
                   tb_code_gap_label(tb_session_code(app->debugger), index, row->begin, row->end),
                   (unsigned long long)row->begin, (unsigned long long)row->end);
}


static int native_content_width(const App_t *app, int index)
{
    const TbDemoPane_t *pane = &app->demo.panes[index];
    TbView_e            view = pane->tabs[pane->active];

    if (view == TB_CALL_STACK && app->frame_details[index].open)
        return 0;

    const TbCodeView_t        *code    = tb_code_view(tb_session_code(app->debugger), index);
    TbAssemblyColumns_t        columns = app->assembly_columns[index];
    const TbContextSnapshot_t *context = tb_context_snapshot(tb_session_context(app->debugger));
    TbCodeRow_t                assembly[TB_CODE_ROWS];
    size_t rows = view == TB_LOCALS || view == TB_WATCHES
        ? tb_variables_count(tb_session_variables(app->debugger),
                                              view == TB_LOCALS ? TB_VARIABLE_LOCALS : TB_VARIABLE_WATCHES)
        : view == TB_STACK ? tb_stack_rows(tb_session_stack(app->debugger), index)
        : view == TB_MEMORY ? tb_memory_rows(tb_session_memory(app->debugger), index)
        : view == TB_REGISTERS ? tb_registers_count(tb_session_registers(app->debugger))
        : view == TB_SOURCE ? code->line_count
        : view == TB_DISASSEMBLY ? tb_code_rows(code, assembly)
        : view == TB_CONSOLE ? tb_session_log_count(app->debugger)
        : view == TB_BREAKPOINTS ? tb_break_count(tb_session_breakpoints(app->debugger))
        : view == TB_CALL_STACK && context->ready && !context->stale ? context->frame_count
        : view == TB_THREADS && context->ready && !context->stale ? context->thread_count
        : 0;
    size_t maximum = 0;

    for (size_t row = 0; row < rows; ++row) {
        char text[4096];
        bool selected;

        if (view == TB_STACK) {
            tb_stack_line(tb_session_stack(app->debugger), index, row, text, sizeof(text));
        } else if (view == TB_MEMORY) {
            tb_memory_line(tb_session_memory(app->debugger), index, row, text, sizeof(text));
        } else if (view == TB_REGISTERS) {
            register_text(tb_registers_row(tb_session_registers(app->debugger), row), text, sizeof(text));
        } else if (view == TB_LOCALS || view == TB_WATCHES) {
            variable_text(tb_variables_row(tb_session_variables(app->debugger),
                                           view == TB_LOCALS ? TB_VARIABLE_LOCALS : TB_VARIABLE_WATCHES, row),
                          text, sizeof(text));
        } else if (view == TB_SOURCE) {
            (void)tb_code_source_line(tb_session_code(app->debugger), index, row, text, sizeof(text));
        } else if (view == TB_DISASSEMBLY) {
            const TbCodeRow_t *mapped = &assembly[row];
            if (mapped->kind == TB_CODE_GAP) {
                assembly_gap_text(app, index, mapped, text, sizeof(text));
            } else if (mapped->kind == TB_CODE_SOURCE) {
                char summary[1600];
                mixed_summary(app, index, &code->instructions[mapped->instruction], summary, sizeof(summary));
                (void)snprintf(text, sizeof(text), "%s", summary);
            } else {
                const TbInstruction_t *instruction = &code->instructions[mapped->instruction];
                tb_format_assembly(text, sizeof(text), columns, instruction->address, instruction->opcodes,
                                   instruction->text);
            }
        } else if (view == TB_CONSOLE) {
            (void)snprintf(text, sizeof(text), "%s", tb_session_log_line(app->debugger, row));
        } else if (view == TB_BREAKPOINTS) {
            break_text(tb_break_row(tb_session_breakpoints(app->debugger), row), text, sizeof(text));
        } else {
            context_row(context, view, (int)row, text, sizeof(text), &selected);
        }

        size_t length = strlen(text);
        if (length > maximum)
            maximum = length;
    }

    return (int)maximum;
}


static int code_gutter(TbView_e view)
{
    return view == TB_SOURCE ? 8 : view == TB_DISASSEMBLY ? 3 : 0;
}


static int body_top(const App_t *app, int pane)
{
    const TbDemoPane_t *p    = &app->demo.panes[pane];
    TbView_e            view = p->tabs[p->active];

    if (!symbol_preview(app, pane) && app->live && view == TB_SOURCE &&
        tb_code_tab_count(tb_session_code(app->debugger), pane) > 1)
        return 3;

    return view == TB_SYMBOLS ? 3
        : native_model_view(app, view) && view == TB_MEMORY ? 4
        : native_model_view(app, view) && (view == TB_LOCALS || view == TB_WATCHES) ? 3
        : 2;
}


/* Reserve the command row and a small gap above Save Log when the pane fits. */
static int console_footer_rows(TbView_e view, int height)
{
    return view == TB_CONSOLE ? 1 + (height >= 9 ? 1 : 0) : 0;
}


static void source_tab_save(App_t *app, int pane)
{
    size_t tab = tb_code_tab_active(tb_session_code(app->debugger), pane);
    if (tab >= TB_CODE_TABS)
        return;

    app->source_tabs[pane][tab].scroll     = app->demo.panes[pane].scroll[TB_SOURCE];
    app->source_tabs[pane][tab].row        = app->demo.panes[pane].row[TB_SOURCE];
    app->source_tabs[pane][tab].horizontal = app->horizontal[pane][TB_SOURCE];
    if (tab == 0) {
        const TbContextSnapshot_t *context = tb_context_snapshot(tb_session_context(app->debugger));
        app->source_tabs[pane][0].stop    = context->generation.stop;
        app->source_tabs[pane][0].context = context->generation.context;
    }
}


static void source_tab_restore(App_t *app, int pane)
{
    size_t tab = tb_code_tab_active(tb_session_code(app->debugger), pane);
    if (tab >= TB_CODE_TABS)
        return;

    app->demo.panes[pane].scroll[TB_SOURCE] = app->source_tabs[pane][tab].scroll;
    app->demo.panes[pane].row[TB_SOURCE]    = app->source_tabs[pane][tab].row;
    app->horizontal[pane][TB_SOURCE]        = app->source_tabs[pane][tab].horizontal;

    const TbContextSnapshot_t *context = tb_context_snapshot(tb_session_context(app->debugger));
    bool changed = tab == 0 && (app->source_tabs[pane][0].stop != context->generation.stop ||
                                app->source_tabs[pane][0].context != context->generation.context);

    app->source_revision[pane] =
        changed ? 0 : tb_code_view(tb_session_code(app->debugger), pane)->source_revision;
}


static void source_tab_strip(App_t *app, TbCode_t *code, int pane, TbRect_t rect)
{
    size_t count  = tb_code_tab_count(code, pane);
    size_t active = tb_code_tab_active(code, pane);

    if (count <= 1 || rect.w < 12)
        return;

    int y   = rect.y + 2;
    int x   = rect.x + 1;
    int end = rect.x + rect.w - 1;

    button(app, y, x, 10, active == 0 ? "[Current] " : " Current  ", CODE_SOURCE_TAB, 0, pane);
    x += 10;
    for (size_t step = 0; step < count; ++step) {
        size_t tab = step == 0 && active > 0 ? active : step;
        if (tab == 0 || (step > 0 && tab == active))
            continue;

        if (x + 18 + (tab == active ? 3 : 0) > end - 7)
            break;

        const TbCodeFile_t *file = tb_code_tab_file(code, pane, tab);
        const char         *path = file && *file->full ? file->full : file ? file->file : "";
        const char         *name = strrchr(path, '/');

        name = name ? name + 1 : path;

        char raw_label[24];
        char label[64];

        if (name != path) {
            const char *parent_end = name - 1;
            const char *parent     = parent_end;

            while (parent > path && parent[-1] != '/')
                --parent;

            (void)snprintf(raw_label, sizeof(raw_label), "%c%.*s/%.10s", tab == active ? '[' : ' ',
                           (int)(parent_end - parent) > 5 ? 5 : (int)(parent_end - parent), parent, name);
        } else {
            (void)snprintf(raw_label, sizeof(raw_label), "%c%.16s", tab == active ? '[' : ' ', name);
        }

        if (tb_code_tab_unavailable(code, pane, tab)) {
            char unavailable[24];
            (void)snprintf(unavailable, sizeof(unavailable), "%c!%.15s", raw_label[0], raw_label + 1);
            memcpy(raw_label, unavailable, sizeof(raw_label));
        }

        tb_code_safe(label, sizeof(label), raw_label, strlen(raw_label));
        button(app, y, x, 18, label, CODE_SOURCE_TAB, (int)tab, pane);
        x += 18;
        if (tab == active) {
            button(app, y, x, 3, "x  ", CODE_SOURCE_CLOSE, (int)tab, pane);
            x += 3;
        }
    }

    if (end - x >= 7) {
        button(app, y, end - 7, 3, "<", CODE_SOURCE_CYCLE, -1, pane);
        button(app, y, end - 4, 3, ">", CODE_SOURCE_CYCLE, 1, pane);
    }
}


/* Pane identity and its new visible row count are separate dimensions. */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static void resize_viewport(App_t *app, int index, int height)
{
    TbDemoPane_t *pane = &app->demo.panes[index];
    TbView_e view = pane->tabs[pane->active];
    int previous_height = app->body_height[index];
    if (height > 0 && height < previous_height) {
        TbScroll_t previous = workspace_scroll(app, pane, previous_height);
        int selected = pane->row[view];
        if (selected >= previous.offset && selected < previous.offset + previous.visible &&
            selected >= previous.offset + height) {
            pane->scroll[view] = selected - height + 1;
        }
    }
    app->body_height[index] = height;
}


static TbRect_t pane_scrollbar_track(const App_t *app, int index, bool horizontal)
{
    TbRect_t frame = app->panes[index];
    if (horizontal) {
        TbView_e view = app->demo.panes[index].tabs[app->demo.panes[index].active];
        frame.h -= 1 + console_footer_rows(view, frame.h);
    } else {
        frame.y += body_top(app, index) - 1;
        frame.h = app->body_height[index] + 2;
    }
    return tb_scrollbar_track(frame, horizontal);
}


static void prepare_scrollbars(App_t *app, int index, TbRect_t rect)
{
    TbDemoPane_t        *pane     = &app->demo.panes[index];
    TbView_e             view     = pane->tabs[pane->active];
    TbAssemblyColumns_t  columns  = assembly_columns(tb_code_view(tb_session_code(app->debugger), index));
    TbAssemblyColumns_t *retained = &app->assembly_columns[index];

    /* Browsing a shorter window must not move the opcode/mnemonic columns left. */
    if (columns.address > retained->address)
        retained->address = columns.address;
    if (columns.bytes > retained->bytes)
        retained->bytes = columns.bytes;
    if (columns.mnemonic > retained->mnemonic)
        retained->mnemonic = columns.mnemonic;

    int width   = native_content_width(app, index);
    int gutter  = code_gutter(view);
    int visible = rect.w - 3 - gutter;
    int height =
        rect.h - body_top(app, index) - 1 - console_footer_rows(view, rect.h) - (width > visible ? 2 : 0);

    if (height < 0)
        height = 0;
    resize_viewport(app, index, height);
    app->body_width[index]        = rect.w - 3;
    TbRect_t track = pane_scrollbar_track(app, index, true);
    app->horizontal_scroll[index] = tb_scrollbar_layout(
        axis_scroll(width, visible, app->horizontal[index][view]), track.w);
    app->horizontal[index][view]  = app->horizontal_scroll[index].offset;
}


static void draw_scrollbars(App_t *app, int index, TbRect_t rect)
{
    TbDemoPane_t *pane     = &app->demo.panes[index];
    TbScroll_t    vertical = workspace_scroll(app, pane, rect.h - 3);

    if (vertical.maximum > 0) {
        TbRect_t track = pane_scrollbar_track(app, index, false);
        tb_render_scrollbar(track, vertical, false);
        (void)add_control(app, track, SCROLLBAR, 0, index);
    }

    TbScroll_t horizontal = app->horizontal_scroll[index];
    if (horizontal.maximum > 0) {
        TbRect_t track = pane_scrollbar_track(app, index, true);
        tb_render_scrollbar(track, horizontal, true);
        (void)add_control(app, track, HSCROLLBAR, 0, index);
    }
}


static int assembly_rows(const TbCodeView_t *view)
{
    return (int)tb_code_rows(view, NULL);
}


static void code_focus(App_t *app, int pane)
{
    if (!app->live || pane < 0 || pane >= TB_MAX_PANES || symbol_preview(app, pane))
        return;

    TbView_e view = app->demo.panes[pane].tabs[app->demo.panes[pane].active];
    if (view == TB_SOURCE || view == TB_DISASSEMBLY) {
        app->instruction_mode = view == TB_DISASSEMBLY;
        app->execution_pane   = pane;
    }
}


static void select_pane(App_t *app, int pane)
{
    if (pane < 0 || pane >= TB_MAX_PANES || !tb_layout_has_pane(&app->layout, pane))
        return;

    int root = tb_layout_root(&app->layout, pane);
    if (app->layout.overlays && root >= 3)
        app->layout.lower_open[root - 3] = true;

    app->demo.pane = pane;
    code_focus(app, pane);
}


static void reset_lower(App_t *app)
{
    app->peek.active = false;
    memset(app->assembly_columns, 0, sizeof(app->assembly_columns));
    memset(app->layout.lower_open, 0, sizeof(app->layout.lower_open));
    memset(app->layout.lower_height, 0, sizeof(app->layout.lower_height));
    app->layout.height_adjusted = false;
    app->layout.height_reference = 0;
    app->layout.equal_heights = false;
    for (int i = 0; i < 3; ++i)
        app->layout.lower_order[i] = i;

    app->demo.pane    = app->layout.primary_focus;
    app->content_pane = -1;
}


static bool selected_location(App_t *app, char *location, size_t capacity, const TbBreakpoint_t **existing,
                              TbBreakLocation_t *where)
{
    int                 id   = app->execution_pane;
    TbDemoPane_t       *pane = &app->demo.panes[id];
    const TbCodeView_t *code = tb_code_view(tb_session_code(app->debugger), id);
    TbBreakpoints_t    *b    = tb_session_breakpoints(app->debugger);

    if (app->instruction_mode && tb_code_native_view(tb_session_code(app->debugger), id)) {
        status(app, "Native Disassembly rows need exact action facts; select code in Symbols instead.");
        return false;
    }

    if (!app->instruction_mode) {
        unsigned line = pane->row[TB_SOURCE] >= 0 ? (unsigned)pane->row[TB_SOURCE] + 1 : 0;
        *existing = tb_break_at(b, code->path, line, NULL);
        *where = (TbBreakLocation_t) {
            .source = code->path,
            .line   = line
        };

        return *code->path && line && line <= code->line_count;
    }

    TbCodeRow_t rows[TB_CODE_ROWS];
    size_t      count = tb_code_rows(code, rows);

    if (pane->row[TB_DISASSEMBLY] < 0 || (size_t)pane->row[TB_DISASSEMBLY] >= count)
        return false;

    const TbCodeRow_t *row = &rows[pane->row[TB_DISASSEMBLY]];
    if (row->kind != TB_CODE_INSTRUCTION)
        return false;

    const TbInstruction_t *instruction = &code->instructions[row->instruction];
    *existing = tb_break_at(b, NULL, 0, instruction->address);
    (void)snprintf(location, capacity, "*%s", instruction->address);
    *where = (TbBreakLocation_t) {.text = location};

    return !code->stale;
}


static void native_source_cancel(App_t *app, int pane)
{
    tb_symbol_browser_compile_cancel(app->symbols.browser, (size_t)pane);
    if (app->native_source.pane == pane && (app->native_source.preparing || app->native_source.ready)) {
        app->native_source.preparing = false;
        app->native_source.ready = false;
        tb_symbol_prepared_release(app->native_source.source);
        app->native_source.source = NULL;
    }
}


static bool native_source_context(const App_t *app, TbSymbolRuntimeContext_t *runtime)
{
    TbSymbolNativeContext_t current;
    if (!runtime || !tb_symbol_native_profiles_context(
            tb_symbol_browser_native_profiles(app->symbols.browser), &current))
        return false;
    *runtime = current.current;
    return true;
}


static bool native_source_current(App_t *app, int pane, const TbSourcePreviewView_t *preview, uint64_t line)
{
    TbSymbolRuntimeContext_t current;
    const TbSymbolRuntimeContext_t *captured = &app->native_source.runtime;
    return app->native_source.snapshot == preview->raw.identity && app->native_source.line == line &&
        app->native_source.pane_identity == app->layout.identities[pane] &&
        native_source_context(app, &current) && current.stopped &&
        current.generation.session == captured->generation.session &&
        current.generation.stop == captured->generation.stop &&
        current.generation.context == captured->generation.context && current.process == captured->process &&
        current.instance == captured->instance && current.instance_revision == captured->instance_revision &&
        current.mappings_revision == captured->mappings_revision &&
        current.target_revision == captured->target_revision;
}


static bool native_source_action(App_t *app, int pane, bool run_to, uint64_t confirmed)
{
    if (!app->live || pane < 0 || pane >= TB_MAX_PANES || !symbol_preview(app, pane))
        return false;

    TbSourcePreviewView_t preview;
    TbBreakpoints_t      *breaks = tb_session_breakpoints(app->debugger);
    if (!tb_symbol_browser_source_view(app->symbols.browser, (size_t)pane, &preview) || preview.historical ||
        !tb_break_native_source_supported(breaks)) {
        status(app,
               "Exact native Source action unavailable: current compiled-row and runtime profile required.");
        return false;
    }

    int row = app->demo.panes[pane].row[TB_SOURCE];
    if (row < 0 || (size_t)row >= preview.lines)
        return false;

    if (app->native_source.preparing) {
        status(app, "Exact compiled-location preparation is pending; Cancel is available in Source options.");
        return false;
    }
    TbSymbolPreparedFact_t *source = NULL;
    uint64_t                line   = (uint64_t)row + 1;
    bool prepared = app->native_source.ready;
    app->native_source.ready = false;
    if (confirmed || prepared) {
        if (!native_source_current(app, pane, &preview, line)) {
            status(app, "Source selection or review is stale; select the exact current row and request again.");
            return false;
        }
        source = app->native_source.source;
        if (!tb_symbol_prepared_retain(source))
            return false;
    } else if (tb_symbol_browser_prepare_preview(app->symbols.browser, (size_t)pane, preview.raw.identity,
                                                 &source) != TB_SYMBOL_SUCCESS) {
        status(app, "Source selection evidence is no longer current.");
        return false;
    }

    uint64_t                   existing = !run_to ? tb_break_native_source_find(breaks, source, line) : 0;
    if (!existing && !confirmed && !prepared) {
        TbSymbolRuntimeContext_t runtime;
        if (!native_source_context(app, &runtime)) {
            tb_symbol_prepared_release(source);
            status(app, "A qualified stopped native runtime profile is required; no debugger operation sent.");
            return false;
        }
        TbSymbolOutcome_e outcome = tb_symbol_browser_compile_source(app->symbols.browser, (size_t)pane,
            source, line);
        if (outcome != TB_SYMBOL_SUCCESS) {
            tb_symbol_prepared_release(source);
            status(app, "Exact compiled-location preparation unavailable; no debugger operation sent.");
            return false;
        }
        tb_symbol_prepared_release(app->native_source.source);
        app->native_source.source = source;
        app->native_source.snapshot = preview.raw.identity;
        app->native_source.line = line;
        app->native_source.pane = pane;
        app->native_source.pane_identity = app->layout.identities[pane];
        app->native_source.run_to = run_to;
        app->native_source.hardware = app->break_hardware;
        app->native_source.runtime = runtime;
        app->native_source.preparing = true;
        status(app,
            "Preparing exact compiled Source locations; no target access or breakpoint mutation yet.");
        return true;
    }
    const TbContextSnapshot_t *context  = tb_context_snapshot(tb_session_context(app->debugger));
    uint64_t                   set      = 0;
    uint64_t                   proposed = 0;
    TbNativeSourceRequest_t request = {
        .source         = source,
        .line           = line,
        .confirmed_line = confirmed,
        .options = {
            .thread   = confirmed ? app->native_source.thread : context->selected_thread,
            .hardware = confirmed || prepared ? app->native_source.hardware : app->break_hardware,
            .run_to   = run_to
        }
    };
    bool okay = existing ? tb_break_native_retire(breaks, existing)
        : tb_break_native_source(breaks, request, &set, &proposed);
    if (!okay && proposed && proposed != line && !confirmed) {
        tb_symbol_prepared_release(app->native_source.source);
        app->native_source.source   = source;
        app->native_source.snapshot = preview.raw.identity;
        app->native_source.line     = line;
        app->native_source.proposed = proposed;
        app->native_source.pane     = pane;
        app->native_source.run_to   = run_to;
        TbSymbolRuntimeContext_t runtime;
        if (!native_source_context(app, &runtime)) {
            tb_symbol_prepared_release(source);
            app->native_source.source = NULL;
            return false;
        }
        app->native_source.runtime = runtime;
        app->native_source.hardware = request.options.hardware;
        app->native_source.pane_identity = app->layout.identities[pane];
        (void)snprintf(app->native_source.thread, sizeof(app->native_source.thread), "%s",
                       context->selected_thread);
        page(app, NATIVE_SOURCE_REVIEW);
        return true;
    }

    tb_symbol_prepared_release(source);
    if (prepared) {
        tb_symbol_prepared_release(app->native_source.source);
        app->native_source.source = NULL;
    }
    status(
        app,
        okay
            ? existing
                  ? "Retiring exact compiled-location set; logical intent retained."
                  : "Exact compiled-location set prepared; inspect per-member installation status "
                    "in Breakpoints."
            : "Exact compiled locations unavailable; no name or nearby-line fallback was used.");
    return okay;
}


static bool toggle_breakpoint(App_t *app)
{
    if (symbol_preview(app, app->demo.pane))
        return native_source_action(app, app->demo.pane, false, 0);

    char                  location[8192];
    const TbBreakpoint_t *existing = NULL;
    TbBreakLocation_t     where;
    TbBreakpoints_t      *b        = tb_session_breakpoints(app->debugger);
    bool okay = selected_location(app, location, sizeof(location), &existing, &where) &&
                (existing ? tb_break_remove(b, existing->child ? existing->parent : existing->id)
                    : tb_break_add_at(b, where, false));

    status(app, okay ? "Breakpoint change queued."
        : *tb_break_message(b) ? tb_break_message(b)
        : "Select a source line or instruction first.");

    return okay;
}


static int assembly_pc_row(const TbCodeView_t *view, const char *pc)
{
    uint64_t address;
    bool     symbol;

    if (!tb_code_location(pc, &address, &symbol) || symbol)
        return -1;

    TbCodeRow_t rows[TB_CODE_ROWS];
    size_t      count = tb_code_rows(view, rows);

    for (size_t i = 0; i < count; ++i) {
        if (rows[i].kind == TB_CODE_INSTRUCTION &&
            view->instructions[rows[i].instruction].numeric == address) {
            return (int)i;
        }
    }

    return -1;
}


static void draw_code_pane(App_t *app, int index, TbRect_t rect)
{
    TbCode_t                  *code      = tb_session_code(app->debugger);
    const TbCodeView_t        *view      = tb_code_view(code, index);
    const TbContextSnapshot_t *context   = tb_context_snapshot(tb_session_context(app->debugger));
    TbDemoPane_t              *pane      = &app->demo.panes[index];
    bool                       source    = pane->tabs[pane->active] == TB_SOURCE;
    int                        content_y = rect.y + body_top(app, index);
    bool                       stale     = view->stale || context->stale;
    bool                       loaded    = tb_session_state(app->debugger) == TB_SESSION_READY;
    bool                       empty     = source ? !view->line_count : !view->instruction_count;
    char                       header[512];
    const char                *origin    = view->path;

    if (!source && !view->assembly_follow) {
        origin = view->instruction_count && *view->instructions[0].source ? view->instructions[0].source
            : "address window";
    }

    const char *path = strrchr(origin, '/');
    path = path ? path + 1 : origin;

    char label[256];
    tb_code_safe(label, sizeof(label), path, strlen(path));
    (void)snprintf(header, sizeof(header), "%s | %s%s | %.240s",
                   loaded ? empty ? "Awaiting stop" : "BROWSE"
                       : stale ? "STALE"
                       : "LIVE",
                   (source || view->assembly_follow) && context->selected.level > 0 ? "caller | " : "",
                   source ? "C/C++"
                       : view->assembly_historical ? "historical assembly"
                       : view->assembly_follow
                       ? view->assembly_stopped ? "assembly: stopped PC" : "assembly: selected frame"
                       : view->mixed && view->mixed_available ? "mixed: browsing"
                       : "assembly: browsing",
                   label);
    if (source)
        source_tab_strip(app, code, index, rect);

    TbScroll_t  scroll   = workspace_scroll(app, pane, rect.h - 3);
    uint64_t   *seen     = source ? &app->source_revision[index] : &app->assembly_revision[index];
    uint64_t    revision = source ? view->source_revision : view->assembly_revision;

    if (*seen != revision) {
        *seen = revision;
        if (!source)
            app->assembly_boundary[index] = 0;
        if (source && view->source_follow && view->selected_line > 0) {
            pane->scroll[TB_SOURCE] = view->selected_line > 4 ? view->selected_line - 4 : 0;
            pane->row[TB_SOURCE]    = view->selected_line - 1;
        } else if (!source && view->assembly_follow) {
            int pc_row = assembly_pc_row(view, view->assembly_stopped ? context->stopped.address
                : context->selected.address);

            if (pc_row >= 0)
                pane->row[TB_DISASSEMBLY] = pc_row;

            int margin = scroll.visible > 10 ? 5 : scroll.visible / 3;
            if (pc_row >= 0 &&
                (pc_row < scroll.offset + margin || pc_row >= scroll.offset + scroll.visible - margin)) {
                if (pc_row < scroll.offset + margin) {
                    pane->scroll[TB_DISASSEMBLY] = pc_row - margin;
                } else {
                    pane->scroll[TB_DISASSEMBLY] = pc_row - scroll.visible + margin + 1;
                }

                if (pane->scroll[TB_DISASSEMBLY] < 0)
                    pane->scroll[TB_DISASSEMBLY] = 0;
            }
        } else if (!source && app->assembly_tail[index]) {
            int previous = assembly_pc_row(view, app->assembly_previous[index]);
            pane->scroll[TB_DISASSEMBLY] = previous < 0 ? scroll.maximum
                : previous > app->assembly_scroll_up[index]
                ? previous - app->assembly_scroll_up[index]
                : 0;
        }

        if (!source)
            app->assembly_tail[index] = false;

        scroll = workspace_scroll(app, pane, rect.h - 3);
    }

    int                 output_row     = 0;
    uint64_t            selected_pc    = 0;
    uint64_t            stopped_pc     = 0;
    bool                symbol;
    bool selected_valid =
        tb_code_location(context->selected.address, &selected_pc, &symbol) && !symbol;
    bool stopped_valid =
        tb_code_location(context->stopped.address, &stopped_pc, &symbol) && !symbol;
    TbCodeRow_t         rows[TB_CODE_ROWS];
    size_t              total          = source ? view->line_count : tb_code_rows(view, rows);
    size_t              visible_first  = view->instruction_count;
    size_t              visible_end    = 0;
    TbAssemblyColumns_t columns        = app->assembly_columns[index];

    for (size_t flat = (size_t)scroll.offset; flat < total && output_row < scroll.visible; ++flat) {
        size_t i = source ? flat : rows[flat].instruction;
        const TbInstruction_t *instruction =
            source || !view->instruction_count ? NULL : &view->instructions[i];

        if (!source && rows[flat].kind == TB_CODE_GAP) {
            char gap[160];
            assembly_gap_text(app, index, &rows[flat], gap, sizeof(gap));

            size_t offset = (size_t)app->horizontal[index][TB_DISASSEMBLY];
            if (offset > strlen(gap))
                offset = strlen(gap);

            tb_text(content_y + output_row++, rect.x + 4, app->body_width[index] - 3, TB_MUTED, 0,
                    gap + offset);
            continue;
        }

        if (!source && rows[flat].kind == TB_CODE_SOURCE) {
            char summary[1600];
            mixed_summary(app, index, instruction, summary, sizeof(summary));

            size_t offset = (size_t)app->horizontal[index][TB_DISASSEMBLY];
            if (offset > strlen(summary))
                offset = strlen(summary);

            tb_text(content_y + output_row++, rect.x + 4, app->body_width[index] - 3, TB_CYAN, 0,
                    summary + offset);
            continue;
        }

        char text[4096];
        bool stopped, selected;

        if (source) {
            (void)tb_code_source_line(code, index, i, text, sizeof(text));
            stopped  = (int)i + 1 == view->stopped_line;
            selected = (int)i + 1 == view->selected_line;
        } else {
            tb_format_assembly(text, sizeof(text), columns, instruction->address, instruction->opcodes,
                               instruction->text);
            if (visible_first == view->instruction_count)
                visible_first = i;

            visible_end = i + 1;
            stopped =
                stopped_valid && instruction->numeric == stopped_pc &&
                (view->assembly_stopped || strcmp(context->selected_thread, context->stopped_thread) == 0);
            selected = selected_valid && instruction->numeric == selected_pc;
        }

        stopped  = stopped && !stale;
        selected = selected && !stale;

        bool inspected = selected && (!stopped || context->selected.level > 0 ||
                                             strcmp(context->selected_thread, context->stopped_thread) != 0);
        bool      highlighted = stopped || inspected;
        TbStyle_e style       = highlighted ? tb_selected_style(stopped ? TB_YELLOW : TB_CYAN) : TB_PANEL;

        if (highlighted) {
            tb_fill((TbRect_t) {
                rect.x + 1,
                content_y + output_row,
                rect.w - 2,
                1
            }, style);
        }

        char gutter[24];
        (void)snprintf(gutter, sizeof(gutter), "%c%c%5zu ",
                       source ? ' '
                           : stopped ? '>'
                           : inspected ? '~'
                           : ' ',
                       source ? stopped ? '>'
                           : inspected ? '~'
                           : ' '
                           : ' ',
                       source ? i + 1 : i);
        if (!source)
            (void)snprintf(gutter, sizeof(gutter), " %c ", stopped ? '>' : inspected ? '~' : ' ');

        const TbBreakpoint_t *bp =
            tb_break_at(tb_session_breakpoints(app->debugger), source ? view->path : NULL,
                        source ? (unsigned)i + 1 : 0, source ? NULL : instruction->address);

        if (bp)
            gutter[0] = bp->enabled ? 'o' : '-';

        int gutter_width = source ? 8 : 3;
        tb_text(content_y + output_row, rect.x + 1, gutter_width, highlighted ? style : TB_MUTED, 0, gutter);
        if (bp)
            tb_text(content_y + output_row, rect.x + 1, 1, TB_PINK, 0, bp->enabled ? "o" : "-");

        size_t offset = (size_t)app->horizontal[index][source ? TB_SOURCE : TB_DISASSEMBLY];
        if (offset > strlen(text))
            offset = strlen(text);

        if (source) {
            tb_render_source_slice(content_y + output_row, rect.x + 1 + gutter_width,
                                   app->body_width[index] - gutter_width, text, (int)offset, highlighted);
        } else {
            tb_text(content_y + output_row, rect.x + 4, app->body_width[index] - 3, style, 0, text + offset);
            size_t address_length = strlen(instruction->address);
            if (offset < address_length) {
                int length = (int)(address_length - offset);
                if (length > app->body_width[index] - 3)
                    length = app->body_width[index] - 3;
                tb_text(content_y + output_row, rect.x + 4, length,
                        highlighted ? tb_selected_style(TB_PURPLE) : TB_PURPLE, 0,
                        instruction->address + offset);
            }
        }

        ++output_row;
    }

    if (!total) {
        const char *error = source ? view->source_error : view->assembly_error;
        tb_text(content_y + 1, rect.x + 2, rect.w - 4, TB_ORANGE, 0,
                *error ? error : "Stop a program to inspect live code.");
    }

    TbImageTrust_e mapping =
        source ? TB_IMAGE_UNVERIFIED
            : tb_code_assembly_mapping(code, index, visible_first,
                                          visible_end > visible_first ? visible_end - visible_first : 0);

    if (!source && (stale || loaded || scroll.offset != app->assembly_boundary_offset[index] ||
                   scroll.maximum != app->assembly_boundary_maximum[index]))
        app->assembly_boundary[index] = 0;

    TbStyle_e header_style = stale ? TB_ORANGE : TB_MUTED;
    if (!source && total && *view->assembly_error) {
        (void)snprintf(header, sizeof(header), "%s", view->assembly_error);
        header_style = TB_ORANGE;
    } else if (!source && app->assembly_boundary[index]) {
        (void)snprintf(header, sizeof(header), "%s of available instructions; scroll back to continue.",
                       app->assembly_boundary[index] < 0 ? "Start" : "End");
        header_style = TB_ORANGE;
    } else if (!source && view->mixed && !view->mixed_available && total) {
        (void)snprintf(header, sizeof(header), "Assembly only | mixed data unavailable");
    }
    tb_text(rect.y + 1, rect.x + 1, rect.w - 2, header_style, 0, header);

    button(app, rect.y + rect.h - 1, rect.x + 1, 9, " Actions ", CODE_ACTIONS, 0, index);
    if (source) {
        button(app, rect.y + rect.h - 1, rect.x + 11, 9, " Stopped ", CODE_ACTION, CODE_STOPPED, index);
        if (rect.w > 36) {
            button(app, rect.y + rect.h - 1, rect.x + 21, 8, " + File ", CODE_ACTION, CODE_CHOOSE_FILE,
                   index);
        }

        if (view->truncated) {
            tb_text(rect.y + rect.h - 1, rect.x + 30, rect.w - 31, TB_ORANGE, 0, "bounded preview");
        } else {
            tb_text(rect.y + rect.h - 1, rect.x + 30, rect.w - 31, TB_MUTED, 0, "> PC | ~ frame");
        }
    } else {
        button(app, rect.y + rect.h - 1, rect.x + 11, 7, view->mixed ? " Mixed+" : " Mixed ", CODE_ACTION,
               CODE_MIXED, index);
        button(app, rect.y + rect.h - 1, rect.x + 19, 3, " < ", CODE_PAGE, -1, index);
        button(app, rect.y + rect.h - 1, rect.x + 23, 3, " > ", CODE_PAGE, 1, index);
        tb_text(rect.y + rect.h - 1, rect.x + 27, rect.w - 28, TB_MUTED, 0,
                mapping == TB_IMAGE_BACKEND_VERIFIED ? "ELF:native"
                    : mapping == TB_IMAGE_USER_CONFIRMED ? "ELF:user"
                    : "ELF:?");

    }
}


// view kind and its row index identify one bounded display row.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static void context_row(const TbContextSnapshot_t *snapshot, TbView_e view, int item, char *text,
                        size_t capacity, bool *selected)
{
    if (view == TB_CALL_STACK) {
        const TbFrame_t *frame = &snapshot->frames[item];
        *selected = frame->level == snapshot->selected.level;

        bool stopped =
            strcmp(snapshot->selected_thread, snapshot->stopped_thread) == 0 && frame->level == 0;
        char        location[416];
        const char *file =
            *frame->file ? frame->file : *frame->from ? frame->from : "<source unavailable>";
        const char *slash   = strrchr(file, '/');

        if (slash)
            file = slash + 1;

        if (frame->line > 0) {
            (void)snprintf(location, sizeof(location), "%.384s:%d", file, frame->line);
        } else {
            (void)snprintf(location, sizeof(location), "%.384s", file);
        }

        (void)snprintf(text, capacity, "%c%c #%d %.159s | %s", *selected ? '>' : ' ', stopped ? '*' : ' ',
                       frame->level, *frame->function ? frame->function : "<unknown>", location);
    } else {
        const TbThread_t *thread = &snapshot->threads[item];
        *selected = strcmp(thread->id, snapshot->selected_thread) == 0;
        (void)snprintf(text, capacity, "%c T%.31s %.23s %.95s | %.159s | %.127s", *selected ? '>' : ' ',
                       thread->id, thread->state, thread->name,
                       *thread->frame.function ? thread->frame.function : "<frame unavailable>",
                       thread->target);
    }
}


static void draw_context_pane(App_t *app, int index, TbRect_t rect)
{
    TbDemoPane_t              *pane     = &app->demo.panes[index];
    TbView_e                   view     = pane->tabs[pane->active];
    const TbContextSnapshot_t *snapshot = tb_context_snapshot(tb_session_context(app->debugger));
    bool                       stack    = view == TB_CALL_STACK;

    if (stack && !app->frame_details[index].open && snapshot->ready && !snapshot->stale &&
        (pane->row[view] < 0 || (size_t)pane->row[view] >= snapshot->frame_count)) {
        pane->row[view]    = 0; /* A shorter fresh stack cannot retain an absent row. */
        pane->scroll[view] = 0;
    }

    if (stack && app->frame_details[index].open) {
        TbScroll_t scroll = workspace_scroll(app, pane, rect.h - 3);
        app->frame_details[index].offset = scroll.offset;
        tb_text(rect.y + 1, rect.x + 1, rect.w - 2, TB_CYAN, 0, "Frame details | cached snapshot");
        (void)frame_detail_lines(app, index, (TbRect_t) {
            rect.x + 1,
            rect.y + 2,
            rect.w - 2,
            scroll.visible
        },
                                 scroll.offset);
        button(app, rect.y + rect.h - 1, rect.x + 1, 8, " Frames ", FRAME_DETAILS, -1, index);
        return;
    }

    char header[256];
    (void)snprintf(header, sizeof(header), "%s | T%.20s frame #%d | %s | stop T%.20s PC %.47s",
                   snapshot->stale ? "STALE" : "LIVE", snapshot->selected_thread, snapshot->selected.level,
                   snapshot->selected.level > 0 ? "inspected caller" : "selected context",
                   snapshot->stopped_thread, snapshot->stopped.address);
    if (snapshot->selected.level < 0) {
        (void)snprintf(header, sizeof(header), "%s | selected context unavailable",
                       snapshot->stale ? "STALE" : "LIVE");
    }

    tb_text(rect.y + 1, rect.x + 1, rect.w - 2, snapshot->stale ? TB_ORANGE : TB_CYAN, 0, header);
    button(app, rect.y + rect.h - 1, rect.x + 1, 9, stack ? " Details " : " Refresh ",
           stack ? FRAME_DETAILS : CONTEXT_REFRESH, 0, index);
    if (stack && rect.w >= 23)
        button(app, rect.y + rect.h - 1, rect.x + 11, 11, " Read Args ", CONTEXT_ARGUMENTS, 0, index);

    if (stack && rect.w >= 44) {
        button(app, rect.y + rect.h - 1, rect.x + 23, 9, " < Frames", CONTEXT_PAGE, -1, index);
        button(app, rect.y + rect.h - 1, rect.x + 33, 9, " Frames >", CONTEXT_PAGE, 1, index);
    }

    if (stack && rect.w >= 53)
        button(app, rect.y + rect.h - 1, rect.x + 43, 9, " Refresh ", CONTEXT_REFRESH, 0, index);

    TbScroll_t scroll = workspace_scroll(app, pane, rect.h - 3);
    if (!snapshot->ready || snapshot->stale) {
        const char *state = tb_session_state(app->debugger) == TB_SESSION_RUNNING
            ? "Running: retained context is stale."
            : tb_session_state(app->debugger) == TB_SESSION_STOPPED && snapshot->refreshing
            ? "Refreshing stopped context..."
            : "Stop a running program to inspect context.";

        tb_text(rect.y + 2, rect.x + 1, rect.w - 2, TB_ORANGE, 0, state);
        return;
    }

    const char *error = *snapshot->error ? snapshot->error
        : stack && *snapshot->stack_error ? snapshot->stack_error
        : stack && *snapshot->arguments_error ? snapshot->arguments_error
        : NULL;

    for (int row = 0; row < scroll.visible && row + scroll.offset < scroll.total; ++row) {
        int  item = scroll.offset + row;
        char text[1024];
        bool selected;

        context_row(snapshot, view, item, text, sizeof(text), &selected);

        size_t offset = (size_t)app->horizontal[index][view];
        if (offset > strlen(text))
            offset = strlen(text);

        TbStyle_e style = selected ? tb_selected_style(TB_CYAN) : TB_PANEL;
        if (selected) {
            tb_fill((TbRect_t) {
                rect.x + 1,
                rect.y + 2 + row,
                rect.w - 2,
                1
            }, style);
        }

        tb_text(rect.y + 2 + row, rect.x + 1, app->body_width[index], style,
                app->keyboard_focus && pane->row[view] == item ? A_UNDERLINE : 0, text + offset);
    }

    if (!scroll.total) {
        tb_text(rect.y + 2, rect.x + 1, rect.w - 2, TB_MUTED, 0,
                stack ? "No frames available from GDB." : "No threads available from GDB.");
    }

    if (error) {
        tb_text(rect.y + 1, rect.x + 1, rect.w - 2, TB_ORANGE, 0, error);
    } else if (stack && rect.w >= 73) {
        tb_text(rect.y + rect.h - 1, rect.x + 53, rect.w - 54, TB_MUTED, 0,
                "> selected | * stopped | click / Enter");
    } else if (!stack && rect.w >= 34) {
        tb_text(rect.y + rect.h - 1, rect.x + 11, rect.w - 12, TB_MUTED, 0,
                snapshot->threads_limited ? "First 128 threads | click / Enter"
                    : "Click / arrows + Enter select");
    }
}


static TbRect_t navigation_rect(const App_t *app, int pane);
static bool exposed_pane(const App_t *app, int pane);
static void frame_display_clear(App_t *app)
{
    for (int i = 0; i < TB_MAX_PANES; ++i) {
        if (app->frame_display.panes[i])
            (void)delwin(app->frame_display.panes[i]);
    }

    memset(&app->frame_display, 0, sizeof(app->frame_display));
}


static void frame_display_begin(App_t *app, int target)
{
    const TbContextSnapshot_t *c = tb_context_snapshot(tb_session_context(app->debugger));
    frame_display_clear(app);
    app->frame_display.origin  = c->generation;
    app->frame_display.started = tb_gdb_now_ms();
    app->frame_display.from    = c->selected.level;
    app->frame_display.to      = target;

    (void)snprintf(app->frame_display.thread, sizeof(app->frame_display.thread), "%s", c->selected_thread);
    for (int i = 0; i < TB_MAX_PANES; ++i) {
        const TbDemoPane_t *p = &app->demo.panes[i];
        if (!exposed_pane(app, i) || symbol_preview(app, i))
            continue;

        TbView_e v = p->tabs[p->active];
        TbRect_t r = navigation_rect(app, i);

        if (r.w < 1 || r.h < 1 ||
            (v != TB_SOURCE && v != TB_DISASSEMBLY && v != TB_REGISTERS && v != TB_CALL_STACK &&
             v != TB_LOCALS && v != TB_WATCHES && v != TB_STACK)) {
            continue;
        }

        WINDOW *saved = newwin(r.h, r.w, r.y, r.x);
        if (!saved || copywin(stdscr, saved, r.y, r.x, 0, 0, r.h - 1, r.w - 1, FALSE) == ERR) {
            if (saved)
                (void)delwin(saved);

            frame_display_clear(app);
            return;
        }

        app->frame_display.panes[i]      = saved;
        app->frame_display.rectangles[i] = r;
        app->frame_display.views[i]      = v;
        app->frame_display.identities[i] = app->layout.identities[i];
    }

    app->frame_display.active = true;
}


/* Models continue to pump with their normal guards. Only already-rendered cells
 * are retained, including their original frame labels; no values are relabelled. */
static void frame_display_present(App_t *app)
{
    if (!app->frame_display.active)
        return;

    const TbContextSnapshot_t *c   = tb_context_snapshot(tb_session_context(app->debugger));
    TbGdbGeneration_t          old = app->frame_display.origin;

    if (app->page != WORKSPACE || tb_session_state(app->debugger) != TB_SESSION_STOPPED ||
        (c->stale && !tb_context_frame_pending(tb_session_context(app->debugger))) ||
        c->generation.session != old.session || c->generation.stop != old.stop ||
        (c->generation.context != old.context && c->generation.context != old.context + 1)) {
        frame_display_clear(app);
        return;
    }

    bool ready = c->ready && !c->stale && !tb_context_frame_pending(tb_session_context(app->debugger));
    for (int i = 0; i < TB_MAX_PANES; ++i) {
        if (!app->frame_display.panes[i])
            continue;

        TbRect_t r        = navigation_rect(app, i);
        TbRect_t previous = app->frame_display.rectangles[i];
        TbView_e v        = app->demo.panes[i].tabs[app->demo.panes[i].active];

        if (r.x != previous.x || r.y != previous.y || r.w != previous.w || r.h != previous.h ||
            v != app->frame_display.views[i] ||
            app->layout.identities[i] != app->frame_display.identities[i]) {
            frame_display_clear(app);
            return;
        }

        if (v == TB_SOURCE || v == TB_DISASSEMBLY)
            ready = tb_code_settled(tb_session_code(app->debugger), i) && ready;

        if (v == TB_REGISTERS)
            ready = tb_registers_settled(tb_session_registers(app->debugger)) && ready;

        if (v == TB_LOCALS || v == TB_WATCHES) {
            ready = tb_variables_settled(tb_session_variables(app->debugger),
                                         v == TB_LOCALS ? TB_VARIABLE_LOCALS : TB_VARIABLE_WATCHES) &&
                    ready;
        }
    }

    /* A failed context has no replacement data to wait for: show its real error. */
    if (ready || (c->ready && !c->stale && (*c->error || c->selected.level < 0))) {
        frame_display_clear(app);
        return;
    }

    for (int i = 0; i < TB_MAX_PANES; ++i) {
        if (!app->frame_display.panes[i])
            continue;

        TbRect_t r = app->frame_display.rectangles[i];
        (void)copywin(app->frame_display.panes[i], stdscr, 0, 0, r.y, r.x, r.y + r.h - 1, r.x + r.w - 1,
                      FALSE);
    }

    if (tb_gdb_now_ms() - app->frame_display.started >= 150) {
        char message[96];
        (void)snprintf(message, sizeof(message), "Switching to frame #%d...", app->frame_display.to);
        tb_fill((TbRect_t) {
            1,
            LINES - 2,
            COLS - 2,
            1
        }, TB_WORKSPACE);
        tb_text(LINES - 2, 1, COLS - 2, TB_HINT_TEXT, 0, message);
    }
}


static void select_context_row(App_t *app, int pane_index)
{
    if (pane_index < 0 || pane_index >= TB_MAX_PANES || symbol_preview(app, pane_index))
        return;
    if (app->demo.panes[pane_index].tabs[app->demo.panes[pane_index].active] == TB_SYMBOLS)
        return;
    if (!app->live || app->frame_display.active)
        return;

    TbDemoPane_t *pane = &app->demo.panes[pane_index];
    TbView_e      view = pane->tabs[pane->active];

    if (view == TB_CALL_STACK && app->frame_details[pane_index].open)
        return;

    TbContext_t               *context  = tb_session_context(app->debugger);
    const TbContextSnapshot_t *snapshot = tb_context_snapshot(context);
    int                        row      = pane->row[view];
    bool                       okay     = false;

    if (row >= 0 && snapshot->ready && !snapshot->stale) {
        if (view == TB_CALL_STACK && (size_t)row < snapshot->frame_count) {
            if (snapshot->frames[row].level == snapshot->selected.level)
                return;

            frame_display_begin(app, snapshot->frames[row].level);
            okay = tb_context_select_frame(context, snapshot->frames[row].level);
            if (!okay)
                frame_display_clear(app);
        } else if (view == TB_THREADS && (size_t)row < snapshot->thread_count) {
            if (strcmp(snapshot->threads[row].id, snapshot->selected_thread) == 0)
                return;

            okay = tb_context_select_thread(context, snapshot->threads[row].id);
        } else {
            return;
        }
    }

    if (okay && view == TB_CALL_STACK)
        return;

    if (view == TB_CALL_STACK || view == TB_THREADS) {
        status(app, okay ? "Selecting debugger context; execution is unchanged."
            : "Wait for a fresh stopped context before selecting.");
    }
}


static void draw_stack_pane(App_t *app, int index, TbRect_t rect)
{
    TbStack_t           *stack = tb_session_stack(app->debugger);
    const TbStackView_t *v     = tb_stack_view(stack, index);
    TbDemoPane_t        *pane  = &app->demo.panes[index];
    char                 header[512];
    const char *state = v->reading ? "READING"
        : v->historical ? "HISTORY"
        : (!v->sample.sequence || v->sample.address != v->start ||
                                             (!v->historical && v->sample.lifetime != v->lifetime))
        ? "UNREAD"
        : tb_stack_stale(stack, index) ? "STALE"
        : "SAMPLED";
    bool other_lifetime = v->historical && v->sample.lifetime != v->lifetime;

    (void)snprintf(header, sizeof(header), "%s | %s | T%s | F0 SP %s | %uB/%uB | bounds unknown", state,
                   v->follow ? "Follow SP" : "Manual", v->historical ? v->sample.thread : v->thread,
                   other_lifetime ? "not applicable"
                       : v->anchor_valid ? "available"
                       : "unavailable",
                   v->size, v->grouping);
    tb_text(rect.y + 1, rect.x + 1, rect.w - 2, TB_CYAN, 0, header);

    TbScroll_t scroll = workspace_scroll(app, pane, rect.h - 3);
    for (int row = 0; row < scroll.visible && row + scroll.offset < scroll.total; ++row) {
        char text[4096];
        int  item = scroll.offset + row;

        tb_stack_line(stack, index, (size_t)item, text, sizeof(text));

        size_t offset = (size_t)app->horizontal[index][TB_STACK];
        size_t length = strlen(text);

        if (offset > length)
            offset = length;

        int width = app->body_width[index];
        tb_text(rect.y + 2 + row, rect.x + 1, width, tb_stack_stale(stack, index) ? TB_MUTED : TB_PANEL,
                pane->row[TB_STACK] == item ? A_UNDERLINE : 0, text + offset);
        if (offset)
            tb_text(rect.y + 2 + row, rect.x + 1, 1, TB_YELLOW, 0, "<");

        if (length - offset > (size_t)width)
            tb_text(rect.y + 2 + row, rect.x + width, 1, TB_YELLOW, 0, ">");
    }

    if (!scroll.total) {
        tb_text(rect.y + 2, rect.x + 1, rect.w - 2, TB_ORANGE, 0,
                *v->anchor_error
                    ? v->anchor_error
                    : "Frame-0 SP unavailable; no substitute. Options provides literal navigation.");
    }

    button(app, rect.y + rect.h - 1, rect.x + 1, 6, " Read ", STACK_ACTION, ST_READ, index);
    button(app, rect.y + rect.h - 1, rect.x + 8, 9, " Options ", STACK_ACTION, ST_OPEN, index);
}


static void draw_native_pane(App_t *app, int index, TbRect_t rect)
{
    TbDemoPane_t *pane = &app->demo.panes[index];
    TbView_e      view = pane->tabs[pane->active];

    if (view == TB_STACK) {
        draw_stack_pane(app, index, rect);
        return;
    }

    if (view == TB_LOCALS || view == TB_WATCHES) {
        TbVariables_t             *v     = tb_session_variables(app->debugger);
        TbVariableView_e           kind  = view == TB_LOCALS ? TB_VARIABLE_LOCALS : TB_VARIABLE_WATCHES;
        const char                *error = tb_variables_error(v, kind);
        bool                       stale = tb_variables_stale(v, kind);
        char                       header[160];
        const TbContextSnapshot_t *s     = tb_context_snapshot(tb_session_context(app->debugger));

        (void)snprintf(
            header, sizeof(header), "%s | T%s frame %d%s",
            tb_session_state(app->debugger) != TB_SESSION_STOPPED || s->stale ? "STALE"
                : stale ? "READ REQUIRED"
                : "LIVE",
            s->selected_thread, s->selected.level, tb_variables_limited(v, kind) ? " | limited" : "");
        if (!app->live && view == TB_WATCHES)
            (void)snprintf(header, sizeof(header),
                           "Native Watch intent; runtime binding and Read remain separate");
        TbVariableEditState_e edit = tb_variables_edit_state(v);
        bool needs_verification = index == app->variable_pane &&
            (edit == TB_VARIABLE_EDIT_UNCERTAIN || edit == TB_VARIABLE_EDIT_PENDING ||
             (edit == TB_VARIABLE_EDIT_ACKNOWLEDGED && stale));
        tb_text(rect.y + 1, rect.x + 1, rect.w - 2,
                needs_verification || *error || stale ? TB_ORANGE : TB_MUTED, 0,
                needs_verification && *tb_variables_edit_error(v) ? tb_variables_edit_error(v)
                    : *error ? error : header);
        tb_text(rect.y + 2, rect.x + 1, rect.w - 2, TB_MUTED, 0,
                "    Name                     Type               Value");

        TbScroll_t scroll = workspace_scroll(app, pane, rect.h - 4);
        tb_variables_want(v, kind, (size_t)scroll.offset, (size_t)scroll.visible);
        for (int row = 0; row < scroll.visible && row + scroll.offset < scroll.total; ++row) {
            int                 item  = row + scroll.offset;
            const TbVariable_t *value = tb_variables_row(v, kind, (size_t)item);
            char                text[1500];

            variable_text(value, text, sizeof(text));

            size_t offset = (size_t)app->horizontal[index][view];
            if (offset > strlen(text))
                offset = strlen(text);

            TbStyle_e style =
                !value->fresh || s->stale || tb_session_state(app->debugger) != TB_SESSION_STOPPED ? TB_MUTED
                    : !value->available ? TB_ORANGE
                    : value->changed ? TB_YELLOW
                    : TB_PANEL;

            tb_text(rect.y + 3 + row, rect.x + 1, app->body_width[index], style,
                    pane->row[view] == item ? A_UNDERLINE : 0, text + offset);
        }

        if (!scroll.total) {
            tb_text(rect.y + 3, rect.x + 1, rect.w - 2, TB_MUTED, 0,
                    view == TB_WATCHES ? "Add a watch; Read requests its value."
                        : "No local names in this stopped frame.");
        }

        button(app, rect.y + rect.h - 1, rect.x + 1, rect.w < 8 ? rect.w - 2 : 6, " Read ", VARIABLE_ACTION,
               0, index);
        if (rect.w > 16)
            button(app, rect.y + rect.h - 1, rect.x + 8, 9, " Actions ", VARIABLE_OPEN, 0, index);

        if (view == TB_WATCHES && rect.w > 26)
            button(app, rect.y + rect.h - 1, rect.x + 18, 8, "+ Watch", VARIABLE_ACTION, 5, index);

        return;
    }

    if (view == TB_REGISTERS) {
        TbRegisters_t             *r     = tb_session_registers(app->debugger);
        bool                       stale = tb_registers_stale(r);
        char                       header[256];
        const TbContextSnapshot_t *s     = tb_context_snapshot(tb_session_context(app->debugger));

        (void)snprintf(header, sizeof(header), "%s | registers | T%s frame %d | * changed%s",
                       stale ? "STALE" : "LIVE", s->selected_thread, s->selected.level,
                       tb_registers_limited(r) ? " | limited" : "");
        const TbRegisterEdit_t *edit = tb_registers_edit(r);
        bool mismatch = edit->verified && !edit->matches;

        tb_text(rect.y + 1, rect.x + 1, rect.w - 2, stale || mismatch ? TB_ORANGE : TB_MUTED, 0,
                *tb_registers_error(r) ? tb_registers_error(r)
                    : mismatch ? "VERIFY MISMATCH; Edit for observed bits"
                    : header);

        TbScroll_t scroll = workspace_scroll(app, pane, rect.h - 3);
        tb_registers_want(r, (size_t)scroll.offset, (size_t)scroll.visible);
        for (int i = 0; i < scroll.visible && i + scroll.offset < scroll.total; ++i) {
            const TbRegister_t *row = tb_registers_row(r, (size_t)i + (size_t)scroll.offset);
            char                text[1400];

            register_text(row, text, sizeof(text));

            size_t offset = (size_t)app->horizontal[index][TB_REGISTERS];
            if (offset > strlen(text))
                offset = strlen(text);

            TbStyle_e style = stale || !row->fresh || !row->available ? TB_MUTED
                : row->changed ? TB_YELLOW
                : TB_GREEN;

            tb_text(rect.y + 2 + i, rect.x + 1, app->body_width[index], style,
                    pane->row[view] == i + scroll.offset ? A_UNDERLINE : 0, text + offset);
        }

        if (!scroll.total) {
            tb_text(rect.y + 3, rect.x + 2, rect.w - 4, TB_MUTED, 0,
                    "Stop a program to discover its registers.");
        }

        button(app, rect.y + rect.h - 1, rect.x + 1, 9, " Refresh ", REGISTER_REFRESH, 0, index);

        char format[32];
        (void)snprintf(format, sizeof(format), " %s ", tb_registers_format_name(tb_registers_get_format(r)));
        button(app, rect.y + rect.h - 1, rect.x + 11, (int)strlen(format), format, REGISTER_FORMAT, 0, index);
        if (rect.w > 29)
            button(app, rect.y + rect.h - 1, rect.x + 22, 6, " Edit ", REGISTER_EDIT_ACTION, 0, index);
        return;
    }

    if (view == TB_MEMORY) {
        TbMemory_t           *memory      = tb_session_memory(app->debugger);
        const TbMemoryView_t *data        = tb_memory_view(memory, index);
        TbMemoryDraft_t draft;
        inline_field(app, (TbRect_t) {
            .x = rect.x + 1,
            .y = rect.y + 1,
            .w = rect.w - 6,
            .h = 1
        }, MEMORY_FIELD, index, app->memory_input[index], app->memory_cursor[index],
                     tb_memory_draft(memory, index, &draft) && draft.kind == TB_MEMORY_DRAFT_NATIVE
                         ? draft.text : "Enter memory address...");
        button(app, rect.y + 1, rect.x + rect.w - 4, 3, "Go", MEMORY_ACTION, 0, index);

        bool            stale = tb_memory_stale(memory, index);
        char            header[384];
        TbMemoryOrder_e order = tb_memory_get_order(memory);

        (void)snprintf(header, sizeof(header), "%s | %uB groups | %s | %s%+lld | Read %uB",
                       data->pending ? "READING"
                           : !data->configured ? "MEMORY"
                           : stale ? "STALE"
                           : "LIVE",
                       data->grouping,
                       order == TB_MEMORY_LITTLE ? "LE"
                           : order == TB_MEMORY_BIG ? "BE"
                           : "byte order unknown",
                       data->expression, (long long)data->offset, data->length);
        if (tb_memory_draft(memory, index, &draft) && draft.kind == TB_MEMORY_DRAFT_NATIVE)
            (void)snprintf(header, sizeof(header),
                           "%sNative draft C%llu:%llu:0x%llx | Go: object storage %uB",
                           data->native && data->native_context == draft.context &&
                               tb_symbol_record_equal(&data->native_record, &draft.record)
                                   ? "" : "DRAFT ONLY | ",
                           (unsigned long long)draft.record.content_id,
                           (unsigned long long)draft.record.section_index,
                           (unsigned long long)draft.record.record_offset, data->length);
        if (*data->error)
            (void)snprintf(header, sizeof(header), "%s | %s", stale ? "STALE" : "LIVE", data->error);

        if (data->mmio) {
            stale = true;
            (void)snprintf(header, sizeof(header), "MMIO | %u-bit units | navigation only | %s",
                           data->unit_width,
                           data->register_pending ? "READING one unit"
                               : tb_memory_backend_confirmed(memory) ? "user-confirmed setup"
                               : "setup confirmation required");
            if (*data->register_error)
                (void)snprintf(header, sizeof(header), "MMIO | %s", data->register_error);
        }

        tb_text(rect.y + 2, rect.x + 1, rect.w - 2, *data->error || stale ? TB_ORANGE : TB_MUTED, 0, header);
        char columns[128];
        tb_memory_header(memory, index, columns, sizeof(columns));
        size_t header_offset = (size_t)app->horizontal[index][view];
        if (header_offset > strlen(columns))
            header_offset = strlen(columns);
        tb_text(rect.y + 3, rect.x + 1, app->body_width[index], TB_MUTED, 0, columns + header_offset);

        TbScroll_t scroll = workspace_scroll(app, pane, rect.h - 3);
        for (int i = 0; i < scroll.visible && i + scroll.offset < scroll.total; ++i) {
            char text[128];
            tb_memory_line(memory, index, (size_t)i + (size_t)scroll.offset, text, sizeof(text));

            size_t offset = (size_t)app->horizontal[index][view];
            if (offset > strlen(text))
                offset = strlen(text);

            tb_text(rect.y + 4 + i, rect.x + 1, app->body_width[index], stale ? TB_MUTED : TB_CYAN,
                    app->content_pane == index && pane->row[TB_MEMORY] == i + scroll.offset
                        ? A_UNDERLINE : 0, text + offset);
            if (!stale) {
                tb_text(rect.y + 4 + i, rect.x + 1, app->body_width[index], TB_PANEL,
                        app->content_pane == index && pane->row[TB_MEMORY] == i + scroll.offset
                            ? A_UNDERLINE : 0,
                        text + offset);
                if (offset < 18) {
                    tb_text(rect.y + 4 + i, rect.x + 1,
                            18 - (int)offset < app->body_width[index] ? 18 - (int)offset
                                : app->body_width[index],
                            TB_PURPLE, app->content_pane == index && pane->row[TB_MEMORY] == i + scroll.offset
                                ? A_UNDERLINE : 0, text + offset);
                }

                const char *ascii = strchr(text, '|');
                if (ascii) {
                    size_t start = (size_t)(ascii - text);
                    int    x     = start > offset ? (int)(start - offset) : 0;

                    if (x < app->body_width[index]) {
                        tb_text(rect.y + 4 + i, rect.x + 1 + x, app->body_width[index] - x, TB_MUTED,
                                app->content_pane == index && pane->row[TB_MEMORY] == i + scroll.offset
                                    ? A_UNDERLINE : 0, text + (offset > start ? offset : start));
                    }
                }
            }
        }

        if (!scroll.total) {
            tb_text(rect.y + 4, rect.x + 2, rect.w - 4, TB_MUTED, 0,
                    "Enter an address above; Go reads while stopped.");
        }

        button(app, rect.y + rect.h - 1, rect.x + 1, data->mmio ? 11 : 9,
               data->mmio ? " Read unit " : " Refresh ", MEMORY_ACTION, data->mmio ? 10 : 1, index);

        int x = data->mmio ? 13 : 11;
        button(app, rect.y + rect.h - 1, rect.x + x, rect.w - x - 1 < 9 ? rect.w - x - 1 : 9, " Options ",
               MEMORY_ACTION, 6, index);
        if (rect.w >= x + 20)
            button(app, rect.y + rect.h - 1, rect.x + x + 10, 9, " Access ", MEMORY_ACTION, 8, index);
        return;
    }

    if (view == TB_BREAKPOINTS) {
        TbBreakpoints_t *b = tb_session_breakpoints(app->debugger);
        tb_text(rect.y + 1, rect.x + 1, rect.w - 2, TB_CYAN, 0,
                tb_break_ready(b) ? "LIVE | breakpoints / data watches | o enabled / - disabled"
                    : "Refreshing breakpoint table...");
        if (tb_break_busy(b) && *tb_break_message(b))
            tb_text(rect.y + 1, rect.x + 1, rect.w - 2, TB_ORANGE, 0, tb_break_message(b));

        TbScroll_t scroll = workspace_scroll(app, pane, rect.h - 3);
        for (int row = 0; row < scroll.visible && row + scroll.offset < scroll.total; ++row) {
            int                   item = row + scroll.offset;
            const TbBreakpoint_t *bp   = tb_break_row(b, (size_t)item);
            char                  safe[4096];

            break_text(bp, safe, sizeof(safe));

            size_t offset = (size_t)app->horizontal[index][view];
            if (offset > strlen(safe))
                offset = strlen(safe);

            tb_text(rect.y + 2 + row, rect.x + 1, rect.w - 2, TB_PANEL,
                    pane->row[view] == item ? A_UNDERLINE : 0, safe + offset);
        }

        if (!scroll.total) {
            tb_text(rect.y + 3, rect.x + 2, rect.w - 4, TB_MUTED, 0,
                    "No breakpoints or data watches. Use the gutter or Manage.");
        }

        button(app, rect.y + rect.h - 1, rect.x + 1, 10, " Manage ", BREAK_OPEN, 0, index);
        return;
    }

    if (view == TB_SOURCE || view == TB_DISASSEMBLY) {
        draw_code_pane(app, index, rect);
        return;
    }

    if (view == TB_CALL_STACK || view == TB_THREADS) {
        draw_context_pane(app, index, rect);
        return;
    }

    tb_text(rect.y + 1, rect.x + 1, rect.w - 2, TB_MUTED, 0,
            view == TB_CONSOLE ? "LIVE | GDB / program log" : "LIVE | inspection unavailable");
    if (view == TB_CONSOLE) {
        TbScroll_t scroll = workspace_scroll(app, pane, rect.h - 3);
        if (app->follow_log[index]) {
            pane->scroll[view] = scroll.maximum;
            scroll             = workspace_scroll(app, pane, rect.h - 3);
        }

        for (int i = 0; i < scroll.visible && scroll.offset + i < scroll.total; ++i) {
            const char *text   = tb_session_log_line(app->debugger, (size_t)scroll.offset + (size_t)i);
            size_t      offset = (size_t)app->horizontal[index][view];

            if (offset > strlen(text))
                offset = strlen(text);

            tb_text(rect.y + 2 + i, rect.x + 1, app->body_width[index], TB_PANEL, 0, text + offset);
        }

        int y = rect.y + rect.h - 1 - console_footer_rows(view, rect.h);
        inline_field(app, (TbRect_t) {
            .x = rect.x + 1,
            .y = y,
            .w = rect.w - 7,
            .h = 1
        }, COMMAND_FIELD, index, app->command_input[index], app->command_cursor[index],
                     "Enter GDB command...");
        button(app, y, rect.x + rect.w - 5, 4, "Send", COMMAND_SEND, 0, index);

        button(app, rect.y + rect.h - 1, rect.x + 1, rect.w - 2 < 10 ? rect.w - 2 : 10, " Save Log ",
               SAVE_OPEN, 0, index);
    } else {
        tb_text(rect.y + 3, rect.x + 2, rect.w - 4, TB_MUTED, 0, "Live view not implemented yet.");
        tb_text(rect.y + 4, rect.x + 2, rect.w - 4, TB_MUTED, 0, "Use Console for GDB commands.");
    }
}


static bool exposed_rect(const App_t *app, TbRect_t rect, int pane)
{
    if (rect.w <= 0 || rect.h <= 0)
        return false;
    if (!app->layout.overlays || app->fullscreen_source >= 0)
        return true;

    TbRect_t visible = app->panes[pane];
    return rect.x >= visible.x && rect.y >= visible.y &&
           rect.x + rect.w <= visible.x + visible.w && rect.y + rect.h <= visible.y + visible.h;
}


static bool exposed_pane(const App_t *app, int pane)
{
    TbRect_t rect = app->panes[pane];
    if (rect.w < 10 || rect.h < 7)
        return false;

    int top = body_top(app, pane);
    rect.y += top;
    rect.h -= top + 1;

    return exposed_rect(app, rect, pane);
}


static bool exposed_control(const App_t *app, Control_t control)
{
    if (app->page != WORKSPACE || !app->layout.overlays || app->fullscreen_source >= 0 ||
        control.rect.y < app->layout.area.y || control.rect.y >= app->layout.area.y + app->layout.area.h) {
        return true;
    }

    if (control.rect.h == 1) {
        int root = tb_layout_root(&app->layout, control.pane);
        if (root >= 3 && !exposed_pane(app, control.pane) &&
            tb_rect_contains(app->layout.lower_bars[root - 3],
                                         control.rect.x, control.rect.y)) {
            for (int x = control.rect.x; x < control.rect.x + control.rect.w; ++x) {
                if (tb_layout_pane_at(&app->layout, x, control.rect.y) < 0)
                    return true;
            }

            return false;
        }
    }

    return exposed_rect(app, control.rect, control.pane);
}


static void toggle_lower(App_t *app, int lower)
{
    app->peek.active = false;
    if (lower < 0 || lower >= 3)
        return;

    bool open = app->layout.lower_open[lower];
    app->layout.lower_open[lower] = !open;
    int pane = app->layout.root_focus[open ? lower : lower + 3];

    select_pane(app, pane);
    app->menu         = -1;
    app->content_pane = pane;
    app->focus        = 0;
}


static void draw_column_navigation(App_t *app, int y)
{
    int left      = 1;
    int available = COLS - 2;

    if (app->layout.count > TB_DEFAULT_PANES) {
        button(app, y + 1, left, 8, "< Prev", PREVIOUS_PANE, 0, 0);
        button(app, y + 1, COLS - 9, 8, "Next >", NEXT_PANE, 0, 0);

        char                description[96];
        const TbDemoPane_t *pane = &app->demo.panes[app->demo.pane];

        (void)snprintf(description, sizeof(description), "Pane %d | %.30s | %d total",
                       app->demo.pane + 1, tb_view_names[pane->tabs[pane->active]], app->layout.count);
        tb_text(y + 1, 10, COLS - 20, TB_MUTED, 0, description);
    }

    int width = (available - 2) / 3;
    left += (available - (3 * width + 2)) / 2;

    int selected = tb_layout_root(&app->layout, app->demo.pane) % 3;
    for (int column = 0; column < 3; ++column) {
        int                 pane  = app->layout.root_focus[column];
        const TbDemoPane_t *model = &app->demo.panes[pane];
        char                label[80];

        (void)snprintf(label, sizeof(label), "%d. %s", column + 1, tb_view_names[model->tabs[model->active]]);

        TbRect_t box = {
            .x = left + column * (width + 1),
            .y = y,
            .w = width,
            .h = 1
        };
        int       control = add_control(app, box, FOCUS_PANE, pane, pane);
        bool      active  = selected == column;
        TbStyle_e style = active ? TB_ACTIVE_TAB : TB_TAB;

        tb_fill(box, style);

        int length  = (int)strlen(label);
        int padding = length < width ? (width - length) / 2 : 0;

        tb_text(y, box.x + padding, width - padding, style,
                (active ? A_BOLD : 0U) | (control == app->focus ? A_UNDERLINE : 0U), label);
        if (column < 2) {
            tb_style(TB_BORDER, 0);
            (void)mvaddch(y, box.x + width, ACS_VLINE);
        }
    }
}


static void draw_lower_bars(App_t *app)
{
    for (int lower = 0; lower < 3; ++lower) {
        if (exposed_pane(app, app->layout.root_focus[lower + 3]))
            continue;

        TbRect_t bar     = app->layout.lower_bars[lower];
        bool     visible = false;

        for (int x = bar.x; x < bar.x + bar.w; ++x)
            visible = visible || tb_layout_pane_at(&app->layout, x, bar.y) < 0;

        if (!visible)
            continue;

        int                 pane = app->layout.root_focus[lower + 3];
        const TbDemoPane_t *p    = &app->demo.panes[pane];

        tb_fill(bar, TB_SURFACE);

        int label = add_control(app, (TbRect_t) {
            bar.x,
            bar.y,
            bar.w - 7,
            1
        }, FOCUS_PANE, pane, pane);

        char text[96];
        const char *attention = "";
        TbView_e view = p->tabs[p->active];
        if (app->live && view == TB_MEMORY) {
            const TbMemoryView_t *memory = tb_memory_view(tb_session_memory(app->debugger), pane);
            attention = memory->pending || memory->register_pending ? " [pending]"
                : *memory->error || *memory->register_error ? " [!]"
                : memory->configured && tb_memory_stale(tb_session_memory(app->debugger), pane)
                ? " [stale]" : "";
        } else if (app->live && (view == TB_LOCALS || view == TB_WATCHES)) {
            TbVariableView_e kind = view == TB_LOCALS ? TB_VARIABLE_LOCALS : TB_VARIABLE_WATCHES;
            TbVariables_t *variables = tb_session_variables(app->debugger);
            size_t count = tb_variables_count(variables, kind);
            for (size_t row = 0; row < count; ++row) {
                const TbVariable_t *value = tb_variables_row(variables, kind, row);
                if (value && !value->fresh) {
                    attention = " [unread]";
                    break;
                }
            }
        }
        (void)snprintf(text, sizeof(text), "%s%s", tb_view_names[view],
                       (int)(strlen(tb_view_names[view]) + strlen(attention)) < bar.w - 7 ? attention : "");
        tb_text(bar.y, bar.x, bar.w - 7, app->focus == label ? TB_ACTIVE_TAB : TB_TAB,
                app->focus == label ? A_UNDERLINE : 0, text);
        button(app, bar.y, bar.x + bar.w - 7, 1, app->layout.lower_open[lower] ? "_" : "^", LOWER_TOGGLE,
               lower, pane);
        button(app, bar.y, bar.x + bar.w - 5, 4, "...", MENU, 0, pane);
    }
}


static void draw_pane(App_t *app, int pane_index, TbRect_t rect)
{
    if (rect.w < 10 || rect.h < 7)
        return;

    TbDemoPane_t *pane  = &app->demo.panes[pane_index];
    int           lower = app->layout.overlays ? tb_layout_root(&app->layout, pane_index) - 3 : -1;

    tb_fill(rect, TB_PANEL);
    tb_fill((TbRect_t) {
        rect.x,
        rect.y,
        rect.w,
        1
    }, TB_SURFACE);

    int x = rect.x + 1;
    /* Active tab is always visible; additional tabs use the remaining width. */
    for (int pass = 0; app->fullscreen_source < 0 && pass < pane->count; ++pass) {
        int  tab = (pane->active + pass) % pane->count;
        char label[64];

        bool stepping = app->live && !symbol_preview(app, pane_index) &&
                        pane_index == app->execution_pane && tab == pane->active &&
            pane->tabs[tab] == (app->instruction_mode ? TB_DISASSEMBLY : TB_SOURCE);
        (void)snprintf(label, sizeof(label), " %s%s ", tb_view_names[pane->tabs[tab]],
                       stepping ? " [step]" : "");

        int width     = (int)strlen(label);
        int available = rect.x + rect.w - (lower >= 0 ? 8 : 6) - x;

        if (available <= 0 || (pass > 0 && width > available))
            break;

        if (width > available)
            width = available;

        int control = add_control(app, (TbRect_t) {
            x,
            rect.y,
            width,
            1
        }, TAB, tab, pane_index);
        TbStyle_e style = tab == pane->active ? TB_ACTIVE_TAB : TB_TAB;

        tb_fill((TbRect_t) {
            x,
            rect.y,
            width,
            1
        }, style);
        tb_text(rect.y, x, width, style,
                (tab == pane->active ? A_UNDERLINE | A_BOLD : 0) |
                    (app->keyboard_focus && control == app->focus ? A_REVERSE : 0),
                label);
        x += width;
    }

    tb_text(rect.y, rect.x, 1, TB_ACTIVE_TAB, A_BOLD,
            app->content_pane == pane_index ? "*"
                : pane_index == app->demo.pane ? ">"
                : " ");
    if (app->fullscreen_source == pane_index) {
        tb_text(rect.y, rect.x + 1, rect.w - 16, TB_ACTIVE_TAB, A_BOLD,
                app->live && app->execution_pane == pane_index && !app->instruction_mode
                    ? "Source | fullscreen [step]" : "Source | fullscreen");
        button(app, rect.y, rect.x + rect.w - 14, 13, "[ Restore ]", CODE_ACTION, CODE_FULLSCREEN,
               pane_index);
    } else {
        if (lower >= 0)
            button(app, rect.y, rect.x + rect.w - 7, 1, "_", LOWER_TOGGLE, lower, pane_index);

        button(app, rect.y, rect.x + rect.w - 5, 4, "...", MENU, 0, pane_index);
    }

    {
        if (!exposed_pane(app, pane_index))
            return;

        bool model_view = native_model_view(app, pane->tabs[pane->active]);
        bool native_metadata = pane->tabs[pane->active] == TB_SYMBOLS || symbol_preview(app, pane_index);
        if (native_metadata)
            prepare_symbol_pane(app, pane_index, rect);
        else if (model_view)
            prepare_scrollbars(app, pane_index, rect);
        else
            resize_viewport(app, pane_index, rect.h - 3);

        (void)add_control(app,
                          (TbRect_t) {
                              rect.x + 1,
                              rect.y + body_top(app, pane_index),
                              model_view || native_metadata ? app->body_width[pane_index] : rect.w - 3,
                              model_view || native_metadata ? app->body_height[pane_index] : rect.h - 3
                          },
                          BODY, 0, pane_index);
        if (native_metadata) {
            draw_symbol_pane(app, pane_index, rect);
        } else if (app->symbols.offline && !model_view) {
            tb_text(rect.y + 2, rect.x + 1, rect.w - 2, TB_MUTED, 0,
                    "Offline workspace. Choose Symbols to inspect an artifact.");
        } else if (model_view) {
            draw_native_pane(app, pane_index, rect);
        } else {
            tb_render_demo(&app->demo, pane_index, rect);
        }

        if (model_view || native_metadata) {
            draw_scrollbars(app, pane_index, rect);
            return;
        }

        TbScroll_t scroll = workspace_scroll(app, pane, rect.h - 3);
        if (scroll.maximum > 0) {
            (void)add_control(app, pane_scrollbar_track(app, pane_index, false),
                              SCROLLBAR, 0, pane_index);
        }
    }
}


static int toolbar_last_row(char actions[7][64], int reserve)
{
    int y = COLS >= 124 ? 0 : 1;
    int x = COLS >= 124 ? 14 : 1;

    for (int i = 0; i < 7; ++i) {
        int width = (int)strlen(actions[i]);
        if (x + width > COLS - (y == 0 ? reserve : 1)) {
            ++y;
            x = 1;
        }

        x += width + 1;
    }

    return y;
}


static void draw_workspace_status(const App_t *app, int y)
{
    char description[192];
    bool owner_visible = app->live && app->execution_pane >= 0 && app->execution_pane < TB_MAX_PANES &&
        exposed_pane(app, app->execution_pane) && !symbol_preview(app, app->execution_pane) &&
        app->panes[app->execution_pane].w >=
            (app->instruction_mode ? 30 : 25) &&
        app->demo.panes[app->execution_pane].tabs[app->demo.panes[app->execution_pane].active] ==
            (app->instruction_mode ? TB_DISASSEMBLY : TB_SOURCE);
    (void)snprintf(description, sizeof(description), "%s%s%s",
                   app->symbols.offline ? "Offline artifacts | no debugger" : session_names[app->session],
                   app->symbols.offline ? "" : !app->live ? " | DEMO debugger values simulated"
                       : owner_visible ? "" : " | ",
                   !app->live || owner_visible ? ""
                       : app->instruction_mode ? "instruction stepping (code pane hidden)"
                       : "source stepping (code pane hidden)");
    tb_fill((TbRect_t) {
        .x = 0,
        .y = y,
        .w = COLS,
        .h = 1
    }, TB_CHROME);
    tb_text(y, 1, COLS - 2, TB_TARGET, 0, description);
}


static void draw_workspace(App_t *app)
{
    const int toolbar_top = 1;
    tb_fill((TbRect_t) {
        0,
        toolbar_top,
        COLS,
        1
    }, TB_CHROME);
    tb_text(toolbar_top, 1, 11, TB_BRAND, A_BOLD, "THE BUGGER");

    const char *const short_names[] = {
        "Continue", app->live && app->session == 1 ? "Halt" : "Pause", "Over", "Into", "Out", "BP", "Reset"};
    char actions[7][64];

    for (int i = 0; i < 7; ++i) {
        char key[24];
        tb_keybind_name(app->preferences.keys[i], key, sizeof(key));
        (void)snprintf(actions[i], sizeof(actions[i]), app->preferences.keys[i] ? " %s %s " : " %s%s ",
                       short_names[i], app->preferences.keys[i] ? key : "");
    }

    /* Keep the toolbar's row budget while making room for the closing controls. */
    int baseline_row   = toolbar_last_row(actions, 18);
    int trailing_width = app->live ? 36 : 28;
    for (int i = 6; i >= 0 && toolbar_last_row(actions, trailing_width) > baseline_row; --i)
        (void)snprintf(actions[i], sizeof(actions[i]), " %s ", short_names[i]);

    int y = COLS >= 124 ? toolbar_top : toolbar_top + 1;
    int x = COLS >= 124 ? 14 : 1;

    for (int i = 0; i < 7; ++i) {
        int width = (int)strlen(actions[i]);
        if (x + width > COLS - (y == toolbar_top ? trailing_width : 1)) {
            ++y;
            x = 1;
        }

        button(app, y, x, width, actions[i], TOOL, i, 0);

        const char *key = strchr(actions[i] + 1, ' ');
        if (key != NULL && key[1] != '\0') {
            tb_text(y, x + (int)(key - actions[i]) + 1, (int)strlen(key) - 2,
                    app->focus == i ? tb_selected_style(TB_YELLOW) : TB_KEY, 0, key + 1);
        }

        x += width + 1;
    }

    button(app, toolbar_top, COLS - (app->live ? 35 : 27), 3, " ? ", INTERACTION, TB_BIND_HELP, -1);
    if (app->live)
        button(app, toolbar_top, COLS - 31, 7, " Setup ", SETUP_ACTION, 0, 0);

    button(app, toolbar_top, COLS - 23, 15, " Close Session ", SESSION_MENU, 0, 0);
    button(app, toolbar_top, COLS - 7, 6, " Quit ", QUIT, 0, 0);

    int notice_y = ++y;
    ++y;

    TbRect_t area = {
        1,
        y + 2,
        COLS - 2,
        LINES - y - 5
    };

    if (app->fullscreen_source >= 0 &&
        (!tb_layout_has_pane(&app->layout, app->fullscreen_source) ||
         app->demo.panes[app->fullscreen_source].tabs[app->demo.panes[app->fullscreen_source].active] !=
             TB_SOURCE)) {
        app->fullscreen_source = -1;
    }

    bool fullscreen = app->fullscreen_source >= 0;
    bool tiled      = true;

    if (fullscreen) {
        /* Keep the split tree and ratios intact; only rendered rectangles change. */
        memset(app->panes, 0, sizeof(app->panes));
        app->demo.pane                     = app->fullscreen_source;
        app->panes[app->fullscreen_source] = area;
    } else {
        tiled = tb_layout_arrange(&app->layout, area, app->demo.pane);
        memcpy(app->panes, app->layout.panes, sizeof(app->panes));
    }

    /* Reuse the existing pre-pane blank row without moving the layout.
     * Compact layouts need that row for their pane selector. */
    int status_gap = COLS >= 124 && (tiled || fullscreen) ? 1 : 0;
    draw_workspace_status(app, notice_y + status_gap);
    if (app->live) {
        bool threads = false, frames = false, registers = false, locals = false, watches = false;
        for (int i = 0; i < app->layout.count; ++i) {
            int      pane = app->layout.order[i];
            TbView_e view = app->demo.panes[pane].tabs[app->demo.panes[pane].active];

            if (!exposed_pane(app, pane))
                continue;

            threads   = threads || view == TB_THREADS;
            frames    = frames || view == TB_CALL_STACK;
            registers = registers || view == TB_REGISTERS;
            locals    = locals || view == TB_LOCALS;
            watches   = watches || view == TB_WATCHES;
        }

        tb_registers_visible(tb_session_registers(app->debugger), registers);
        tb_registers_begin(tb_session_registers(app->debugger));
        tb_variables_visible(tb_session_variables(app->debugger), locals, watches);
        tb_variables_begin(tb_session_variables(app->debugger));
        tb_context_visible(tb_session_context(app->debugger), threads, frames);
        for (int pane = 0; pane < TB_MAX_PANES; ++pane) {
            bool     visible = exposed_pane(app, pane);
            TbView_e view    = app->demo.panes[pane].tabs[app->demo.panes[pane].active];

            tb_code_visible(tb_session_code(app->debugger), pane,
                            visible && view == TB_SOURCE && !symbol_preview(app, pane),
                            visible && view == TB_DISASSEMBLY);
            tb_memory_visible(tb_session_memory(app->debugger), pane, visible && view == TB_MEMORY);
            tb_stack_visible(tb_session_stack(app->debugger), pane, visible && view == TB_STACK);
        }
    }

    if (!tiled && !fullscreen)
        draw_column_navigation(app, y);

    for (int layer = 0; layer < TB_DEFAULT_PANES; ++layer) {
        int root = layer < 3 || !app->layout.overlays ? layer : app->layout.lower_order[layer - 3] + 3;
        for (int i = 0; i < app->layout.count; ++i) {
            int pane = app->layout.order[i];
            if (tb_layout_root(&app->layout, pane) == root) {
                draw_pane(app, pane, app->panes[pane]);
            }
        }
    }

    for (int i = 0; !fullscreen && i < app->layout.divider_count; ++i) {
        if (app->drag >= 0 && app->layout.dividers[i].node == app->drag_node)
            app->drag = i;

        if (app->resizing && app->layout.dividers[i].node == app->resize_node)
            app->resize_divider = i;
    }

    const TbPalette_t *palette = tb_theme_palette(tb_theme_current());
    bool frames = strcmp(palette->family, "ashen") == 0 &&
                  strcmp(palette->variant, "high-contrast") == 0;

    for (int i = 0; !fullscreen && i < app->layout.divider_count; ++i) {
        TbDivider_t divider = app->layout.dividers[i];
        bool        visible = false;

        for (int dy = 0; dy < divider.rect.h && !visible; ++dy) {
            for (int dx = 0; dx < divider.rect.w; ++dx) {
                if (tb_layout_divider_at(&app->layout, divider.rect.x + dx, divider.rect.y + dy) == i) {
                    visible = true;
                    break;
                }
            }
        }

        if (!visible)
            continue;

        int control = add_control(app, divider.rect, DIVIDER, i, 0);
        if (app->resizing && app->resize_divider == i)
            app->focus = control;

        bool active = app->drag == i || (app->resizing && app->focus == control);
        if (active || (app->layout.overlays && divider.node <= -4)) {
            for (int dy = 0; dy < divider.rect.h; ++dy) {
                for (int dx = 0; dx < divider.rect.w; ++dx) {
                    int draw_x = divider.rect.x + dx;
                    int draw_y = divider.rect.y + dy;

                    if (tb_layout_divider_at(&app->layout, draw_x, draw_y) != i)
                        continue;

                    tb_style(active ? TB_ACTIVE_TAB : frames ? TB_BORDER : TB_MUTED, active ? A_BOLD : 0);
                    (void)mvaddch(draw_y, draw_x,
                                  divider.direction == TB_SPLIT_RIGHT ? ACS_VLINE : ACS_HLINE);
                }
            }
        }
    }

    if (!fullscreen && app->layout.overlays)
        draw_lower_bars(app);

    char footer[256];
    char help[24];
    char content[24];
    char actions_key[24];
    char hints[256];
    workspace_message(app, footer);
    tb_keybind_name(app->preferences.keys[TB_BIND_HELP], help, sizeof(help));
    tb_keybind_name(app->preferences.keys[TB_BIND_CONTENT], content, sizeof(content));
    tb_keybind_name(app->preferences.keys[TB_BIND_ROW_MENU], actions_key, sizeof(actions_key));
    if (app->resizing) {
        (void)snprintf(hints, sizeof(hints),
                       "Resize: Tab selects divider | arrows move | Enter / Esc finish");
    } else if (app->peek.active) {
        (void)snprintf(hints, sizeof(hints), "PEEK | Esc restores layout/focus | %s actions | %s help",
                       actions_key, help);
    } else if (app->content_pane >= 0) {
        (void)snprintf(hints, sizeof(hints), "CONTENT FOCUS | %s actions | Esc controls | %s help",
                       actions_key, help);
    } else {
        (void)snprintf(hints, sizeof(hints), "Controls | %s content | %s help | Ctrl+Q quit", content, help);
    }
    draw_footer_spaced(footer, hints, TB_HINT_TEXT, TB_HINT_TEXT, true);

    TbRect_t frame_panes[TB_MAX_PANES + 3];
    memcpy(frame_panes, app->panes, sizeof(app->panes));
    size_t frame_count = TB_MAX_PANES;
    for (int i = 0; !fullscreen && i < 3; ++i) {
        TbRect_t bar = app->layout.lower_bars[i];
        if (bar.w > 0 && tb_layout_pane_at(&app->layout, bar.x, bar.y) < 0)
            frame_panes[frame_count++] = bar;
    }
    TbRect_t active = {0};
    if (!fullscreen && app->drag >= 0 && app->drag < app->layout.divider_count)
        active = app->layout.dividers[app->drag].rect;
    else if (!fullscreen && app->resizing && app->resize_divider >= 0 &&
             app->resize_divider < app->layout.divider_count)
        active = app->layout.dividers[app->resize_divider].rect;
    draw_panel_borders(frame_panes, frame_count, active);
}


static bool field_utf8(const wchar_t *value, char *target, size_t capacity);

static const char *const code_labels[] = {
    "Choose source file",
    "Find in current file",
    "Go to line",
    "Go to address / symbol",
    "Return to stopped context",
    "Toggle mixed source/assembly",
    "Source lookup settings",
    "Add source directory",
    "Mapping: build prefix",
    "Mapping: local prefix",
    "Clear source overrides",
    "Decode bytes (raw inspection)",
    "Run to Selected",
    "Fullscreen Source",
    "Return to Stop (this view)",
    "Follow selected frame (this view)",
    "Review ELF/load address mapping"
};

static void image_review_text(const char *text, TbRect_t card, int offset, int *row)
{
    int width   = card.w - 4;
    int visible = card.h - 4;

    while (*text) {
        int count = paragraph_chunk(text, width);
        if (*row >= offset && *row < offset + visible) {
            char   part[256];
            size_t n = (size_t)count < sizeof(part) - 1 ? (size_t)count : sizeof(part) - 1;

            memcpy(part, text, n);
            part[n] = 0;
            tb_text(card.y + *row - offset, card.x + 2, width, TB_MUTED, 0, part);
        }

        ++*row;
        text += count;
        while (*text == ' ' || *text == '\n')
            ++text;
    }
}


static void draw_ram_review(App_t *app)
{
    TbRect_t card = menu_card(app, 100, 21);
    TbRect_t body = card;

    body.y += 2;
    body.h -= 2;

    int  row     = 0;
    int  visible = body.h - 4;
    char binding[160];
    char endpoint[384];

    tb_text(card.y, card.x + 2, card.w - 4, TB_PINK, A_BOLD, "STM32F446RE RAM evidence (session only)");
    (void)snprintf(binding, sizeof(binding), "Connection %llu | configuration %llu | evidence %llu",
                   (unsigned long long)app->ram_review.connection,
                   (unsigned long long)app->ram_review.configuration,
                   (unsigned long long)app->ram_review.evidence);
    (void)snprintf(endpoint, sizeof(endpoint), "Endpoint: %s | GDB inferior: %s (not a chip ID)",
                   app->ram_review.endpoint, app->ram_review.inferior);

    const char *const lines[] = {
        "USER-CONFIRMED device identity; no automatic detection or hardware verification.",
        binding,
        endpoint,
        "I confirm that this connection reaches my STM32F446RE. Architecture, ELF and target script alone do "
        "not establish this.",
        "Main SRAM: [0x20000000, 0x20020000), 128 KiB. Source: ST DS10693, STM32F446xC/E memory mapping.",
        "The description and its binding are user-confirmed. SRAM can contain live stack, heap, globals and "
        "DMA data; it is not disposable by default.",
        "Use only an intentionally chosen buffer. OpenOCD's working area is not a disposable test buffer. "
        "Flash, MMIO and unknown memory remain ineligible.",
        "No target read or write occurs here. This grants eligibility, not a mutation: authorize the Memory "
        "range separately, then explicitly Review/Apply each edit and Read/Refresh to verify.",
        "Console commands, reset, reconnect and configuration changes revoke this evidence. Confirmation "
        "never clears write quarantine. Evidence is never saved in profiles or setups."};

    for (size_t i = 0; i < sizeof(lines) / sizeof(*lines); ++i)
        image_review_text(lines[i], body, INT_MAX, &row);

    int maximum = row > visible ? row - visible : 0;
    if (app->ram_offset > maximum)
        app->ram_offset = maximum;

    row = 0;
    for (size_t i = 0; i < sizeof(lines) / sizeof(*lines); ++i)
        image_review_text(lines[i], body, app->ram_offset, &row);

    button(app, card.y + card.h - 2, card.x + 2, 10, "[ Back ]", BACK, 0, 0);
    if (app->ram_offset > 0)
        button(app, card.y + card.h - 2, card.x + 14, 10, "Previous", RAM_ACTION, -1, 0);

    if (app->ram_offset + visible < row) {
        button(app, card.y + card.h - 2, card.x + 26, 8, "Next", RAM_ACTION, 1, 0);
    } else {
        button(app, card.y + card.h - 1, card.x + 2, card.w - 4, "[ Confirm user-described SRAM ]",
               RAM_ACTION, 2, 0);
    }

    draw_footer(footer_message(app), "Review all pages | Esc back | Ctrl+Q quit app", TB_STATUS_TEXT,
                TB_HINT_TEXT);
}


static void draw_image_review(App_t *app)
{
    TbRect_t  card = menu_card(app, 100, 20);
    TbCode_t *code = tb_session_code(app->debugger);

    draw_header(app, "Confirm remote ELF mapping?");

    TbImageRange_t range;
    if (!tb_code_image_range(code, &app->image_review, 0, &range)) {
        tb_text(card.y, card.x + 2, card.w - 4, TB_ORANGE, 0,
                "Review expired or image unavailable. Open a new review.");
    } else {
        char path[TB_CODE_PATH * 4 + 1];
        char text[TB_CODE_PATH * 4 + 2048];

        tb_code_safe(path, sizeof(path), app->image_review.image.path, strlen(app->image_review.image.path));
        (void)snprintf(
            text, sizeof(text),
            "USER CONFIRMATION, not automatic verification. Current mapping: %s. Configured ELF: %s. "
            "Additive load bias: 0x%llx. Zero means linked virtual addresses. "
            "Confirm only if this ELF matches the current target image and every runtime section address "
            "below. "
            "Nonuniform relocation is not inferred. This declaration permits code/data classification and "
            "instruction-anchor selection; "
            "it does not prove live bytes match, authorize memory access, or grant MMIO consent. "
            "Target, connection, Console, relevant image/mapping or file-identity changes require renewed "
            "confirmation. "
            "Reviewing/confirming reads local ELF metadata only, never target memory.",
            range.trust == TB_IMAGE_USER_CONFIRMED ? "USER-CONFIRMED"
                : range.trust == TB_IMAGE_BACKEND_VERIFIED ? "BACKEND-VERIFIED"
                : "UNVERIFIED",
            path, (unsigned long long)app->image_review.image.bias);

        int row     = 0;
        int offset  = app->image_review_row;
        int visible = card.h - 4;

        image_review_text(text, card, offset, &row);
        for (size_t i = 0; i < app->image_review.image.ranges; ++i) {
            if (!tb_code_image_range(code, &app->image_review, i, &range))
                break;

            char name[385];
            tb_code_safe(name, sizeof(name), range.name, strlen(range.name));
            (void)snprintf(text, sizeof(text), "%s: [0x%llx, 0x%llx) %s (metadata; not read permission)",
                           name, (unsigned long long)range.start, (unsigned long long)range.end,
                           range.kind == TB_IMAGE_CODE ? "executable section" : "data section");
            image_review_text(text, card, offset, &row);
        }

        if (offset + visible >= row) {
            button(app, card.y + card.h - 2, card.x + 2, card.w - 4,
                   "[ I confirm the ELF and all load addresses ]", CODE_IMAGE_CONTROL, 0, 0);
        }

        if (offset > 0)
            button(app, card.y + card.h - 1, card.x + 15, 12, "Previous", CODE_IMAGE_CONTROL, -1, 0);

        if (offset + visible < row)
            button(app, card.y + card.h - 1, card.x + 28, 12, "Next", CODE_IMAGE_CONTROL, 1, 0);
    }

    button(app, card.y + card.h - 1, card.x + 2, 12, "[ Back ]", BACK, 0, 0);
}


static void draw_source_settings(App_t *app)
{
    TbRect_t card = menu_card(app, 88, (int)(tb_code_directory_count(tb_session_code(app->debugger)) +
                                         tb_code_rule_count(tb_session_code(app->debugger))) +
                                       10);
    int left  = card.x + 2;
    int top   = card.y;
    int width = card.w - 4;

    draw_header(app, "Source lookup settings");

    TbCode_t *code = tb_session_code(app->debugger);
    tb_text(top, left, width, TB_MUTED, 0,
            "Directories: newest first. Prefix rules: first match wins, in listed order.");

    int height = card.h - 6;
    if (height < 1)
        height = 1;

    app->file_rows = height;

    size_t dirs  = tb_code_directory_count(code);
    size_t rules = tb_code_rule_count(code);

    for (int row = 0; row < height; ++row) {
        size_t item = (size_t)app->file_page * (size_t)height + (size_t)row;
        char   text[1024];
        char   safe_from[400];
        char   safe_to[400];

        if (item < dirs) {
            const char *path = tb_code_directory(code, item);
            tb_code_safe(safe_from, sizeof(safe_from), path, strlen(path));
            (void)snprintf(text, sizeof(text), "Directory %zu: %s", item + 1, safe_from);
        } else if (item < dirs + rules) {
            const TbSourceRule_t *rule = tb_code_rule(code, item - dirs);
            tb_code_safe(safe_from, sizeof(safe_from), rule->from, strlen(rule->from));
            tb_code_safe(safe_to, sizeof(safe_to), rule->to, strlen(rule->to));
            (void)snprintf(text, sizeof(text), "Rule %zu: %s -> %s", item - dirs + 1, safe_from, safe_to);
        } else {
            break;
        }

        tb_text(top + 2 + row, left, width, TB_PANEL, 0, text);
    }

    button(app, top + card.h - 4, left, 15, " Add directory ", CODE_ACTION, CODE_DIRECTORY_ADD,
           app->code_pane);
    button(app, top + card.h - 4, left + 16, 15, " Add mapping ", CODE_ACTION, CODE_RULE_FROM,
           app->code_pane);
    button(app, top + card.h - 4, left + 32, card.w - 36, " Clear overrides ", CODE_ACTION,
           CODE_SETTINGS_CLEAR, app->code_pane);
    button(app, top + card.h - 2, left, 12, "[ Back ]", BACK, 0, 0);
    button(app, top + card.h - 2, left + 14, 10, "Previous", CODE_FILE_PAGE, -1, 0);
    button(app, top + card.h - 2, left + 26, 8, "Next", CODE_FILE_PAGE, 1, 0);
    if (!app->demo_mode)
        button(app, top + card.h - 1, left, 24, "Save source/profile...", PROFILE_OPEN, 4, 0);
}


static void draw_code_files(App_t *app)
{
    TbRect_t card  = menu_card(app, 96, (int)tb_code_file_count(tb_session_code(app->debugger)) + 10);
    int      left  = card.x + 2;
    int      top   = card.y;
    int      width = card.w - 4;

    draw_header(app, "GDB source files");

    TbCode_t *code = tb_session_code(app->debugger);
    tb_text(top, left, 8, TB_CYAN, 0, "Filter:");

    int field = add_control(app, (TbRect_t) {
        left + 8,
        top,
        width - 8,
        1
    }, FIELD, 0, 0);

    wide_text(top, left + 8, card.w - 12, app->input, 0, app->focus == field);

    char filter[FIELD_SIZE * 4] = {0};
    (void)field_utf8(app->input, filter, sizeof(filter));

    int height = card.h - 6;
    if (height < 1)
        height = 1;

    app->file_rows = height;

    int match = 0;
    int shown = 0;

    for (size_t i = 0; i < tb_code_file_count(code); ++i) {
        const TbCodeFile_t *file = tb_code_file(code, i);
        if (*filter && !strstr(file->file, filter) && !strstr(file->full, filter))
            continue;

        if (match++ < app->file_page * height || shown == height)
            continue;

        char        label[1024];
        char        path[960];
        const char *name = *file->full ? file->full : file->file;

        tb_code_safe(path, sizeof(path), name, strlen(name));
        (void)snprintf(label, sizeof(label), "%zu  %s", i + 1, path);
        button(app, top + 2 + shown++, left, width, label, CODE_FILE_PICK, (int)i, app->code_pane);
    }

    if (!shown) {
        tb_text(top + 2, left, width, TB_MUTED, 0,
                "No matching GDB source files. Symbols may be absent; use Sources for recovery.");
    }

    tb_text(top + card.h - 4, left, width, TB_MUTED, 0,
            tb_code_files_limited(code)
                ? "Catalog limited to 256 files. Full paths distinguish duplicate basenames."
                : "Full paths distinguish duplicate basenames. Filter, then click or Tab/Enter.");
    button(app, top + card.h - 2, left, 12, "[ Back ]", BACK, 0, 0);
    button(app, top + card.h - 2, left + 14, 10, "Previous", CODE_FILE_PAGE, -1, 0);
    button(app, top + card.h - 2, left + 26, 8, "Next", CODE_FILE_PAGE, 1, 0);
    if (app->focus == field) {
        app->command_caret_y = top;
        app->command_caret_x =
            (11 + (int)wcslen(app->input) < card.w ? 11 + (int)wcslen(app->input) : card.w) + left - 3;
    }
}


static void data_watch_open(App_t *app, const char *expression, bool address, unsigned width)
{
    const TbContextSnapshot_t *context = tb_context_snapshot(tb_session_context(app->debugger));
    if (tb_session_state(app->debugger) != TB_SESSION_STOPPED || context->stale) {
        status(app, "Data watchpoints need a fresh stopped context.");
        return;
    }

    app->watch_context = context->generation;
    app->watch_address = address;
    app->watch_width   = width;
    app->watch_mode    = TB_WATCH_CHANGE;

    size_t i = 0;
    for (; expression[i] && i + 1 < FIELD_SIZE; ++i)
        app->input[i] = (unsigned char)expression[i];

    app->input[i] = 0;
    page(app, DATA_WATCH_INPUT);
    app->cursor = i;
}


static void draw_input(App_t *app)
{
    TbRect_t card          = menu_card(app, 88, app->page == DATA_WATCH_INPUT ? 14 : 11);
    int      left          = card.x + 2;
    int      top           = card.y;
    int      width         = card.w - 4;
    bool     profile_text  = app->page == PROFILE_TEXT;
    bool     code          = app->page == CODE_INPUT;
    bool     bp            = app->page == BREAK_INPUT;
    bool     memory        = app->page == MEMORY_INPUT;
    bool     memory_edit   = memory && app->memory_edit_input;
    bool     watch         = app->page == WATCH_INPUT;
    bool     data_watch    = app->page == DATA_WATCH_INPUT;
    bool     memory_length = memory && app->memory_length_input;
    const char *bp_label = app->break_action == 0 ? "Add code breakpoint"
        : app->break_action == 3 ? "Breakpoint condition (empty clears)"
        : "Breakpoint ignore count";
    TbMemory_t *memory_model   = memory ? tb_session_memory(app->debugger) : NULL;
    bool        editing_memory = memory && memory_model && app->memory_edit_input && !memory_length;

    draw_header(app, data_watch ? "Add hardware data watchpoint"
        : watch ? "Add watch expression"
        : editing_memory ? "Review ordinary RAM edit"
        : memory_length ? "Memory byte count"
        : memory ? "Read memory"
        : bp ? bp_label
        : code ? code_labels[app->code_action]
        : "Save retained log");
    if (profile_text)
        draw_header(app, "Profile field");

    if (app->page == SCRIPT_FILTER)
        draw_header(app, "Filter installed scripts");

    tb_text(top + 1, left, width, TB_CYAN, A_BOLD,
            data_watch ? (app->watch_address
                ? "Exact numeric address (0x...); width selected below"
                : "Expression to watch; qualified child paths may be entered explicitly")
                : watch ? "Expression: name, member, constant index or simple offset"
                : memory_length ? "Bytes per range: 1 to 1024"
                : memory_edit ? "New bytes: exact hexadecimal pairs, no separators"
                : memory ? "Address / pointer expression (for example &buffer or $sp)"
                : bp ? bp_label
                : code ? code_labels[app->code_action]
                : "New log destination (existing files are preserved)");
    tb_text(
        top + 3, left, width, TB_MUTED, 0,
        data_watch
            ? "Create deliberately: GDB may read watched storage. Hardware required; no software fallback."
            : watch ? "Adding does not read memory. Select Read afterward; calls/mutations are rejected."
            : bp ? "Location: function, file:line or *0xADDRESS. Changes are validated by GDB."
            : code ? "Enter literal text/path. Navigation never changes execution. Esc cancels."
            : "Saves bounded retained history with control bytes escaped; mode 0600.");
    if (memory) {
        char summary[192];
        if (app->memory_edit_input) {
            uint64_t address = 0;
            unsigned bytes   = 0;

            (void)tb_memory_edit_destination(memory_model, &address, &bytes);
            (void)snprintf(summary, sizeof(summary), "0x%llx | %u bytes | ordinary writable RAM",
                           (unsigned long long)address, bytes);

            char old[64];
            (void)snprintf(old, sizeof(old), "Old: %s", tb_memory_edit_old(memory_model));
            tb_text(top + 4, left, width, TB_MUTED, 0, old);
        } else {
            (void)snprintf(
                summary, sizeof(summary),
                "Read exactly %u bytes; no calls/writes/casts. "
                "MMIO reads can have side effects. Esc cancels.",
                tb_memory_view(memory_model, app->memory_pane)->length);
        }

        tb_text(top + 3, left, width, TB_MUTED, 0,
                memory_length
                    ? "Changes the requested range only; no target read. Use Address or Refresh afterward."
                    : summary);
    }

    if (code && app->code_action == CODE_IMAGE_MAP) {
        tb_text(top + 1, left, width, TB_CYAN, A_BOLD,
                "Additive load bias, hexadecimal (0x0 = linked virtual addresses)");
        tb_text(top + 3, left, width, TB_MUTED, 0,
                "Local ELF metadata only. Review every runtime section address before confirming.");
    }

    if (app->page == MEMORY_RANGE_INPUT) {
        draw_header(app, "Edit temporary Memory range");
        tb_text(top + 1, left, width, TB_CYAN, A_BOLD,
                app->memory_range_input == RANGE_BEGIN ? "Begin address (inclusive, hexadecimal 0x...)"
                    : app->memory_range_input == RANGE_END ? "End address (exclusive, hexadecimal 0x...)"
                    : "Known side effects (empty means unknown)");
        tb_text(top + 3, left, width, TB_MUTED, 0,
                "Apply changes the range and revokes permission; it does not read hardware.");
    }

    if (profile_text) {
        static const char *const labels[] = {
            "Profile name",
            "Source directory (highest priority first)",
            "Build prefix to replace",
            "Local replacement prefix",
            "Ordered OpenOCD config path",
            "OpenOCD search directory",
            "New name for saved profile and setup copy"
        };

        tb_fill((TbRect_t) {
            left - 1,
            top + 1,
            card.w - 2,
            3
        }, TB_PANEL);
        tb_text(top + 1, left, width, TB_CYAN, A_BOLD, labels[app->profile_text]);
        tb_text(top + 3, left, width, TB_MUTED, 0,
                "Paths and arguments are data; saving never launches tools.");
    }

    if (app->page == SCRIPT_FILTER) {
        tb_text(top + 1, left, width, TB_CYAN, A_BOLD,
                "Match filename or exact installed path (empty shows all)");
        tb_text(top + 3, left, width, TB_MUTED, 0,
                "Catalog metadata only; no configuration script is executed.");
    }

    if (app->page == SYMBOL_INPUT) {
        static const char *const labels[] = {
            "Open artifact: complete absolute ELF path", "Search text (empty browses the committed scope)",
            "Source path filter (empty clears)", "Attach companion: complete absolute path",
            "GNU discovery: additional absolute root (empty uses standard locations)",
            "Source mapping: complete absolute local file path",
            "Attach companion: complete absolute build-ID candidate path"
        };
        draw_header(app, "Native metadata / offline Source");
        tb_text(top + 1, left, width, TB_CYAN, A_BOLD, labels[app->symbols.input]);
        tb_text(top + 3, left, width, TB_MUTED, 0,
                "Explicit local operation. No GDB evaluation, target read, or live action.");
    }

    TbRect_t field = {
        left,
        top + 5,
        width,
        1
    };

    int index = add_control(app, field, FIELD, 0, 0);

    tb_fill(field, index == app->focus ? TB_SELECTED : TB_SURFACE);

    size_t start = 0;
    int    cells = 0;

    for (size_t p = app->cursor; p > 0; --p) {
        int cell_width = wcwidth(app->input[p - 1]);
        cells += cell_width > 0 ? cell_width : 1;
        if (cells >= card.w - 6) {
            start = p;
            break;
        }
    }

    wide_text(top + 5, left, width, app->input, start, index == app->focus);
    if (memory && *app->memory_input_error)
        tb_text(top + 7, left, width, TB_ORANGE, 0, app->memory_input_error);

    button(app, top + card.h - 2, left, 14,
           app->page == SYMBOL_INPUT ? (app->symbols.input == 0 ? "[ Open ]"
               : app->symbols.input == 1 ? "[ Search ]"
               : app->symbols.input == 3 || app->symbols.input == 6 ? "[ Attach ]"
               : app->symbols.input == 4 ? "[ Discover ]"
               : app->symbols.input == 5 ? "[ Browse ]" : "[ Apply ]")
               : profile_text || app->page == SCRIPT_FILTER || app->page == MEMORY_RANGE_INPUT ? "[ Apply ]"
               : data_watch ? "[ Create ]"
               : watch ? "[ Add ]"
               : memory_edit ? (app->memory_edit_confirm ? "[ Apply ]" : "[ Review ]")
               : memory_length ? "[ Apply ]"
               : memory ? "[ Read ]"
               : bp || code ? "[ Apply ]"
               : "[ Save Log ]",
           INPUT_SUBMIT, 0, 0);
    button(app, top + card.h - 2, left + 16, 12, "[ Cancel ]", BACK, 0, 0);
    if (data_watch) {
        char label[96];
        (void)snprintf(label, sizeof(label), "Mode: %s", tb_break_watch_mode(app->watch_mode));
        button(app, top + (card.h < 14 ? 6 : 10), left, width, label, DATA_WATCH_OPTION, 0, 0);
        if (app->watch_address) {
            (void)snprintf(label, sizeof(label), "Width: %u bytes (target must support this C width)",
                           app->watch_width);
        } else {
            (void)snprintf(label, sizeof(label), "Width: expression type, as reported by GDB");
        }

        button(app, top + (card.h < 14 ? 7 : 11), left, width, label, DATA_WATCH_OPTION, 1, 0);
    }

    if (index == app->focus) {
        int cursor_x = 3;
        for (size_t p = start; p < app->cursor; ++p) {
            int cell_width = wcwidth(app->input[p]);
            cursor_x += cell_width > 0 ? cell_width : 1;
        }

        app->command_caret_y = top + 5;
        app->command_caret_x = cursor_x + left - 3;
    }
}


static void draw_memory_ranges(App_t *app)
{
    TbMemory_t *m     = tb_session_memory(app->debugger);
    TbRect_t    card  = menu_card(app, 100, app->page == MEMORY_RANGES ? 22 : 17);
    int         left  = card.x + 2;
    int         width = card.w - 4;
    int         top   = card.y;
    char        text[2048];
    char        risks[640];

    if (app->page == MEMORY_RANGES) {
        draw_header(app, "Temporary Memory ranges");
        (void)snprintf(text, sizeof(text), "Memory view %d | 16 slots | select a range to inspect",
                       app->memory_pane + 1);
        tb_text(top, left, width, TB_CYAN, 0, text);
        app->memory_range_rows = card.h - 5;

        int rows = app->memory_range_rows;
        if (app->memory_range_page > (TB_MEMORY_RANGES - 1) / rows)
            app->memory_range_page = (TB_MEMORY_RANGES - 1) / rows;

        for (int row = 0; row < rows; ++row) {
            unsigned               slot = (unsigned)(app->memory_range_page * rows + row);
            const TbMemoryRange_t *r    = tb_memory_range(m, app->memory_pane, slot);

            if (!r)
                break;

            if (!r->used)
                continue;

            char policy[40];
            (void)snprintf(policy, sizeof(policy),
                           r->policy == TB_MEMORY_MMIO ? "MMIO %u-bit" : "ordinary bytes", r->width);
            (void)snprintf(text, sizeof(text), "%u: 0x%llx..0x%llx | %s | %s", slot + 1,
                           (unsigned long long)r->begin, (unsigned long long)r->end, policy,
                           tb_memory_range_authorized(m, app->memory_pane, slot) ? "AUTHORIZED"
                               : "not authorized");
            button(app, top + 2 + row, left, width, text, MEMORY_RANGE_PICK, (int)slot, app->memory_pane);
        }

        button(app, top + card.h - 2, left, 12, "[ Add ]", MEMORY_RANGE_ACTION, RANGE_ADD, app->memory_pane);
        button(app, top + card.h - 1, left, 12, "[ Back ]", BACK, 0, 0);
        if (app->memory_range_page > 0) {
            button(app, top + card.h - 1, left + 13, 12, "Previous", MEMORY_RANGE_ACTION, RANGE_PREVIOUS,
                   app->memory_pane);
        }

        if ((app->memory_range_page + 1) * rows < TB_MEMORY_RANGES) {
            button(app, top + card.h - 1, left + 26, 12, "Next", MEMORY_RANGE_ACTION, RANGE_NEXT,
                   app->memory_pane);
        }

        return;
    }

    const TbMemoryRange_t *r = tb_memory_range(m, app->memory_pane, app->memory_range);
    if (!r || !r->used)
        return;

    tb_code_safe(risks, sizeof(risks), r->risks, strlen(r->risks));
    draw_header(app, app->page == MMIO_SETUP ? "Confirm documented MMIO setup?"
        : app->page == MEMORY_CONSENT ? "Authorize temporary Memory range?"
        : "Inspect temporary Memory range");
    if (app->page == MEMORY_CONSENT || app->page == MMIO_SETUP) {
        char access[40];
        (void)snprintf(access, sizeof(access),
                       r->policy == TB_MEMORY_MMIO ? "%u-bit address unit" : "ordinary bytes", r->width);
        if (app->page == MMIO_SETUP) {
            const TbMemoryBackend_t *b = &app->mmio_review;
            (void)snprintf(
                text, sizeof(text),
                "USER CONFIRMATION, not automatic verification. Confirm only if this exact physically "
                "validated setup matches yours: "
                "target %s; device %s; firmware %s; server configuration %s; configuration revision %llu. "
                "Validated access widths: 8, 16, 32 bits. Other target/probe/firmware/server configurations "
                "are not covered. "
                "This records your assertion only and performs no hardware read. Per-view range consent is "
                "also required. "
                "Every accepted Console command expires setup confirmation AND MMIO range consent before "
                "transmission. "
                "Relevant target/connection changes also require renewed confirmation. "
                "One explicit Read may cause multiple physical attempts inside backend software/hardware, "
                "depending on path and failure conditions. "
                "The Bugger never automatically retries an uncertain read.",
                b->target, b->device, b->firmware, b->server, (unsigned long long)b->configuration);
        } else {
            (void)snprintf(
                text, sizeof(text),
                "View %d only. Bounds [0x%llx, 0x%llx), end excluded. Policy: %s; access: %s. "
                "Side effects: %s. Authorization accepts these risks; it does not prove safety. "
                "Ordinary access asserts this is ordinary readable memory. MMIO requires an explicit "
                "supported-width Read unit; "
                "even one read can have side effects. The Bugger never polls or retries automatically, "
                "including after uncertainty/timeouts. "
                "External software/hardware may make multiple physical attempts depending on driver path and "
                "failure conditions; "
                "one Read is not exactly-once physical access. Consent expires on resume/context change or "
                "setup invalidation, including accepted Console commands. Authorizing performs no read.",
                app->memory_pane + 1, (unsigned long long)r->begin, (unsigned long long)r->end,
                r->policy == TB_MEMORY_MMIO ? "MMIO" : "ordinary", access, *risks ? risks : "UNKNOWN");
        }

        int         visible = card.h - 4;
        int         row     = 0;
        int         offset  = app->memory_range_review;
        const char *part    = text;

        while (*part) {
            int count = paragraph_chunk(part, width);
            if (row >= offset && row < offset + visible) {
                char line[512];
                (void)snprintf(line, sizeof(line), "%.*s", count, part);
                tb_text(top + 1 + row - offset, left, width, TB_ORANGE, 0, line);
            }

            ++row;
            part += count;
            while (*part == ' ')
                ++part;
        }

        if (offset + visible >= row) {
            button(app, top + card.h - 2, left, width,
                   app->page == MMIO_SETUP ? "[ I confirm every setup detail matches ]"
                       : "[ Authorize without reading ]",
                   MEMORY_RANGE_ACTION, app->page == MMIO_SETUP ? RANGE_SETUP_CONFIRM : RANGE_CONFIRM,
                   app->memory_pane);
        }

        button(app, top + card.h - 1, left, 12, "[ Cancel ]", BACK, 0, 0);
        if (offset > 0) {
            button(app, top + card.h - 1, left + 13, 12, "Previous", MEMORY_RANGE_ACTION,
                   RANGE_REVIEW_PREVIOUS, app->memory_pane);
        }

        if (offset + visible < row) {
            button(app, top + card.h - 1, left + 26, 12, "Next", MEMORY_RANGE_ACTION, RANGE_REVIEW_NEXT,
                   app->memory_pane);
        }

        return;
    }

    (void)snprintf(text, sizeof(text), "Begin: 0x%llx", (unsigned long long)r->begin);
    button(app, top, left, width, text, MEMORY_RANGE_ACTION, RANGE_BEGIN, app->memory_pane);
    (void)snprintf(text, sizeof(text), "End (excluded): 0x%llx", (unsigned long long)r->end);
    button(app, top + 1, left, width, text, MEMORY_RANGE_ACTION, RANGE_END, app->memory_pane);
    button(app, top + 2, left, width,
           r->policy == TB_MEMORY_MMIO ? "Policy: MMIO (explicit width-sized reads)"
               : "Policy: ordinary readable memory",
           MEMORY_RANGE_ACTION, RANGE_POLICY, app->memory_pane);
    if (r->policy == TB_MEMORY_MMIO) {
        (void)snprintf(text, sizeof(text), "Width: %u bits", r->width);
        button(app, top + 3, left, width, text, MEMORY_RANGE_ACTION, RANGE_WIDTH, app->memory_pane);
    } else {
        tb_text(top + 3, left, width, TB_MUTED, 0, "Access: ordinary bytes");
    }

    (void)snprintf(text, sizeof(text), "Side effects: %s", *risks ? risks : "UNKNOWN");
    button(app, top + 4, left, width, text, MEMORY_RANGE_ACTION, RANGE_RISKS, app->memory_pane);
    tb_text(top + 6, left, width, TB_CYAN, 0,
            tb_memory_range_authorized(m, app->memory_pane, app->memory_range)
                ? "AUTHORIZED | temporary, this view only"
                : "NOT AUTHORIZED | expired / revoked / edited");
    if (r->policy == TB_MEMORY_MMIO && app->memory_pane < TB_MEMORY_VIEWS) {
        button(app, top + 8, left, width, "Browse declared MMIO units (no read)", MEMORY_RANGE_ACTION,
               RANGE_BROWSE, app->memory_pane);
        button(app, top + 9, left, width,
               tb_memory_backend_confirmed(m) ? "Setup: USER-CONFIRMED (review)"
                   : "Setup: NOT CONFIRMED (review validated setup)",
               MEMORY_RANGE_ACTION, RANGE_SETUP, app->memory_pane);
    }

    button(app, top + card.h - 3, left, 16, "[ Authorize ]", MEMORY_RANGE_ACTION, RANGE_AUTHORIZE,
           app->memory_pane);
    button(app, top + card.h - 3, left + 18, 14, "[ Revoke ]", MEMORY_RANGE_ACTION, RANGE_REVOKE,
           app->memory_pane);
    button(app, top + card.h - 1, left, 12, "[ Back ]", BACK, 0, 0);
}


static void draw_variable_edit(App_t *app)
{
    TbRect_t            card  = menu_card(app, 88, 14);
    int                 left  = card.x + 2;
    int                 top   = card.y;
    int                 width = card.w - 4;
    TbVariables_t      *v     = tb_session_variables(app->debugger);
    TbDemoPane_t       *pane  = &app->demo.panes[app->variable_pane];
    TbView_e            view  = pane->tabs[pane->active];
    TbVariableView_e    kind  = view == TB_LOCALS ? TB_VARIABLE_LOCALS : TB_VARIABLE_WATCHES;
    const TbVariable_t *row   = tb_variables_row(v, kind, (size_t)pane->row[view]);
    char                target[512];

    if (row) {
        (void)snprintf(target, sizeof(target), "%s | %s", row->name, row->type);
    } else {
        (void)snprintf(target, sizeof(target), "No selected variable");
    }

    draw_header(app, app->variable_edit_confirm ? "Review variable edit" : "Edit variable");
    tb_text(top + 1, left, width, TB_CYAN, 0, target);
    tb_text(top + 2, left, width, TB_MUTED, 0, "Old value:");
    tb_text(top + 2, left + 12, width - 12, TB_GREEN, 0, tb_variables_edit_old_value(v));
    tb_text(top + 3, left, width, TB_MUTED, 0, "New value:");

    TbRect_t field = {
        left + 12,
        top + 3,
        width - 12,
        1
    };

    int index = add_control(app, field, FIELD, 0, 0);

    wide_text(field.y, field.x, field.w, app->input, 0, index == app->focus);
    tb_text(top + 5, left, width, TB_MUTED, 0, "Type: ");
    tb_text(top + 5, left + 6, width - 6, TB_MUTED, 0, tb_variables_edit_type(v));
    if (*tb_variables_edit_error(v))
        tb_text(top + 6, left, width, TB_ORANGE, 0, tb_variables_edit_error(v));

    if (app->variable_edit_confirm) {
        button(app, top + card.h - 2, left, 12, "[ Apply ]", VARIABLE_ACTION, 8, app->variable_pane);
    } else {
        button(app, top + card.h - 2, left, 12, "[ Review ]", INPUT_SUBMIT, 0, 0);
    }

    button(app, top + card.h - 2, left + 14, 12, "[ Cancel ]", VARIABLE_ACTION, 9, app->variable_pane);
}


static void draw_register_edit(App_t *app)
{
    TbRegisters_t          *registers = tb_session_registers(app->debugger);
    const TbRegisterEdit_t *edit      = tb_registers_edit(registers);
    TbRect_t                card      = menu_card(app, 100, 22);
    int                     left      = card.x + 2;
    int                     width     = card.w - 4;
    bool                    ready     = edit->state == TB_REGISTER_EDIT_READY;
    char                    text[1200];
    char                    heading[256];

    draw_header(app, app->register_confirm ? "Review CPU register edit" : "CPU register edit");
    (void)snprintf(heading, sizeof(heading), "%s | ID %u | %u bits | T%s frame 0", edit->name, edit->number,
                   edit->bits, edit->thread);
    menu_paragraph(card, 0, 2, heading, TB_CYAN);
    (void)snprintf(heading, sizeof(heading), "Old: %s", edit->old_value);
    tb_text(card.y + 2, left, width, TB_GREEN, 0, heading);

    if ((ready || edit->state == TB_REGISTER_EDIT_PROBING) && !app->register_confirm) {
        tb_text(card.y + 3, left, 5, TB_MUTED, 0, "New:");

        TbRect_t field = {
            .x = left + 6,
            .y = card.y + 3,
            .w = width - 6,
            .h = 1
        };
        int index = add_control(app, field, FIELD, 0, 0);

        wide_text(field.y, field.x, field.w, app->input, 0, index == app->focus);
        if (index == app->focus) {
            app->command_caret_y = field.y;
            app->command_caret_x = field.x + (int)app->cursor;
        }
    } else {
        (void)snprintf(heading, sizeof(heading), "New: %s%s%s", edit->new_value,
                       edit->verified ? " | observed: " : "", edit->verified ? edit->observed_value : "");
        tb_text(card.y + 3, left, width, edit->verified && !edit->matches ? TB_ORANGE : TB_CYAN, 0, heading);
    }

    if (ready && app->register_confirm) {
        (void)snprintf(
            text, sizeof(text),
            "Target architecture: %s. Register %s, ID %u, %u bits, thread %s, frame 0. "
            "This writes the complete selected live CPU register. "
            "Changing PC, SP, status or control bits can redirect execution, corrupt state or make debugging "
            "unavailable. GDB reports an editable object; it does not prove every bit is physically writable. "
            "Apply sends one request. Acknowledgment is not verification: use Verify / Refresh afterward. "
            "No automatic retry or rollback follows errors or lost completion. Cancel sends no write.",
            tb_session_capabilities(app->debugger)->architecture, edit->name, edit->number,
            edit->bits, edit->thread);
    } else {
        (void)snprintf(text, sizeof(text),
                       "%s Register %s, ID %u, %u bits, thread %s, frame 0. "
                       "Requested bits: %s. Observed bits: %s.",
                       edit->message, edit->name, edit->number, edit->bits, edit->thread,
                       *edit->new_value ? edit->new_value : "not entered",
                       edit->verified ? edit->observed_value : "not sampled");
    }

    app->register_rows = card.h - 8;
    if (app->register_rows < 1)
        app->register_rows = 1;

    int rows = paragraph_rows(text, width);
    if (app->register_offset >= rows)
        app->register_offset = rows > app->register_rows ? rows - app->register_rows : 0;

    const char *part = text;
    for (int row = 0; *part; ++row) {
        int count = paragraph_chunk(part, width);
        if (row >= app->register_offset && row < app->register_offset + app->register_rows) {
            char line[512];
            (void)snprintf(line, sizeof(line), "%.*s", count, part);
            tb_text(card.y + 5 + row - app->register_offset, left, width, TB_ORANGE, 0, line);
        }
        part += count;
        while (*part == ' ')
            ++part;
    }

    int  actions = card.y + card.h - 2;
    bool more    = app->register_offset + app->register_rows < rows;

    if (more) {
        button(app, actions, left + 12, 10, "[ Next ]", REGISTER_EDIT_ACTION, 4, app->register_pane);
    } else if (ready) {
        button(app, actions, left + 12, 10, app->register_confirm ? "[ Apply ]" : "[ Review ]",
               REGISTER_EDIT_ACTION, 1, app->register_pane);
    } else if (edit->state == TB_REGISTER_EDIT_ACKNOWLEDGED || edit->state == TB_REGISTER_EDIT_UNCERTAIN) {
        button(app, actions, left + 12, 10, "[ Verify ]", REGISTER_EDIT_ACTION, 2, app->register_pane);
    }

    if (edit->state == TB_REGISTER_EDIT_UNCERTAIN && edit->verified && !more) {
        button(app, actions, left + 24, 13, "[ Reconcile ]", REGISTER_EDIT_ACTION, 3, app->register_pane);
    } else if (app->register_offset > 0) {
        button(app, actions, left + 24, 12, "[ Previous ]", REGISTER_EDIT_ACTION, 5, app->register_pane);
    }

    button(app, actions, left, 10, "[ Cancel ]", BACK, 0, 0);
}


static bool stack_page(Page_e current)
{
    return current >= STACK_MENU && current <= STACK_GUARD_PAGE;
}


static void draw_stack_pages(App_t *app)
{
    TbStack_t           *stack   = tb_session_stack(app->debugger);
    int                  id      = app->stack_pane;
    const TbStackView_t *v       = tb_stack_view(stack, id);
    TbRect_t             card    = menu_card(app, 100, 24);
    int                  left    = card.x + 2;
    int                  width   = card.w - 4;
    int                  visible = card.h - 6;
    const char *title = app->page == STACK_INPUT ? "Stack literal setting"
        : app->page == STACK_DETAILS ? "Stack row details"
        : app->page == STACK_BOUNDS ? "Declared Stack bounds"
        : "Disable inferior calls session-wide?";

    draw_header(app, title);
    if (app->page == STACK_INPUT) {
        const char *label = app->stack_input == 1
            ? "Window start: literal address or signed frame-0 SP offset"
            : app->stack_input == 2 ? "Requested bytes: 1 to 1024"
            : app->stack_input == 3 ? "Declared low endpoint (inclusive)"
            : "Declared high endpoint (exclusive)";

        menu_paragraph(card, 0, 2, label, TB_CYAN);

        int field = add_control(app, (TbRect_t) {
            left,
            card.y + 3,
            width,
            1
        }, FIELD, 0, id);

        tb_fill((TbRect_t) {
            left,
            card.y + 3,
            width,
            1
        }, field == app->focus ? TB_SELECTED : TB_SURFACE);
        wide_text(card.y + 3, left, width, app->input, 0, field == app->focus);
        menu_paragraph(card, 5, 2,
                       "Applying this setting reads no bytes. Declarations grant no access permission.",
                       TB_MUTED);
        button(app, card.y + card.h - 4, left, 12, "[ Apply ]", INPUT_SUBMIT, 0, id);
    } else if (app->page == STACK_DETAILS || app->page == STACK_GUARD_PAGE) {
        char text[24576];
        if (app->page == STACK_DETAILS) {
            int selected = app->demo.panes[id].row[TB_STACK];
            tb_stack_details(stack, id, selected < 0 ? 0 : (size_t)selected, text, sizeof(text));
        } else {
            (void)snprintf(
                text, sizeof(text),
                "The variable-address query is blocked because GDB's may-call-functions setting is enabled. "
                "Confirming changes may-call-functions to off for the ENTIRE DEBUGGER SESSION, including "
                "Console and other inspectors. The setting will NOT be silently restored. The query "
                "proceeds only after a second GDB query verifies it is off. The no-call guard does not "
                "prevent GDB's internal memory reads, including reference/location/unwind evaluation. Only "
                "the selected names-only picker entry is queried using a controlled C address-of "
                "operation. This establishes an address point, not storage extent, stack membership or "
                "ownership. Cancel leaves the setting unchanged unless a setting command was already "
                "dispatched.");
        }

        TbRect_t content = card;
        ++content.y;
        content.h -= 2;
        if (app->page == STACK_GUARD_PAGE && app->stack_offset == 0) {
            int lines = 0;
            for (const char *at = text; *at;) {
                at += paragraph_chunk(at, width);
                while (*at == ' ')
                    ++at;

                ++lines;
            }

            if (lines + 5 <= card.h) {
                content.y = card.y + (card.h - lines - 5) / 2;
                content.h = lines + 4;

                int row = 0;
                image_review_text(text, content, 0, &row);
                if (v->guard_confirmation) {
                    button(app, content.y + lines + 1, left, width,
                           "[ Disable calls session-wide and query ]", STACK_ACTION, ST_GUARD_CONFIRM, id);
                }

                button(app, content.y + lines + 3, left, 12, "[ Back ]", BACK, 0, id);
                return;
            }
        }

        int row = 0;
        image_review_text(text, content, app->stack_offset, &row);
        if (app->stack_offset > 0)
            button(app, card.y + card.h - 2, left + 15, 12, "Previous", STACK_ACTION, ST_PREVIOUS_PAGE, id);

        if (app->stack_offset + visible < row) {
            button(app, card.y + card.h - 2, left + 30, 10, "Next", STACK_ACTION, ST_NEXT_PAGE, id);
        } else if (app->page == STACK_GUARD_PAGE && v->guard_confirmation) {
            button(app, card.y + card.h - 4, left, width, "[ Disable calls session-wide and query ]",
                   STACK_ACTION, ST_GUARD_CONFIRM, id);
        }
    } else if (app->page == STACK_BOUNDS) {
        char text[768];
        tb_stack_bounds(stack, id, text, sizeof(text));
        menu_paragraph(
            card, 0, 2,
            "Verified bounds: unknown. Declare a numeric interval for this view/thread lifetime. No access "
            "permission or verified ownership.",
            TB_MUTED);
        (void)snprintf(text, sizeof(text), "Low: 0x%llx (inclusive)", (unsigned long long)app->stack_low);
        button(app, card.y + 3, left, width, text, STACK_ACTION, ST_LOW, id);
        (void)snprintf(text, sizeof(text), "High: 0x%llx (exclusive)", (unsigned long long)app->stack_high);
        button(app, card.y + 4, left, width, text, STACK_ACTION, ST_HIGH, id);
        button(app, card.y + 5, left, width,
               app->stack_upward ? "Growth: upward; declared start = low"
                   : "Growth: downward; declared start = high",
               STACK_ACTION, ST_DIRECTION, id);
        button(app, card.y + card.h - (card.h >= 15 ? 6 : 4), left, 14, "[ Declare ]", STACK_ACTION,
               ST_DECLARE, id);
        button(app, card.y + card.h - (card.h >= 15 ? 4 : 3), left, 22, "[ Remove declaration ]",
               STACK_ACTION, ST_UNDECLARE, id);
    }

    button(app, card.y + card.h - 2, left, 12, "[ Back ]", BACK, 0, id);
}


/* Action fields follow the same kind/value/pane contract as button(). */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static void popup_item(App_t *app, const char *label, ControlKind_e kind, int value, int pane)
{
    if (app->popup.count >= (int)(sizeof(app->popup.items) / sizeof(app->popup.items[0])))
        return;

    PopupItem_t *item = &app->popup.items[app->popup.count++];
    *item = (PopupItem_t) {0};
    (void)snprintf(item->label, sizeof(item->label), "%s", label);
    item->kind  = kind;
    item->value = value;
    item->pane  = pane;
    Control_t control = {
        .kind  = kind,
        .value = value,
        .pane  = pane
    };
    item->shortcut = action_shortcut(control);
    for (int i = 0; item->shortcut && i < TB_BIND_COUNT; ++i) {
        if (app->preferences.keys[i] == item->shortcut)
            item->shortcut = 0;
    }
    item->unavailable = action_unavailable(app, control);
}


static const char *symbol_outcome(TbSymbolOutcome_e outcome)
{
    static const char *const names[] = {
        "pending", "ready", "unsupported", "cancelled", "stale", "resource exhausted", "malformed", "failed"};

    return (unsigned)outcome < sizeof(names) / sizeof(names[0]) ? names[outcome] : "unavailable";
}


static SymbolPane_t *symbol_pane(App_t *app, int pane)
{
    if (pane < 0 || pane >= TB_MAX_PANES || !app->symbols.browser)
        return NULL;
    if (app->symbols.panes[pane])
        return app->symbols.panes[pane];
    if (!tb_symbol_budget_reserve(&app->symbols.storage, sizeof(SymbolPane_t)))
        return NULL;

    SymbolPane_t *state = calloc(1, sizeof(*state));
    if (!state) {
        (void)tb_symbol_budget_release(&app->symbols.storage, sizeof(*state));
        return NULL;
    }
    TbSymbolSearchRequest_t defaults;
    tb_symbol_search_defaults(&defaults);
    state->pane_identity            = app->layout.identities[pane];
    state->revision                 = 1;
    state->bind_outcome             = TB_SYMBOL_UNSUPPORTED;
    state->draft.selected           = app->symbols.selected;
    state->draft.origin             = TB_SYMBOL_COMPANION_ORIGIN_ALL;
    state->draft.filters.kinds      = defaults.kinds;
    state->draft.filters.roles      = defaults.roles;
    state->draft.filters.provenance = defaults.provenance;
    state->draft.filters.origins    = defaults.origins;
    state->draft.filters.name.mode  = TB_SYMBOL_MATCH_SUBSTRING;
    state->draft.filters.path.mode  = TB_SYMBOL_MATCH_SUBSTRING;
    app->symbols.panes[pane]        = state;

    return state;
}


static bool symbol_preview(const App_t *app, int pane)
{
    return pane >= 0 && pane < TB_MAX_PANES && app->symbols.panes[pane] &&
           app->symbols.panes[pane]->preview &&
           app->demo.panes[pane].tabs[app->demo.panes[pane].active] == TB_SOURCE;
}


static void symbol_note(App_t *app, const char *text)
{
    popup_item(app, text, MENU_NOTE, 0, app->symbols.pane);
}


static void symbol_menu_item(App_t *app, const char *text, SymbolAction_e action)
{
    popup_item(app, text, SYMBOL_ACTION, action, app->symbols.pane);
}


/* Byte summaries are escaped before rendering. Original lengths and coordinates
 * remain available in Details; display text never becomes an action argument. */
static void symbol_text(char *target, size_t capacity, TbSymbolMatchText_t text, size_t offset)
{
    if (offset > text.bytes)
        offset = text.bytes;
    size_t count = text.bytes - offset;
    if (count > 256)
        count = 256;
    tb_code_safe(target, capacity, count ? (const char *)text.data + offset : "", count);
}


static void prepare_symbol_pane(App_t *app, int index, TbRect_t rect)
{
    if (index < 0 || index >= TB_MAX_PANES)
        return;
    int height                    = rect.h - body_top(app, index) - 1;
    app->body_width[index]        = rect.w - 3;
    app->horizontal_scroll[index] = (TbScroll_t) {0};
    TbSourcePreviewView_t source;
    if (symbol_preview(app, index) &&
        tb_symbol_browser_source_view(app->symbols.browser, (size_t)index, &source)) {
        int      columns = source.columns > INT_MAX ? INT_MAX : (int)source.columns;
        int      visible = rect.w - 10;
        TbRect_t track   = pane_scrollbar_track(app, index, true);
        app->horizontal_scroll[index] =
            tb_scrollbar_layout(axis_scroll(columns, visible, app->horizontal[index][TB_SOURCE]), track.w);
        app->horizontal[index][TB_SOURCE] = app->horizontal_scroll[index].offset;
        if (columns > visible)
            height = height > 1 ? height - 2 : 0;
    }
    resize_viewport(app, index, height > 0 ? height : 0);
}


static void draw_symbol_pane(App_t *app, int index, TbRect_t rect)
{
    if (index < 0 || index >= TB_MAX_PANES)
        return;
    TbDemoPane_t *pane   = &app->demo.panes[index];
    SymbolPane_t *state  = app->symbols.panes[index];
    bool          source = symbol_preview(app, index);
    int           top    = source ? 2 : 3;
    int           height = app->body_height[index];

    if (source) {
        TbSourcePreviewView_t preview;
        if (!tb_symbol_browser_source_view(app->symbols.browser, (size_t)index, &preview)) {
            tb_text(rect.y + 1, rect.x + 1, rect.w - 2, TB_ORANGE, 0,
                    tb_symbol_browser_source_error(app->symbols.browser, (size_t)index));
        } else {
            char header[256];
            (void)snprintf(
                header, sizeof(header), "%s | %s%s%s | line %llu | %s",
                preview.historical ? "HISTORICAL" : "OFFLINE SOURCE",
                preview.correspondence == TB_SYMBOL_SOURCE_CHECK_MATCH      ? "MD5 matches displayed bytes"
                : preview.correspondence == TB_SYMBOL_SOURCE_CHECK_MISMATCH ? "MD5 MISMATCH"
                                                                            : "recorded, unverified",
                preview.raw.complete ? "" : " | byte limit", preview.line_limit ? " | line limit" : "",
                (unsigned long long)preview.selected_line,
                symbol_outcome(tb_symbol_browser_source_outcome(app->symbols.browser, (size_t)index)));
            tb_text(rect.y + 1, rect.x + 1, rect.w - 2,
                    preview.correspondence == TB_SYMBOL_SOURCE_CHECK_MISMATCH ? TB_ORANGE : TB_MUTED, 0,
                    header);
            TbScroll_t scroll = workspace_scroll(app, pane, height);
            for (int i = 0; i < height && i + scroll.offset < scroll.total; ++i) {
                TbSymbolMatchText_t line;
                if (!tb_symbol_browser_source_text(app->symbols.browser,
                                                   (TbSymbolBrowserPosition_t) {
                                                       .pane = (size_t)index,
                                                       .item = (size_t)(i + scroll.offset),
                                                   },
                                                   &line))
                    continue;
                size_t offset = (size_t)app->horizontal[index][TB_SOURCE];
                if (offset > line.bytes)
                    offset = line.bytes;
                const char *text = (const char *)line.data + offset;
                char        number[24];
                (void)snprintf(number, sizeof(number), "%6d ", i + scroll.offset + 1);
                attr_t selected = pane->row[TB_SOURCE] == i + scroll.offset ? A_REVERSE : 0;
                tb_text(rect.y + top + i, rect.x + 1, 7, TB_MUTED, selected, number);
                tb_text(rect.y + top + i, rect.x + 8, rect.w - 10, TB_PANEL, selected, text);
            }
        }
        button(app, rect.y + rect.h - 1, rect.x + 1, rect.w > 20 ? 18 : rect.w - 2, " Source options ",
               SYMBOL_ACTION, SYMBOL_SOURCE_OPTIONS, index);
        return;
    }

    char                draft[1100];
    char                header[1200];
    TbSymbolMatchText_t name = {
        .data  = (const unsigned char *)(state ? state->name : ""),
        .bytes = state ? strlen(state->name) : 0,
    };
    symbol_text(draft, sizeof(draft), name, 0);
    (void)snprintf(header, sizeof(header), "Draft: %s%s", *draft ? draft : "<empty browse>",
                   name.bytes > 256 ? " [summary]" : "");
    button(app, rect.y + 1, rect.x + 1, rect.w - 2, header, SYMBOL_ACTION, SYMBOL_NAME, index);

    TbSymbolMergedView_t window;
    bool                 historical;
    bool available = tb_symbol_browser_view(app->symbols.browser, (size_t)index, &window, &historical);
    if (available) {
        (void)snprintf(header, sizeof(header), "%s | %llu-%llu / %llu | %s",
                       historical ? "HISTORICAL" : "RETAINED METADATA",
                       (unsigned long long)(window.end > window.begin ? window.begin + 1 : 0),
                       (unsigned long long)window.end, (unsigned long long)window.total,
                       symbol_outcome(tb_symbol_browser_query_outcome(app->symbols.browser, (size_t)index)));
    } else {
        (void)snprintf(header, sizeof(header), "Search explicitly | %s",
                       symbol_outcome(tb_symbol_browser_query_outcome(app->symbols.browser, (size_t)index)));
    }
    tb_text(rect.y + 2, rect.x + 1, rect.w - 2, TB_MUTED, 0, header);
    TbScroll_t scroll = workspace_scroll(app, pane, height);
    for (int i = 0; i < height && i + scroll.offset < scroll.total; ++i) {
        TbSymbolWindowRow_t  row;
        TbSymbolWindowView_t scope;
        size_t               member;
        if (!tb_symbol_browser_row(app->symbols.browser,
                                   (TbSymbolBrowserPosition_t) {
                                       .pane = (size_t)index,
                                       .item = (size_t)(i + scroll.offset),
                                   },
                                   &member, &scope, &row))
            continue;
        int  field = row.fields[TB_SYMBOL_INDEX_QUALIFIED].available ? TB_SYMBOL_INDEX_QUALIFIED
                     : row.fields[TB_SYMBOL_INDEX_NAME].available    ? TB_SYMBOL_INDEX_NAME
                                                                     : TB_SYMBOL_INDEX_LINKAGE;
        char label[1100];
        char path[1100];
        symbol_text(label, sizeof(label), row.fields[field].text, 0);
        symbol_text(path, sizeof(path), row.fields[TB_SYMBOL_INDEX_SOURCE_PATH].text, 0);
        char text[2400];
        (void)snprintf(text, sizeof(text), "%s%s | %s%s:%llu | %s C%llu S%llu +0x%llx",
                       *label ? label : "<unnamed>", row.fields[field].truncated ? " [truncated]" : "", path,
                       row.source_ambiguous    ? " [ambiguous]"
                       : row.source_incomplete ? " [partial]"
                                               : "",
                       (unsigned long long)row.line,
                       row.identity.kind == TB_SYMBOL_RECORD_DIE      ? "DIE"
                       : row.identity.kind == TB_SYMBOL_RECORD_SYMTAB ? "symtab"
                                                                      : "dynsym",
                       (unsigned long long)row.identity.content_id,
                       (unsigned long long)row.identity.section_index,
                       (unsigned long long)row.identity.record_offset);
        size_t offset = (size_t)app->horizontal[index][TB_SYMBOLS];
        size_t bytes  = strlen(text);
        if (offset > bytes)
            offset = bytes;
        tb_text(rect.y + top + i, rect.x + 1, rect.w - 3, historical ? TB_MUTED : TB_PANEL,
                pane->row[TB_SYMBOLS] == i + scroll.offset ? A_REVERSE : 0, text + offset);
    }
    int                  y         = rect.y + rect.h - 1;
    const char *const    labels[]  = {" Search ", " Options ", " < ", " > "};
    const SymbolAction_e actions[] = {SYMBOL_SEARCH, SYMBOL_OPTIONS, SYMBOL_PREVIOUS, SYMBOL_NEXT};
    int                  x         = rect.x + 1;
    for (size_t i = 0; i < 4; ++i) {
        int width = (int)strlen(labels[i]);
        if (x + width > rect.x + rect.w - 1)
            break;
        button(app, y, x, width, labels[i], SYMBOL_ACTION, actions[i], index);
        x += width;
    }
}


static const char *symbol_name_status(uint64_t status)
{
    static const char *const names[] = {
        "pending",     "ready",     "partial",          "missing dependency",  "unsupported",
        "conflicting", "malformed", "resource failure", "operational failure", "invalid",
        "cancelled"};

    return status < sizeof(names) / sizeof(names[0]) ? names[status] : "unavailable";
}


static const char *symbol_signature_status(uint64_t status)
{
    static const char *const names[] = {"pending",
                                        "ready",
                                        "partial",
                                        "unsupported",
                                        "conflicting",
                                        "missing dependency",
                                        "malformed",
                                        "resource failure",
                                        "operational failure",
                                        "invalid",
                                        "cancelled"};

    return status < sizeof(names) / sizeof(names[0]) ? names[status] : "unavailable";
}


static const char *symbol_source_status(uint64_t status)
{
    static const char *const names[] = {"pending",          "ready",
                                        "partial",          "absent",
                                        "conflicting",      "missing dependency",
                                        "unsupported",      "malformed",
                                        "resource failure", "operational failure",
                                        "invalid",          "cancelled"};

    return status < sizeof(names) / sizeof(names[0]) ? names[status] : "unavailable";
}


static void symbol_detail_choices(App_t *app)
{
    int pane = app->symbols.pane;
    if (app->symbols.detail_section == 9) {
        SymbolPane_t             *state    = app->symbols.panes[pane];
        TbSymbolBrowserArtifact_t artifact = {0};
        bool                      found    = false;
        for (size_t i = 0; state && i < tb_symbol_browser_count(app->symbols.browser); ++i) {
            if (tb_symbol_browser_artifact(app->symbols.browser, i, &artifact) &&
                artifact.context == state->draft.selected) {
                found = true;
                break;
            }
        }
        if (!found) {
            symbol_note(app, "Selected context is closed or unavailable; reopening does not retarget it.");
            return;
        }
        char text[160];
        (void)snprintf(text, sizeof(text), "Context %llu; %llu admitted bytes; %s",
                       (unsigned long long)artifact.context, (unsigned long long)artifact.bytes,
                       symbol_outcome(artifact.outcome));
        symbol_note(app, text);
        symbol_note(app, "Frozen retained bytes; atomic source-acquisition coherence remains unproven.");
        if (artifact.limitations)
            symbol_note(
                app,
                "Section-name/role coverage is limited. Search coverage applies only to examined scopes.");
        size_t length = strlen(artifact.origin);
        size_t offset = app->symbols.detail_byte < length ? app->symbols.detail_byte : length;
        size_t end    = length - offset > SYMBOL_TEXT_PAGE ? offset + SYMBOL_TEXT_PAGE : length;
        (void)snprintf(text, sizeof(text), "Complete origin bytes %zu-%zu / %zu", offset, end, length);
        symbol_note(app, text);
        while (offset < end) {
            size_t bytes = end - offset;
            if (bytes > SYMBOL_TEXT_ROW)
                bytes = SYMBOL_TEXT_ROW;
            tb_code_safe(text, sizeof(text), artifact.origin + offset, bytes);
            symbol_note(app, text);
            offset += bytes;
        }
        if (app->symbols.detail_byte)
            symbol_menu_item(app, "Previous origin page", SYMBOL_TEXT_PREVIOUS);
        if (end < length)
            symbol_menu_item(app, "Next origin page", SYMBOL_TEXT_NEXT);
        return;
    }
    if (app->symbols.detail_section == 8) {
        char text[160];
        symbol_menu_item(app, "Section: Captured inventory coverage (cycle)", SYMBOL_SECTION);
        TbSymbolDiscoveryReceipt_t receipt;
        size_t                     member = app->symbols.detail_item;
        if (!tb_symbol_browser_coverage(app->symbols.browser,
                                        (TbSymbolBrowserPosition_t) {
                                            .pane = (size_t)pane,
                                            .item = member,
                                        },
                                        &receipt)) {
            symbol_note(app,
                        "No current coverage receipt for this member; empty/historical/unavailable scope.");
        } else {
            (void)snprintf(text, sizeof(text),
                           "Member %zu: C%llu content %llu | origin %u provider %u records %llu", member + 1,
                           (unsigned long long)receipt.capture.context,
                           (unsigned long long)receipt.capture.content, receipt.origin, receipt.provenance,
                           (unsigned long long)receipt.records);
            symbol_note(app, text);
            (void)snprintf(text, sizeof(text),
                           "DWARF: %zu/%zu scopes unsupported; %zu available, %zu unsupported units",
                           receipt.dwarf.sources.unsupported_scopes, receipt.dwarf.sources.scopes,
                           receipt.dwarf.sources.available_units, receipt.dwarf.sources.unsupported_units);
            symbol_note(app, text);
            (void)snprintf(text, sizeof(text),
                           "%zu dependent units; %zu unsupported records; partial names %zu, Sources %zu",
                           receipt.dwarf.sources.dependent_units, receipt.dwarf.unsupported_records,
                           receipt.dwarf.partial_names, receipt.dwarf.partial_sources);
            symbol_note(app, text);
            (void)snprintf(text, sizeof(text),
                           "ELF: %llu tables validated, %llu unsupported; %llu unsupported entries",
                           (unsigned long long)receipt.elf.validated_tables,
                           (unsigned long long)receipt.elf.unsupported_tables,
                           (unsigned long long)receipt.elf.unsupported_entries);
            symbol_note(app, text);
            symbol_note(
                app,
                "Coverage applies to these examined scopes; it never implies artifact-wide completeness.");
            TbSymbolDiscoveryReceipt_t next;
            if (member && member < SIZE_MAX)
                symbol_menu_item(app, "Previous inventory", SYMBOL_ITEM_PREVIOUS);
            if (member < SIZE_MAX && tb_symbol_browser_coverage(app->symbols.browser,
                                                                (TbSymbolBrowserPosition_t) {
                                                                    .pane = (size_t)pane,
                                                                    .item = member + 1,
                                                                },
                                                                &next))
                symbol_menu_item(app, "Next inventory", SYMBOL_ITEM_NEXT);
        }
        return;
    }
    TbSymbolDetailView_t detail;
    bool                 historical;
    if (!tb_symbol_browser_detail_view(app->symbols.browser, (size_t)pane, &detail, &historical)) {
        symbol_note(app,
                    symbol_outcome(tb_symbol_browser_detail_outcome(app->symbols.browser, (size_t)pane)));
        return;
    }
    char text[160];
    (void)snprintf(text, sizeof(text), "%s | context %llu content %llu | %s",
                   historical ? "HISTORICAL" : "METADATA ONLY", (unsigned long long)detail.capture.context,
                   (unsigned long long)detail.record.content_id,
                   symbol_outcome(tb_symbol_browser_detail_outcome(app->symbols.browser, (size_t)pane)));
    symbol_note(app, text);
    (void)snprintf(text, sizeof(text), "Physical kind %u; section %llu", detail.record.kind,
                   (unsigned long long)detail.record.section_index);
    symbol_note(app, text);
    (void)snprintf(text, sizeof(text), "Unit 0x%llx; record 0x%llx",
                   (unsigned long long)detail.record.unit_offset,
                   (unsigned long long)detail.record.record_offset);
    symbol_note(app, text);
    static const char *const sections[] = {"Overview",
                                           "Ordinary name",
                                           "Qualified name",
                                           "Raw linkage name",
                                           "Descriptive signature",
                                           "Source derivations",
                                           "Relationships",
                                           "Concrete inline references (selected CU)",
                                           "Captured inventory coverage"};
    int                      section    = app->symbols.detail_section;
    (void)snprintf(text, sizeof(text), "Section: %s (cycle)", sections[section]);
    symbol_menu_item(app, text, SYMBOL_SECTION);
    TbSymbolMatchText_t field = {0};
    size_t              count = 0;
    size_t              item  = app->symbols.detail_item;
    if (section >= 1 && section <= 4) {
        field = detail.fields[section - 1];
    } else if (section == 5) {
        count = detail.sources;
        TbSymbolDetailSource_t source;
        if (tb_symbol_browser_detail_source(app->symbols.browser,
                                            (TbSymbolBrowserPosition_t) {
                                                .pane = (size_t)pane,
                                                .item = item,
                                            },
                                            &source)) {
            field = source.path;
            (void)snprintf(text, sizeof(text), "Source %zu/%zu line %llu column %llu derivation %llu%s%s",
                           item + 1, count, (unsigned long long)source.line,
                           (unsigned long long)source.column, (unsigned long long)source.derivation,
                           source.ambiguous ? " ambiguous" : "", source.partial ? " partial" : "");
            symbol_note(app, text);
            (void)snprintf(text, sizeof(text), "Metadata %s; %s", symbol_source_status(source.status),
                           source.md5_available ? "recorded MD5 available" : "no recorded MD5");
            symbol_note(app, text);
            (void)snprintf(text, sizeof(text), "Owner content %llu; section %llu",
                           (unsigned long long)source.owner.content_id,
                           (unsigned long long)source.owner.section_index);
            symbol_note(app, text);
            (void)snprintf(text, sizeof(text), "Owner unit 0x%llx; record 0x%llx",
                           (unsigned long long)source.owner.unit_offset,
                           (unsigned long long)source.owner.record_offset);
            symbol_note(app, text);
            symbol_menu_item(app, "Browse this exact recorded source (local file access)", SYMBOL_SOURCE);
            symbol_menu_item(app, "Browse with explicitly reviewed local file mapping...", SYMBOL_MAPPING);
        }
    } else if (section == 6) {
        count = detail.relationships;
        TbSymbolDetailRelation_t relation;
        if (tb_symbol_browser_detail_relation(app->symbols.browser,
                                              (TbSymbolBrowserPosition_t) {
                                                  .pane = (size_t)pane,
                                                  .item = item,
                                              },
                                              &relation)) {
            (void)snprintf(text, sizeof(text), "Relationship %zu/%zu kind %u", item + 1, count,
                           relation.kind);
            symbol_note(app, text);
            (void)snprintf(text, sizeof(text), "From C%llu S%llu U%llx R%llx",
                           (unsigned long long)relation.source.content_id,
                           (unsigned long long)relation.source.section_index,
                           (unsigned long long)relation.source.unit_offset,
                           (unsigned long long)relation.source.record_offset);
            symbol_note(app, text);
            (void)snprintf(text, sizeof(text), "To C%llu S%llu U%llx R%llx",
                           (unsigned long long)relation.target.content_id,
                           (unsigned long long)relation.target.section_index,
                           (unsigned long long)relation.target.unit_offset,
                           (unsigned long long)relation.target.record_offset);
            symbol_note(app, text);
        }
    } else if (section == 8) {
        return;
    } else if (section == 7) {
        count = detail.inline_instances;
        TbSymbolDetailInline_t instance;
        if (tb_symbol_browser_detail_inline(app->symbols.browser,
                                            (TbSymbolBrowserPosition_t) {
                                                .pane = (size_t)pane,
                                                .item = item,
                                            },
                                            &instance)) {
            (void)snprintf(text, sizeof(text), "Instance %zu/%zu C%llu S%llu U%llx R%llx", item + 1, count,
                           (unsigned long long)instance.record.content_id,
                           (unsigned long long)instance.record.section_index,
                           (unsigned long long)instance.record.unit_offset,
                           (unsigned long long)instance.record.record_offset);
            symbol_note(app, text);
            (void)snprintf(text, sizeof(text), "Parent R%llx; origin R%llx (%s)",
                           (unsigned long long)instance.parent.record_offset,
                           (unsigned long long)instance.origin.record_offset,
                           instance.origin_available ? "available" : "unresolved");
            symbol_note(app, text);
            (void)snprintf(text, sizeof(text), "Call file/line/column: %llu/%llu/%llu | statuses %u/%u/%u",
                           (unsigned long long)instance.coordinates[0],
                           (unsigned long long)instance.coordinates[1],
                           (unsigned long long)instance.coordinates[2], instance.status[0],
                           instance.status[1], instance.status[2]);
            symbol_note(app, text);
        }
        symbol_note(app,
                    detail.flags & (unsigned)TB_SYMBOL_DETAIL_INLINE_EXAMINED
                        ? "Exact references in selected compilation unit; no standalone entry-point claim."
                        : "Inline inventory not examined / unsupported.");
    } else {
        static const char *const kinds[] = {"other", "function", "data", "inline instance"};
        static const char *const roles[] = {"other", "definition", "declaration", "inline instance"};
        (void)snprintf(
            text, sizeof(text), "%s; %s",
            (unsigned)detail.kind < sizeof(kinds) / sizeof(kinds[0]) ? kinds[detail.kind] : "unknown kind",
            (unsigned)detail.role < sizeof(roles) / sizeof(roles[0]) ? roles[detail.role] : "unknown role");
        symbol_note(app, text);
        (void)snprintf(text, sizeof(text), "Names: %s",
                       detail.record.kind == TB_SYMBOL_RECORD_DIE ? symbol_name_status(detail.name_status)
                                                                  : "ELF linkage only");
        symbol_note(app, text);
        (void)snprintf(text, sizeof(text), "Signature: %s",
                       detail.record.kind == TB_SYMBOL_RECORD_DIE
                           ? (detail.kind == TB_SYMBOL_ENTITY_FUNCTION
                                  ? symbol_signature_status(detail.signature_status) : "not applicable")
                           : "not provided by ELF");
        symbol_note(app, text);
        (void)snprintf(text, sizeof(text), "Source: %s",
                       detail.record.kind == TB_SYMBOL_RECORD_DIE ? symbol_source_status(detail.source_status)
                                                                  : "not provided by ELF");
        symbol_note(app, text);
        (void)snprintf(text, sizeof(text), "%zu source derivations, %zu relationships, %zu inline references",
                       detail.sources, detail.relationships, detail.inline_instances);
        symbol_note(app, text);
        int                  selected = app->demo.panes[pane].row[TB_SYMBOLS];
        TbSymbolWindowRow_t  row;
        TbSymbolWindowView_t scope;
        size_t               member;
        if (selected >= 0 &&
            tb_symbol_browser_row(app->symbols.browser,
                                  (TbSymbolBrowserPosition_t) {
                                      .pane = (size_t)pane,
                                      .item = (size_t)selected,
                                  },
                                  &member, &scope, &row) &&
            scope.cursor.capture.context == detail.capture.context &&
            tb_symbol_record_equal(&row.identity, &detail.record)) {
            (void)snprintf(text, sizeof(text), "Matched fields:%s%s%s",
                           row.matched_fields & (unsigned)TB_SYMBOL_SEARCH_NAME ? " ordinary" : "",
                           row.matched_fields & (unsigned)TB_SYMBOL_SEARCH_QUALIFIED ? " qualified" : "",
                           row.matched_fields & (unsigned)TB_SYMBOL_SEARCH_LINKAGE ? " linkage" : "");
            symbol_note(app, text);
        }
        symbol_note(
            app, "Names/signatures do not prove expression selection, runtime mapping or access permission.");
    }
    if (count > 1) {
        symbol_menu_item(app, "Previous item", SYMBOL_ITEM_PREVIOUS);
        symbol_menu_item(app, "Next item", SYMBOL_ITEM_NEXT);
    }
    if (section >= 1 && section <= 5) {
        size_t offset = app->symbols.detail_byte;
        if (offset > field.bytes)
            offset = field.bytes;
        (void)snprintf(
            text, sizeof(text), "Raw bytes %zu-%zu / %zu (escaped, no truncation of retained field)", offset,
            field.bytes - offset > SYMBOL_TEXT_PAGE ? offset + SYMBOL_TEXT_PAGE : field.bytes, field.bytes);
        symbol_note(app, text);
        for (unsigned i = 0; i < 16 && offset < field.bytes; ++i) {
            size_t bytes = field.bytes - offset;
            if (bytes > SYMBOL_TEXT_ROW)
                bytes = SYMBOL_TEXT_ROW;
            tb_code_safe(text, sizeof(text), (const char *)field.data + offset, bytes);
            symbol_note(app, text);
            offset += bytes;
        }
        if (app->symbols.detail_byte)
            symbol_menu_item(app, "Previous text page", SYMBOL_TEXT_PREVIOUS);
        if (offset < field.bytes)
            symbol_menu_item(app, "Next text page", SYMBOL_TEXT_NEXT);
    }
}


static void symbol_choices(App_t *app)
{
    int           pane  = app->symbols.pane;
    SymbolPane_t *state = symbol_pane(app, pane);
    if (!state) {
        symbol_note(app, "Symbol Engine unavailable: frontend budget exhausted.");
        return;
    }
    if (app->page == SYMBOL_DETAILS) {
        (void)snprintf(app->popup.title, sizeof(app->popup.title), "Native symbol details");
        symbol_detail_choices(app);
    } else if (app->page == SYMBOL_ARTIFACTS) {
        (void)snprintf(app->popup.title, sizeof(app->popup.title), "Open artifacts (frozen bytes)");
        size_t count = tb_symbol_browser_count(app->symbols.browser);
        for (size_t i = app->symbols.artifact_page; i < count && i < app->symbols.artifact_page + 8; ++i) {
            TbSymbolBrowserArtifact_t artifact;
            if (!tb_symbol_browser_artifact(app->symbols.browser, i, &artifact))
                continue;
            char escaped[1100];
            symbol_text(escaped, sizeof(escaped),
                        (TbSymbolMatchText_t) {
                            .data  = (const unsigned char *)artifact.origin,
                            .bytes = strlen(artifact.origin),
                        },
                        0);
            char label[160];
            (void)snprintf(label, sizeof(label), "%sC%llu %lluB %s | %.90s",
                           artifact.primary                            ? "companion "
                           : artifact.context == state->draft.selected ? "* "
                                                                       : "",
                           (unsigned long long)artifact.context, (unsigned long long)artifact.bytes,
                           artifact.state == TB_SYMBOL_BROWSER_OPEN          ? "open"
                           : artifact.state == TB_SYMBOL_BROWSER_OPENING     ? "opening"
                           : artifact.state == TB_SYMBOL_BROWSER_UNAVAILABLE ? "invalid backing"
                           : artifact.state == TB_SYMBOL_BROWSER_BLOCKED     ? "cleanup blocked"
                                                                             : "closing",
                           escaped);
            popup_item(app, label, SYMBOL_ACTION, SYMBOL_SELECT, (int)i);
        }
        if (!count)
            symbol_note(app, "No artifacts. Open explicitly; changing tabs never discovers files.");
        symbol_menu_item(app, "Open artifact...", SYMBOL_OPEN);
        symbol_menu_item(app, "Close selected primary and its companion", SYMBOL_CLOSE);
        symbol_menu_item(app, "Discover local GNU companion...", SYMBOL_DISCOVER);
        symbol_menu_item(app, "Attach selected companion path (debuglink CRC)...", SYMBOL_ATTACH);
        symbol_menu_item(app, "Attach selected companion path (build-ID)...", SYMBOL_ATTACH_ID);
        symbol_menu_item(app, "Selected artifact: complete origin and limits", SYMBOL_ARTIFACT_INFO);
        symbol_menu_item(app, "Detach selected primary's companion", SYMBOL_DETACH);
        symbol_menu_item(app, "Cancel artifact Open", SYMBOL_OPEN_CANCEL);
        symbol_menu_item(app, "Cancel companion operation", SYMBOL_COMPANION_CANCEL);
        symbol_menu_item(app, "Explicitly restart failed helper (no automatic retry)", SYMBOL_RESTART);
        symbol_menu_item(app, "Retry selected artifact cleanup", SYMBOL_CLEANUP);
        symbol_menu_item(app, "Retry blocked Source backing cleanup", SYMBOL_SOURCE_CLEANUP);
        if (app->symbols.artifact_page)
            symbol_menu_item(app, "Previous artifacts", SYMBOL_ARTIFACT_PREVIOUS);
        if (app->symbols.artifact_page + 8 < count)
            symbol_menu_item(app, "Next artifacts", SYMBOL_ARTIFACT_NEXT);
        symbol_note(app, tb_symbol_browser_status(app->symbols.browser));
    } else if (symbol_preview(app, pane)) {
        (void)snprintf(app->popup.title, sizeof(app->popup.title), "Offline Source");
        symbol_note(app,
            "Recorded source bytes; compiled-location actions require an independent qualified profile.");
        symbol_menu_item(app, "Toggle exact compiled breakpoint set at selected row", SYMBOL_BREAKPOINT);
        symbol_menu_item(app, "Run to exact compiled set at selected row", SYMBOL_RUN_TO);
        symbol_menu_item(app, "Managed native breakpoint status and retirement", SYMBOL_NATIVE_BREAKS);
        TbSourcePreviewView_t preview;
        if (tb_symbol_browser_source_view(app->symbols.browser, (size_t)pane, &preview)) {
            symbol_note(
                app, preview.correspondence == TB_SYMBOL_SOURCE_CHECK_MATCH
                         ? "Recorded MD5 matches the exact complete retained source bytes."
                     : preview.correspondence == TB_SYMBOL_SOURCE_CHECK_MISMATCH
                         ? "SOURCE CHECKSUM MISMATCH: displayed bytes differ from the compiled file record."
                         : "Recorded Source browsing: displayed-byte correspondence is unverified.");
            if (!preview.raw.complete || preview.line_limit)
                symbol_note(app, "Source display is limited by the existing byte/line ceilings.");
            char text[160];
            (void)snprintf(
                text, sizeof(text), "Context %llu; content %llu; source snapshot %llu; %zu raw bytes",
                (unsigned long long)preview.artifact.context, (unsigned long long)preview.record.content_id,
                (unsigned long long)preview.raw.identity, preview.raw.bytes);
            symbol_note(app, text);
            size_t length = strlen(preview.local_path);
            size_t offset = app->symbols.detail_byte < length ? app->symbols.detail_byte : length;
            size_t end    = length - offset > SYMBOL_TEXT_PAGE ? offset + SYMBOL_TEXT_PAGE : length;
            (void)snprintf(text, sizeof(text), "Complete local path bytes %zu-%zu / %zu", offset, end,
                           length);
            symbol_note(app, text);
            while (offset < end) {
                size_t bytes = end - offset;
                if (bytes > SYMBOL_TEXT_ROW)
                    bytes = SYMBOL_TEXT_ROW;
                tb_code_safe(text, sizeof(text), preview.local_path + offset, bytes);
                symbol_note(app, text);
                offset += bytes;
            }
            if (app->symbols.detail_byte)
                symbol_menu_item(app, "Previous path page", SYMBOL_TEXT_PREVIOUS);
            if (end < length)
                symbol_menu_item(app, "Next path page", SYMBOL_TEXT_NEXT);
        }
        symbol_note(app, tb_symbol_browser_source_error(app->symbols.browser, (size_t)pane));
        symbol_menu_item(app, "Cancel pending Source work", SYMBOL_SOURCE_CANCEL);
        symbol_menu_item(app, "Retry Source backing cleanup", SYMBOL_SOURCE_CLEANUP);
        symbol_menu_item(app, "Close offline Source preview", SYMBOL_RETURN);
    } else {
        (void)snprintf(app->popup.title, sizeof(app->popup.title), "Symbols: draft query controls");
        symbol_menu_item(app, "Artifacts: Open / Close / companions / recovery", SYMBOL_ARTIFACT_LIST);
        symbol_menu_item(app, "Selected data to native Watch intent (no read)", SYMBOL_WATCH);
        symbol_menu_item(app, "Selected data to Memory draft (no access)", SYMBOL_MEMORY);
        symbol_menu_item(app, "Add exact selected code breakpoint intent", SYMBOL_CODE_BREAK);
        symbol_menu_item(app, "Disassemble exact selected standalone code location", SYMBOL_CODE_VIEW);
        symbol_menu_item(app, "Bind selected image to stopped native process (no target access)", SYMBOL_BIND);
        symbol_menu_item(app, "Edit name query (Enter commits Search)...", SYMBOL_NAME);
        symbol_menu_item(app, "Edit source-path filter (does not search)...", SYMBOL_PATH);
        char              label[160];
        const char *const modes[] = {"Exact", "Prefix", "Substring"};
        (void)snprintf(label, sizeof(label), "Matching: %s", modes[state->draft.filters.name.mode]);
        symbol_menu_item(app, label, SYMBOL_MODE);
        symbol_menu_item(app,
                         state->draft.filters.name.ascii_insensitive ? "Case: deterministic ASCII-insensitive"
                                                                     : "Case: sensitive",
                         SYMBOL_CASE);
        symbol_menu_item(app,
                         state->draft.filters.provenance == TB_SYMBOL_SEARCH_DWARF
                             ? "Provider: DWARF (default)"
                             : "Provider: ELF .symtab + .dynsym",
                         SYMBOL_PROVIDER);
        symbol_menu_item(app,
                         state->draft.filters.kinds == 3   ? "Kind: functions + nonlocal data"
                         : state->draft.filters.kinds == 1 ? "Kind: functions"
                                                           : "Kind: nonlocal data",
                         SYMBOL_KIND);
        symbol_menu_item(app,
                         state->draft.filters.roles == 1 ? "Roles: definitions only"
                                                         : "Roles: definitions + declarations (opt-in)",
                         SYMBOL_ROLE);
        symbol_menu_item(app,
                         state->draft.origin == TB_SYMBOL_COMPANION_ORIGIN_ALL ? "Origin: primary + companion"
                         : state->draft.origin == TB_SYMBOL_COMPANION_ORIGIN_PRIMARY
                             ? "Origin: primary only"
                             : "Origin: companion only",
                         SYMBOL_ORIGIN);
        (void)snprintf(label, sizeof(label), "Scope: %s C%llu",
                       state->all ? "All Open (fixed on Search)" : "selected primary",
                       (unsigned long long)state->draft.selected);
        symbol_menu_item(app, label, SYMBOL_SCOPE);
        symbol_menu_item(app, "Search / commit complete draft", SYMBOL_SEARCH);
        symbol_menu_item(app, "Cancel this pane's pending query/details", SYMBOL_CANCEL);
        symbol_menu_item(app, "Details for selected physical record", SYMBOL_DETAIL);
        symbol_menu_item(app, "Captured coverage and limitations", SYMBOL_COVERAGE);
        symbol_menu_item(app, "Reconstruct this captured window (after explicit helper restart)",
                         SYMBOL_RECONSTRUCT);
    }
    symbol_menu_item(app, "Back to workspace", SYMBOL_OPTIONS);
}


static void symbol_edit(App_t *app, int operation, const char *initial)
{
    app->symbols.input = operation;
    size_t count       = mbstowcs(app->input, initial ? initial : "", TB_CODE_PATH);
    if (count == (size_t)-1 || count >= TB_CODE_PATH) {
        app->input[0] = 0;
        status(app, "This path cannot be edited in the current locale; enter a complete local mapping.");
    }
    page(app, SYMBOL_INPUT);
    app->cursor = wcslen(app->input);
}


static void symbol_source_request(App_t *app, const char *mapping)
{
    int                  pane    = app->symbols.pane;
    SymbolPane_t        *state   = symbol_pane(app, pane);
    size_t               ordinal = app->symbols.detail_section == 5 ? app->symbols.detail_item : 0;
    TbSymbolDetailView_t detail;
    bool                 historical;
    if (!state || !tb_symbol_browser_detail_view(app->symbols.browser, (size_t)pane, &detail, &historical) ||
        historical || (app->symbols.detail_section != 5 && detail.sources != 1)) {
        status(app, "Choose one exact Source derivation in Details before browsing.");
        return;
    }
    TbSymbolOutcome_e outcome = tb_symbol_browser_source(app->symbols.browser,
                                                         (TbSymbolBrowserPosition_t) {
                                                             .pane = (size_t)pane,
                                                             .item = ordinal,
                                                         },
                                                         mapping, (size_t)pane);
    if (outcome == TB_SYMBOL_SUCCESS) {
        if (!state->preview) {
            state->source           = 0;
            state->saved_scroll     = app->demo.panes[pane].scroll[TB_SOURCE];
            state->saved_row        = app->demo.panes[pane].row[TB_SOURCE];
            state->saved_horizontal = app->horizontal[pane][TB_SOURCE];
        }
        state->preview = true;
        app->demo.pane = pane;
        tb_demo_view(&app->demo, TB_SOURCE);
        page(app, WORKSPACE);
    }
    status(app, outcome == TB_SYMBOL_SUCCESS ? "Opening recorded Source snapshot through helper..."
                                             : symbol_outcome(outcome));
}


static void symbol_input_submit(App_t *app, const char *text)
{
    int           pane  = app->symbols.pane;
    SymbolPane_t *state = symbol_pane(app, pane);
    if (!state)
        return;
    size_t            bytes   = strlen(text);
    TbSymbolOutcome_e outcome = TB_SYMBOL_SUCCESS;
    if (app->symbols.input == 0) {
        TbSymbolAdmission_e admission = tb_symbol_browser_open(app->symbols.browser, text);
        if (admission != TB_SYMBOL_ADMITTED) {
            status(app, admission == TB_SYMBOL_BUSY ? "Artifact management busy; retry explicitly."
                        : admission == TB_SYMBOL_UNAVAILABLE
                            ? "Helper unavailable; restart explicitly."
                            : "Open requires a complete absolute path and available admission resources.");
            return;
        }
        page(app, WORKSPACE);
        status(app, "Opening artifact through supervised helper...");
        return;
    }
    if (app->symbols.input == 1 || app->symbols.input == 2) {
        if (bytes > TB_SYMBOL_BROWSER_TEXT) {
            status(app, "Query/filter exceeds 1024 raw bytes; nothing was truncated or committed.");
            return;
        }
        char *destination = app->symbols.input == 1 ? state->name : state->path;
        memcpy(destination, text, bytes + 1);
        if (app->symbols.input == 1) {
            symbol_action(app, (Control_t) {
                                   .kind  = SYMBOL_ACTION,
                                   .value = SYMBOL_SEARCH,
                                   .pane  = pane,
                               });
            return;
        }
        page(app, WORKSPACE);
        status(app, "Path-filter draft updated. Search explicitly to commit it.");
        return;
    }
    if (app->symbols.input == 3 || app->symbols.input == 6) {
        outcome = tb_symbol_browser_attach(app->symbols.browser, state->draft.selected, text,
                                           app->symbols.input == 3 ? TB_SYMBOL_COMPANION_BY_DEBUGLINK
                                                                   : TB_SYMBOL_COMPANION_BY_BUILD_ID);
    } else if (app->symbols.input == 4) {
        outcome =
            tb_symbol_browser_discover(app->symbols.browser, state->draft.selected, *text ? text : NULL);
    } else if (app->symbols.input == 5) {
        symbol_source_request(app, text);
        return;
    }
    if (outcome == TB_SYMBOL_SUCCESS)
        page(app, WORKSPACE);
    status(app, outcome == TB_SYMBOL_SUCCESS ? tb_symbol_browser_status(app->symbols.browser)
                                             : symbol_outcome(outcome));
}


static void symbol_action(App_t *app, Control_t control)
{
    const char *unavailable = symbol_unavailable(app, control);
    if (unavailable) {
        status(app, unavailable);
        return;
    }
    if (control.value == SYMBOL_OFFLINE) {
        app->symbols.offline = true;
        app->live            = false;
        app->previewed       = true;
        reset_lower(app);
        app->demo.pane = 0;
        tb_demo_view(&app->demo, TB_SYMBOLS);
        page(app, WORKSPACE);
        status(app, "Offline artifacts: Options > Artifacts > Open. No debugger is started.");
        return;
    }
    if (!app->symbols.browser) {
        status(app, "Symbol Engine unavailable; existing debugger workflows remain available.");
        return;
    }
    int           pane  = control.value == SYMBOL_SELECT ? app->symbols.pane : control.pane;
    SymbolPane_t *state = symbol_pane(app, pane);
    if (!state) {
        status(app, "Symbol pane allocation failed within frontend budget.");
        return;
    }
    app->symbols.pane         = pane;
    TbSymbolOutcome_e outcome = TB_SYMBOL_SUCCESS;
    switch ((SymbolAction_e)control.value) {
    case SYMBOL_BREAKPOINT:
    case SYMBOL_RUN_TO:
        if (native_source_action(app, pane, control.value == SYMBOL_RUN_TO, 0) &&
            app->page != NATIVE_SOURCE_REVIEW)
            page_result(app, WORKSPACE);
        return;
    case SYMBOL_NATIVE_BREAKS:
        app->native_break_page = 0;
        page(app, NATIVE_BREAK_MENU);
        return;
    case SYMBOL_OPTIONS:
        page(app, app->page == SYMBOL_MENU ? WORKSPACE : SYMBOL_MENU);
        return;
    case SYMBOL_SOURCE_OPTIONS:
        app->symbols.detail_byte = 0;
        page(app, SYMBOL_MENU);
        return;
    case SYMBOL_ARTIFACT_LIST:
        page(app, SYMBOL_ARTIFACTS);
        return;
    case SYMBOL_OPEN:
        symbol_edit(app, 0, "");
        return;
    case SYMBOL_NAME:
        symbol_edit(app, 1, state->name);
        return;
    case SYMBOL_PATH:
        symbol_edit(app, 2, state->path);
        return;
    case SYMBOL_ATTACH:
        symbol_edit(app, 3, "");
        return;
    case SYMBOL_ATTACH_ID:
        symbol_edit(app, 6, "");
        return;
    case SYMBOL_DISCOVER:
        symbol_edit(app, 4, "");
        return;
    case SYMBOL_MAPPING:
        symbol_edit(app, 5, "");
        return;
    case SYMBOL_SELECT: {
        TbSymbolBrowserArtifact_t artifact;
        if (control.pane < 0 ||
            !tb_symbol_browser_artifact(app->symbols.browser, (size_t)control.pane, &artifact))
            return;
        state->draft.selected = artifact.primary ? artifact.primary : artifact.context;
        app->symbols.selected = state->draft.selected;
        state->all            = false;
        page(app, SYMBOL_MENU);
        return;
    }
    case SYMBOL_CLOSE:
        if (!tb_symbol_browser_close(app->symbols.browser, state->draft.selected))
            outcome = TB_SYMBOL_STALE;
        break;
    case SYMBOL_RESTART:
        if (!tb_symbol_browser_restart(app->symbols.browser))
            outcome = TB_SYMBOL_OPERATIONAL_FAILURE;
        break;
    case SYMBOL_CLEANUP:
        if (!tb_symbol_browser_retry_cleanup(app->symbols.browser, state->draft.selected))
            outcome = TB_SYMBOL_STALE;
        break;
    case SYMBOL_DETACH:
        outcome = tb_symbol_browser_detach(app->symbols.browser, state->draft.selected);
        break;
    case SYMBOL_SEARCH: {
        if (!state->all && !state->draft.selected) {
            status(app, "Select an open primary artifact first.");
            return;
        }
        TbSymbolBrowserSearch_t query = state->draft;
        query.selected                = state->all ? 0 : query.selected;
        query.filters.name.text       = (TbSymbolMatchText_t) {
            .data  = (const unsigned char *)state->name,
            .bytes = strlen(state->name),
        };
        query.filters.path.text = (TbSymbolMatchText_t) {
            .data  = (const unsigned char *)state->path,
            .bytes = strlen(state->path),
        };
        query.filters.filter_path = state->path[0] != 0;
        outcome                   = tb_symbol_browser_search(app->symbols.browser, (size_t)pane, query);
        if (outcome == TB_SYMBOL_SUCCESS) {
            app->demo.pane = pane;
            tb_demo_view(&app->demo, TB_SYMBOLS);
        }
        break;
    }
    case SYMBOL_MODE:
        state->draft.filters.name.mode = (TbSymbolMatchMode_e)((state->draft.filters.name.mode + 1) % 3);
        return;
    case SYMBOL_CASE:
        state->draft.filters.name.ascii_insensitive = !state->draft.filters.name.ascii_insensitive;
        state->draft.filters.path.ascii_insensitive = state->draft.filters.name.ascii_insensitive;
        return;
    case SYMBOL_PROVIDER:
        state->draft.filters.provenance =
            state->draft.filters.provenance == TB_SYMBOL_SEARCH_DWARF
                ? (unsigned)TB_SYMBOL_SEARCH_SYMTAB | (unsigned)TB_SYMBOL_SEARCH_DYNSYM
                : TB_SYMBOL_SEARCH_DWARF;
        return;
    case SYMBOL_KIND:
        state->draft.filters.kinds = state->draft.filters.kinds == 3   ? 1
                                     : state->draft.filters.kinds == 1 ? 2
                                                                       : 3;
        return;
    case SYMBOL_ROLE:
        state->draft.filters.roles = state->draft.filters.roles == 1 ? 3 : 1;
        return;
    case SYMBOL_ORIGIN:
        state->draft.origin = (TbSymbolCompanionOrigin_e)((state->draft.origin + 1) % 3);
        return;
    case SYMBOL_SCOPE:
        state->all = !state->all;
        return;
    case SYMBOL_PREVIOUS:
    case SYMBOL_NEXT:
    case SYMBOL_RECONSTRUCT: {
        TbSymbolMergedView_t view;
        bool                 historical;
        if (!tb_symbol_browser_view(app->symbols.browser, (size_t)pane, &view, &historical) || historical) {
            outcome = TB_SYMBOL_STALE;
            break;
        }
        uint64_t begin = view.begin;
        if (control.value == SYMBOL_PREVIOUS) {
            if (!begin) {
                outcome = TB_SYMBOL_UNSUPPORTED;
                break;
            }
            begin = begin > TB_SYMBOL_WINDOW_ROWS ? begin - TB_SYMBOL_WINDOW_ROWS : 0;
        } else if (control.value == SYMBOL_NEXT) {
            if (view.end == view.total) {
                outcome = TB_SYMBOL_UNSUPPORTED;
                break;
            }
            begin = view.end;
        }
        outcome = tb_symbol_browser_navigate(app->symbols.browser, (size_t)pane, begin,
                                             control.value == SYMBOL_RECONSTRUCT);
        break;
    }
    case SYMBOL_CANCEL:
        native_source_cancel(app, pane);
        tb_symbol_browser_cancel(app->symbols.browser, (size_t)pane);
        break;
    case SYMBOL_ARTIFACT_INFO:
        app->symbols.detail_section = 9;
        app->symbols.detail_byte    = 0;
        page(app, SYMBOL_DETAILS);
        return;
    case SYMBOL_COVERAGE:
        app->symbols.detail_section = 8;
        app->symbols.detail_item    = 0;
        page(app, SYMBOL_DETAILS);
        return;
    case SYMBOL_WATCH:
    case SYMBOL_MEMORY:
    case SYMBOL_CODE_BREAK:
    case SYMBOL_CODE_VIEW:
    case SYMBOL_BIND: {
        select_pane(app, pane);
        TbSymbolMergedView_t query;
        TbSymbolWindowView_t scope;
        TbSymbolWindowRow_t row;
        size_t member;
        bool historical;
        int selected = app->demo.panes[pane].row[TB_SYMBOLS];
        if (selected < 0 ||
            !tb_symbol_browser_view(app->symbols.browser, (size_t)pane, &query, &historical) ||
            historical || !tb_symbol_browser_row(app->symbols.browser, (TbSymbolBrowserPosition_t) {
                .pane = (size_t)pane,
                .item = (size_t)selected
            }, &member, &scope, &row))
            break;
        TbSymbolPreparedFact_t *previous = tb_symbol_browser_prepared(app->symbols.browser, (size_t)pane);
        TbSymbolPreparedView_t previous_view;
        state->watch_previous = tb_symbol_prepared_view(previous, &previous_view)
                                    ? previous_view.identity : 0;
        tb_symbol_prepared_release(previous);
        outcome = tb_symbol_browser_prepare(app->symbols.browser,
            (TbSymbolBrowserPosition_t) {
                .pane = (size_t)pane,
                .item = (size_t)selected
            }, control.value == SYMBOL_BIND
                ? (row.kind == TB_SYMBOL_ENTITY_DATA ? TB_SYMBOL_PREPARE_MEMORY : TB_SYMBOL_PREPARE_DISASSEMBLY)
                : control.value == SYMBOL_WATCH ? TB_SYMBOL_PREPARE_WATCH
                : control.value == SYMBOL_MEMORY ? TB_SYMBOL_PREPARE_MEMORY
                : control.value == SYMBOL_CODE_BREAK ? TB_SYMBOL_PREPARE_BREAKPOINT
                : TB_SYMBOL_PREPARE_DISASSEMBLY);
        if (outcome != TB_SYMBOL_SUCCESS) {
            status(app, symbol_outcome(outcome));
            return;
        }
        state->setup_identity = 0;
        state->watch_target = control.value == SYMBOL_BIND ? TB_SYMBOLS
            : control.value == SYMBOL_WATCH ? TB_WATCHES
            : control.value == SYMBOL_MEMORY ? TB_MEMORY
            : control.value == SYMBOL_CODE_BREAK ? TB_BREAKPOINTS : TB_DISASSEMBLY;
        state->watch_record = row.identity;
        state->watch_query = query.query.request;
        state->watch_row = selected;
        state->watch_pending = true;
        symbol_text(state->watch_label, sizeof(state->watch_label), row.fields[TB_SYMBOL_INDEX_NAME].text, 0);
        if (!state->watch_label[0])
            (void)snprintf(state->watch_label, sizeof(state->watch_label), "Native record C%llu:%llu:0x%llx",
                           (unsigned long long)row.identity.content_id,
                           (unsigned long long)row.identity.section_index,
                           (unsigned long long)row.identity.record_offset);
        page(app, WORKSPACE);
        status(app, "Preparing exact native selection metadata; no evaluation or target read.");
        return;
    }
    case SYMBOL_DETAIL: {
        int row = app->demo.panes[pane].row[TB_SYMBOLS];
        outcome = row < 0 ? TB_SYMBOL_STALE
                          : tb_symbol_browser_details(app->symbols.browser, (TbSymbolBrowserPosition_t) {
                                                                                .pane = (size_t)pane,
                                                                                .item = (size_t)row,
                                                                            });
        if (outcome == TB_SYMBOL_SUCCESS) {
            app->symbols.detail_section = 0;
            app->symbols.detail_item    = 0;
            app->symbols.detail_byte    = 0;
            page(app, SYMBOL_DETAILS);
            return;
        }
        break;
    }
    case SYMBOL_SECTION:
        app->symbols.detail_section = (app->symbols.detail_section + 1) % 9;
        app->symbols.detail_item    = 0;
        app->symbols.detail_byte    = 0;
        return;
    case SYMBOL_ITEM_NEXT:
    case SYMBOL_ITEM_PREVIOUS: {
        if (app->symbols.detail_section == 8) {
            TbSymbolDiscoveryReceipt_t next;
            if (control.value == SYMBOL_ITEM_PREVIOUS && app->symbols.detail_item)
                --app->symbols.detail_item;
            if (control.value == SYMBOL_ITEM_NEXT && app->symbols.detail_item < SIZE_MAX &&
                tb_symbol_browser_coverage(app->symbols.browser,
                                           (TbSymbolBrowserPosition_t) {
                                               .pane = (size_t)pane,
                                               .item = app->symbols.detail_item + 1,
                                           },
                                           &next))
                ++app->symbols.detail_item;
            return;
        }
        TbSymbolDetailView_t detail;
        bool                 historical;
        if (!tb_symbol_browser_detail_view(app->symbols.browser, (size_t)pane, &detail, &historical))
            return;
        size_t count = app->symbols.detail_section == 5   ? detail.sources
                       : app->symbols.detail_section == 6 ? detail.relationships
                                                          : detail.inline_instances;
        if (control.value == SYMBOL_ITEM_PREVIOUS && app->symbols.detail_item)
            --app->symbols.detail_item;
        if (control.value == SYMBOL_ITEM_NEXT && app->symbols.detail_item < count &&
            count - app->symbols.detail_item > 1)
            ++app->symbols.detail_item;
        app->symbols.detail_byte = 0;
        return;
    }
    case SYMBOL_TEXT_NEXT:
        if (app->symbols.detail_byte <= TB_SYMBOL_WIRE_MAX_PAYLOAD - SYMBOL_TEXT_PAGE)
            app->symbols.detail_byte += SYMBOL_TEXT_PAGE;
        return;
    case SYMBOL_TEXT_PREVIOUS:
        app->symbols.detail_byte =
            app->symbols.detail_byte > SYMBOL_TEXT_PAGE ? app->symbols.detail_byte - SYMBOL_TEXT_PAGE : 0;
        return;
    case SYMBOL_SOURCE:
        symbol_source_request(app, NULL);
        return;
    case SYMBOL_RETURN:
        native_source_cancel(app, pane);
        state->preview                          = false;
        app->demo.panes[pane].scroll[TB_SOURCE] = state->saved_scroll;
        app->demo.panes[pane].row[TB_SOURCE]    = state->saved_row;
        app->horizontal[pane][TB_SOURCE]        = state->saved_horizontal;
        break;
    case SYMBOL_SOURCE_CANCEL:
        native_source_cancel(app, pane);
        tb_symbol_browser_source_cancel(app->symbols.browser, (size_t)pane);
        break;
    case SYMBOL_ARTIFACT_PREVIOUS:
        app->symbols.artifact_page = app->symbols.artifact_page > 8 ? app->symbols.artifact_page - 8 : 0;
        return;
    case SYMBOL_ARTIFACT_NEXT:
        app->symbols.artifact_page += 8;
        return;
    case SYMBOL_OPEN_CANCEL:
        tb_symbol_browser_cancel_open(app->symbols.browser);
        break;
    case SYMBOL_COMPANION_CANCEL:
        tb_symbol_browser_cancel_companion(app->symbols.browser);
        break;
    case SYMBOL_SOURCE_CLEANUP: {
        bool retried = false;
        for (size_t i = 0; i < TB_MAX_PANES; ++i) {
            if (tb_symbol_browser_source_cleanup(app->symbols.browser, i))
                retried = true;
        }
        if (!retried)
            outcome = TB_SYMBOL_STALE;
        break;
    }
    case SYMBOL_OFFLINE:
        return;
    }
    page(app, WORKSPACE);
    status(app, outcome == TB_SYMBOL_SUCCESS ? tb_symbol_browser_status(app->symbols.browser)
                                             : symbol_outcome(outcome));
}


static bool symbol_service(App_t *app)
{
    SymbolFrontend_t *symbols = &app->symbols;
    if (!symbols->browser)
        return false;
    bool changed = false;
    /* Bound frontend reconstruction/ownership work independently of GDB. Helper
     * acquisition and decoding never run on this execution path. */
    uint64_t start = tb_gdb_now_ms();
    tb_symbol_helper_pump_with_release(symbols->helper, tb_symbol_browser_receive, tb_symbol_browser_released,
                                       symbols->browser);
    for (unsigned i = 0; i < 64; ++i) {
        (void)tb_symbol_browser_step(symbols->browser);
        if (tb_gdb_now_ms() - start >= 5)
            break;
    }
    if (app->native_source.preparing && app->page == WORKSPACE) {
        int pane = app->native_source.pane;
        TbSymbolOutcome_e outcome = tb_symbol_browser_compile_outcome(symbols->browser, (size_t)pane);
        if (outcome != TB_SYMBOL_PENDING) {
            app->native_source.preparing = false;
            if (outcome == TB_SYMBOL_SUCCESS) {
                app->native_source.ready = true;
                (void)native_source_action(app, pane, app->native_source.run_to, 0);
                app->native_source.ready = false;
            } else {
                status(app, symbol_outcome(outcome));
            }
            if (app->page != NATIVE_SOURCE_REVIEW) {
                tb_symbol_prepared_release(app->native_source.source);
                app->native_source.source = NULL;
            }
            changed = true;
        }
    }
    if (strcmp(symbols->status, tb_symbol_browser_status(symbols->browser)) != 0) {
        (void)snprintf(symbols->status, sizeof(symbols->status), "%s",
                       tb_symbol_browser_status(symbols->browser));
        changed = true;
    }
    if (!symbols->selected) {
        for (size_t i = 0; i < tb_symbol_browser_count(symbols->browser); ++i) {
            TbSymbolBrowserArtifact_t artifact;
            if (tb_symbol_browser_artifact(symbols->browser, i, &artifact) && !artifact.primary &&
                artifact.state == TB_SYMBOL_BROWSER_OPEN) {
                symbols->selected = artifact.context;
                changed           = true;
                break;
            }
        }
    }
    for (int i = 0; i < TB_MAX_PANES; ++i) {
        SymbolPane_t *state = symbols->panes[i];
        if (!state)
            continue;
        if (!tb_layout_has_pane(&app->layout, i) || state->pane_identity != app->layout.identities[i]) {
            tb_symbol_browser_retire_pane(symbols->browser, (size_t)i);
            free(state);
            symbols->panes[i] = NULL;
            (void)tb_symbol_budget_release(&symbols->storage, sizeof(SymbolPane_t));
            changed = true;
            continue;
        }
        if (!state->draft.selected && !state->all)
            state->draft.selected = symbols->selected;
        bool                 pane_changed = false;
        TbSymbolMergedView_t view;
        bool                 historical = false;
        bool available = tb_symbol_browser_view(symbols->browser, (size_t)i, &view, &historical);
        if (available != state->query_visible || (available && historical != state->query_historical)) {
            state->query_visible    = available;
            state->query_historical = historical;
            pane_changed            = true;
        }
        if (available && (state->publication != view.query.request || state->begin != view.begin)) {
            state->publication                    = view.query.request;
            state->begin                          = view.begin;
            app->demo.panes[i].scroll[TB_SYMBOLS] = 0;
            app->demo.panes[i].row[TB_SYMBOLS]    = 0;
            pane_changed                          = true;
        }
        TbSourcePreviewView_t source;
        bool source_available = tb_symbol_browser_source_view(symbols->browser, (size_t)i, &source);
        if (source_available != state->source_visible ||
            (source_available && source.historical != state->source_historical)) {
            state->source_visible    = source_available;
            state->source_historical = source_available && source.historical;
            pane_changed             = true;
        }
        if (source_available && state->preview && state->source != source.raw.identity) {
            state->source                     = source.raw.identity;
            app->demo.panes[i].row[TB_SOURCE] = (int)source.selected_line - 1;
            app->demo.panes[i].scroll[TB_SOURCE] =
                source.selected_line > 4 ? (int)source.selected_line - 4 : 0;
            pane_changed = true;
        }
        TbSymbolDetailView_t detail_view;
        bool                 detail_historical;
        if (tb_symbol_browser_detail_view(symbols->browser, (size_t)i, &detail_view, &detail_historical) &&
            (state->detail_context != detail_view.capture.context ||
             !tb_symbol_record_equal(&state->detail_record, &detail_view.record))) {
            state->detail_context = detail_view.capture.context;
            state->detail_record  = detail_view.record;
            if (app->page == SYMBOL_DETAILS && app->symbols.pane == i && app->symbols.detail_section < 8) {
                app->symbols.detail_section = 0;
                app->symbols.detail_item    = 0;
                app->symbols.detail_byte    = 0;
            }
            pane_changed = true;
        }
        if (pane_changed) {
            if (state->revision < UINT64_MAX)
                ++state->revision;
            changed = true;
        }
        if (state->setup_source_pending) {
            TbSymbolOutcome_e outcome = tb_symbol_browser_compile_outcome(symbols->browser, (size_t)i);
            if (outcome != TB_SYMBOL_PENDING) {
                const TbSetupNative_t *reviewed = app->setup_native_review;
                bool current = reviewed && state->setup_identity == reviewed->id &&
                    state->setup_revision == app->setup_native_revision;
                bool matched = current && outcome == TB_SYMBOL_SUCCESS &&
                    tb_setup_capture_native_match_set(app->setup, reviewed, symbols->artifacts,
                        tb_session_breakpoints(app->debugger));
                if (current)
                    status(app, matched
                        ? "Source and complete compiled set matched; Install remains explicit."
                        : "Compiled set unavailable or differs; no partial set or installation published.");
                state->setup_source_pending = false;
                state->setup_identity = 0;
                changed = true;
            }
        }
        if (state->watch_pending) {
            TbSymbolOutcome_e outcome = tb_symbol_browser_prepare_outcome(symbols->browser, (size_t)i);
            if (!available || historical || state->watch_query != view.query.request ||
                state->watch_row != app->demo.panes[i].row[TB_SYMBOLS]) {
                state->watch_pending = false;
            } else if (outcome != TB_SYMBOL_PENDING && outcome != TB_SYMBOL_SUCCESS) {
                state->watch_pending = false;
                if (app->demo.pane == i)
                    status(app, symbol_outcome(outcome));
                changed = true;
            } else if (outcome == TB_SYMBOL_SUCCESS && app->page == WORKSPACE && !app->transfer.native &&
                       app->demo.pane == i &&
                       app->demo.panes[i].tabs[app->demo.panes[i].active] == TB_SYMBOLS) {
                TbSymbolPreparedFact_t *fact = tb_symbol_browser_prepared(symbols->browser, (size_t)i);
                TbSymbolPreparedView_t selected;
                if (tb_symbol_prepared_view(fact, &selected) &&
                    (selected.action == TB_SYMBOL_PREPARE_WATCH ||
                     selected.action == TB_SYMBOL_PREPARE_MEMORY ||
                     selected.action == TB_SYMBOL_PREPARE_BREAKPOINT ||
                     selected.action == TB_SYMBOL_PREPARE_DISASSEMBLY) &&
                    selected.identity != state->watch_previous &&
                    tb_symbol_record_equal(&selected.location.record, &state->watch_record)) {
                    if (state->setup_identity) {
                        bool ok = app->setup_native_review &&
                            state->setup_revision == app->setup_native_revision &&
                            app->setup_native_review->id == state->setup_identity &&
                            setup_native_entry(app, state->setup_identity) &&
                            tb_setup_capture_native_associate(app->setup, app->setup_native_review,
                                                               app->symbols.artifacts, fact);
                        tb_symbol_prepared_release(fact);
                        state->setup_identity = 0;
                        state->watch_pending = false;
                        app->setup_information = 6;
                        app->setup_offset = 0;
                        page(app, SETUP_INFO);
                        status(app, ok
                            ? "Exact intent matched; Apply/Install remains a separate explicit action."
                            : "Selection differs or review is stale; intent remains unreassociated.");
                        changed = true;
                        continue;
                    }
                    if (state->watch_target == TB_SYMBOLS) {
                        TbSymbolOutcome_e bound = tb_symbol_browser_bind_native(symbols->browser, (size_t)i, fact);
                        tb_symbol_prepared_release(fact);
                        state->watch_pending = false;
                        state->bind_outcome = bound == TB_SYMBOL_SUCCESS ? TB_SYMBOL_PENDING : bound;
                        status(app, bound == TB_SYMBOL_SUCCESS
                            ? "Validating exact retained bytes and native main-image mappings; no target access."
                            : symbol_outcome(bound));
                        changed = true;
                        continue;
                    }
                    if (selected.action == TB_SYMBOL_PREPARE_BREAKPOINT) {
                        uint64_t set = 0;
                        bool okay = app->live && tb_break_native_add(tb_session_breakpoints(app->debugger),
                            (TbNativeBreakRequest_t) {
                                .facts = &fact,
                                .count = 1,
                                .hardware = app->break_hardware
                            }, &set);
                        tb_symbol_prepared_release(fact);
                        state->watch_pending = false;
                        status(app, okay ? "Exact native breakpoint intent retained; inspect managed installation status."
                            : "Native breakpoint intent unavailable; no fallback or backend mutation.");
                        changed = true;
                        continue;
                    }
                    if (selected.action == TB_SYMBOL_PREPARE_DISASSEMBLY) {
                        int destination = app->layout.root_focus[1];
                        bool okay = app->live && tb_code_native_selection(tb_session_code(app->debugger),
                            destination, fact);
                        tb_symbol_prepared_release(fact);
                        state->watch_pending = false;
                        if (okay) {
                            select_pane(app, destination);
                            tb_demo_view(&app->demo, TB_DISASSEMBLY);
                            page(app, WORKSPACE);
                        }
                        status(app, okay ? "Reading the exact supported code window; execution unchanged."
                            : "No current qualified native Disassembly profile; no expression or target read sent.");
                        changed = true;
                        continue;
                    }
                    app->transfer.native = fact;
                    app->transfer.view = state->watch_target;
                    app->transfer.native_definition = 0;
                    app->transfer.source = i;
                    app->transfer.source_view = TB_SYMBOLS;
                    app->transfer.row = state->watch_row;
                    app->transfer.identity = app->layout.identities[i];
                    (void)snprintf(app->transfer.text, sizeof(app->transfer.text), "%s", state->watch_label);
                    transfer_destinations(app);
                    page(app, TRANSFER_REVIEW);
                } else {
                    tb_symbol_prepared_release(fact);
                }
                state->watch_pending = false;
                changed = true;
            }
        }
        TbSymbolOutcome_e binding = tb_symbol_browser_bind_outcome(symbols->browser, (size_t)i);
        if (state->bind_outcome != binding) {
            if (state->bind_outcome == TB_SYMBOL_PENDING && binding != TB_SYMBOL_PENDING && app->demo.pane == i)
                status(app, binding == TB_SYMBOL_SUCCESS
                    ? "Native main-image binding validated for this stop. Read, Go and code actions remain explicit."
                    : symbol_outcome(binding));
            state->bind_outcome = binding;
            changed = true;
        }
        TbSymbolOutcome_e query   = tb_symbol_browser_query_outcome(symbols->browser, (size_t)i);
        TbSymbolOutcome_e detail  = tb_symbol_browser_detail_outcome(symbols->browser, (size_t)i);
        TbSymbolOutcome_e preview = tb_symbol_browser_source_outcome(symbols->browser, (size_t)i);
        if (state->query_outcome != query || state->detail_outcome != detail ||
            state->source_outcome != preview) {
            state->query_outcome  = query;
            state->detail_outcome = detail;
            state->source_outcome = preview;
            changed               = true;
        }
    }

    return changed;
}


static bool transfer_expression(const App_t *app, int pane, char *text, size_t capacity)
{
    if (!app->live || pane < 0 || pane >= TB_MAX_PANES || !capacity)
        return false;

    const TbDemoPane_t *tile = &app->demo.panes[pane];
    TbView_e           view = tile->tabs[tile->active];
    int                row  = tile->row[view];
    if (row < 0)
        return false;

    if (view == TB_LOCALS || view == TB_WATCHES) {
        return tb_variables_expression(view == TB_LOCALS ? TB_VARIABLE_LOCALS : TB_VARIABLE_WATCHES,
            tb_session_variables(app->debugger), (size_t)row, text, capacity);
    }

    uint64_t address = 0;
    if (view == TB_REGISTERS) {
        const TbRegister_t *sample = tb_registers_row(tb_session_registers(app->debugger), (size_t)row);
        bool symbol = false;
        unsigned bits = tb_session_capabilities(app->debugger)->address_bits;
        if (!sample || !sample->fresh || !sample->available || sample->truncated ||
            tb_registers_stale(tb_session_registers(app->debugger)) || !bits || bits > 64 ||
            strncmp(sample->value, "0x", 2) != 0 || !tb_code_location(sample->value, &address, &symbol) ||
            symbol || (bits < 64 && address >= (UINT64_C(1) << bits)))
            return false;
    } else if (view == TB_MEMORY) {
        const TbMemoryView_t *sample = tb_memory_view(tb_session_memory(app->debugger), pane);
        if (sample->mmio) {
            if (!tb_memory_unit_address(tb_session_memory(app->debugger), pane, (size_t)row, &address))
                return false;
        } else {
            if (!sample->ready || tb_memory_stale(tb_session_memory(app->debugger), pane) ||
                (size_t)row >= (sample->data_size + TB_MEMORY_ROW - 1) / TB_MEMORY_ROW ||
                (uint64_t)row > (UINT64_MAX - sample->address) / TB_MEMORY_ROW)
                return false;
            address = sample->address + (uint64_t)row * TB_MEMORY_ROW;
        }
    } else if (view == TB_DISASSEMBLY) {
        const TbCodeView_t *code = tb_code_view(tb_session_code(app->debugger), pane);
        TbCodeRow_t rows[TB_CODE_ROWS];
        size_t count = tb_code_rows(code, rows);
        if ((size_t)row >= count || rows[row].kind != TB_CODE_INSTRUCTION ||
            rows[row].instruction >= code->instruction_count || code->stale)
            return false;
        address = code->instructions[rows[row].instruction].numeric;
    } else if (view == TB_CALL_STACK) {
        const TbContextSnapshot_t *context = tb_context_snapshot(tb_session_context(app->debugger));
        bool symbol = false;
        if (!context->ready || context->stale || (size_t)row >= context->frame_count ||
            !tb_code_location(context->frames[row].address, &address, &symbol) || symbol)
            return false;
    } else {
        return false;
    }

    int size = snprintf(text, capacity, "0x%llx", (unsigned long long)address);

    return size > 0 && (size_t)size < capacity;
}


static void transfer_destinations(App_t *app)
{
    for (int i = 0; i < TB_MAX_PANES; ++i) {
        TbMemoryDraft_t draft;
        app->transfer.destinations[i] = tb_memory_draft(tb_session_memory(app->debugger), i, &draft)
            ? draft.revision : 0;
    }
}


static void transfer_choices(App_t *app)
{
    TbView_e view = app->transfer.view;
    (void)snprintf(app->popup.title, sizeof(app->popup.title), "Copy to %s draft (no access)",
                   tb_view_names[view]);
    if (app->transfer.native) {
        TbSymbolPreparedView_t selection;
        if (tb_symbol_prepared_view(app->transfer.native, &selection)) {
            char text[160];
            (void)snprintf(text, sizeof(text), "Exact C%llu record %llu:0x%llx; transfer grants no read.",
                           (unsigned long long)selection.capture.content,
                           (unsigned long long)selection.location.record.section_index,
                           (unsigned long long)selection.location.record.record_offset);
            popup_item(app, text, MENU_NOTE, 0, app->transfer.source);
            if (view == TB_WATCHES && !selection.scalar)
                popup_item(app, "Scalar representation unavailable; retain unread intent only.", MENU_NOTE, 0,
                           app->transfer.source);
        }
    }
    bool found = false;
    for (int i = 0; i < app->layout.count; ++i) {
        int pane = app->layout.order[i];
        if (!tb_demo_has_view(&app->demo.panes[pane], view))
            continue;
        char label[160];
        TbMemoryDraft_t draft;
        bool replace = view == TB_MEMORY && (*app->memory_input[pane] ||
            (tb_memory_draft(tb_session_memory(app->debugger), pane, &draft) &&
             draft.kind != TB_MEMORY_DRAFT_EMPTY));
        (void)snprintf(label, sizeof(label), "%s pane %d %s", replace ? "Replace draft in" : "Use",
                       pane + 1, exposed_pane(app, pane) ? "(visible)" : "(reveal destination)");
        popup_item(app, label, TRANSFER_ACTION, 3, pane);
        found = true;
    }
    if (!found) {
        int root = view == TB_MEMORY ? 3 : view == TB_WATCHES ? 4 : 1;
        popup_item(app, "Add destination tab and prepare draft", TRANSFER_ACTION, 3,
                   app->layout.root_focus[root]);
    }
}


static int action_shortcut(Control_t control)
{
    int key = 0;
    if (control.kind == VARIABLE_ACTION) {
        const unsigned char keys[] = {'r', 'x', 'f', 'p', 'n', 'w', 'd', 'h'};
        if (control.value >= 0 && control.value < 8)
            key = keys[control.value];
        if (control.value == 10)
            key = 'e';
        if (control.value == 11)
            key = 'v';
    } else if (control.kind == MEMORY_ACTION) {
        const unsigned char keys[] = {'g', 'r', 'f', 'c', 'p', 'n', 0, 'h', 'a', 'e', 'r', 'v'};
        if (control.value >= 0 && control.value <= 11)
            key = keys[control.value];
    } else if (control.kind == REGISTER_REFRESH || control.kind == CONTEXT_ARGUMENTS ||
               control.kind == CONTEXT_REFRESH) {
        key = 'r';
    } else if (control.kind == REGISTER_FORMAT) {
        key = 'f';
    } else if (control.kind == REGISTER_EDIT_ACTION && !control.value) {
        key = 'e';
    } else if ((control.kind == SYMBOL_ACTION && control.value == SYMBOL_DETAIL) ||
               control.kind == FRAME_DETAILS ||
               (control.kind == DETAILS_ACTION && control.value == 0)) {
        key = 'i';
    } else if (control.kind == TOOL && control.value == TB_BREAKPOINT) {
        key = 'b';
    } else if (control.kind == CODE_ACTION) {
        if (control.value == CODE_RUN_TO)
            key = 't';
        if (control.value == CODE_STOPPED || control.value == CODE_ASSEMBLY_STOP)
            key = 's';
        if (control.value == CODE_FIND)
            key = '/';
        if (control.value == CODE_CHOOSE_FILE || control.value == CODE_ADDRESS)
            key = 'g';
        if (control.value == CODE_FULLSCREEN)
            key = 'z';
    } else if (control.kind == BREAK_ACTION) {
        const unsigned char keys[] = {0, 'e', 'd', 'c', 'n', 0, 'r', 'w'};
        if (control.value >= 0 && control.value < 8)
            key = keys[control.value];
    } else if (control.kind == BODY) {
        key = 's';
    } else if (control.kind == STACK_ACTION) {
        if (control.value == ST_READ)
            key = 'r';
        if (control.value == ST_DETAILS)
            key = 'i';
        if (control.value == ST_GROUP)
            key = 'f';
        if (control.value == ST_PERMISSIONS)
            key = 'a';
    }

    return key && key != ' ' ? 256 + key : 0;
}


static uint64_t row_revision(const App_t *app, TbView_e view)
{
    if (app->row_pane >= 0 && app->row_pane < TB_MAX_PANES &&
        (view == TB_SYMBOLS || symbol_preview(app, app->row_pane))) {
        const SymbolPane_t *pane = app->symbols.panes[app->row_pane];
        return pane ? pane->revision : 0;
    }
    if (!native_model_view(app, view))
        return 0;

    if (view == TB_LOCALS || view == TB_WATCHES)
        return tb_variables_revision(tb_session_variables(app->debugger));
    if (view == TB_STACK)
        return tb_stack_revision(tb_session_stack(app->debugger));
    if (view == TB_MEMORY)
        return tb_memory_revision(tb_session_memory(app->debugger));
    if (view == TB_REGISTERS)
        return tb_registers_revision(tb_session_registers(app->debugger));
    if (view == TB_CALL_STACK || view == TB_THREADS)
        return tb_context_revision(tb_session_context(app->debugger));
    if (view == TB_BREAKPOINTS)
        return tb_break_revision(tb_session_breakpoints(app->debugger));
    if (view == TB_SOURCE || view == TB_DISASSEMBLY)
        return tb_code_revision(tb_session_code(app->debugger));

    return 0;
}


static const char *symbol_unavailable(const App_t *app, Control_t control)
{
    if (control.value == SYMBOL_OFFLINE)
        return NULL;
    if ((control.value == SYMBOL_CODE_BREAK || control.value == SYMBOL_CODE_VIEW) && !app->live)
        return "A live debugger session is required; offline metadata does not authorize execution or reads.";
    if (!app->symbols.browser)
        return "Symbol Engine is unavailable; existing debugger workflows remain available.";
    if (control.value == SYMBOL_BIND) {
        TbSymbolNativeContext_t context;
        if (!app->live || !tb_symbol_native_profiles_context(
                tb_symbol_browser_native_profiles(app->symbols.browser), &context))
            return "Binding requires a qualified stopped local Linux x86-64 process.";
    }
    if (control.value == SYMBOL_SELECT)
        return NULL;
    int pane = control.pane;
    if (pane < 0 || pane >= TB_MAX_PANES)
        return "This pane is unavailable.";
    const SymbolPane_t *state = app->symbols.panes[pane];
    if (state && state->revision == UINT64_MAX)
        return "Pane revision exhausted; restart the frontend before further native metadata actions.";
    bool helper_operation = control.value == SYMBOL_SEARCH || control.value == SYMBOL_DETAIL ||
        control.value == SYMBOL_PREVIOUS || control.value == SYMBOL_NEXT ||
        control.value == SYMBOL_RECONSTRUCT || control.value == SYMBOL_SOURCE ||
        control.value == SYMBOL_MAPPING || control.value == SYMBOL_WATCH || control.value == SYMBOL_MEMORY ||
        control.value == SYMBOL_CODE_BREAK || control.value == SYMBOL_CODE_VIEW || control.value == SYMBOL_BIND;
    if (helper_operation && tb_symbol_helper_state(app->symbols.helper) != TB_SYMBOL_HELPER_READY)
        return "The helper must be ready. Restart explicitly after worker failure; no operation is retried.";
    if (control.value == SYMBOL_DETAIL || control.value == SYMBOL_PREVIOUS || control.value == SYMBOL_NEXT ||
        control.value == SYMBOL_RECONSTRUCT || control.value == SYMBOL_WATCH ||
        control.value == SYMBOL_MEMORY || control.value == SYMBOL_CODE_BREAK ||
        control.value == SYMBOL_CODE_VIEW || control.value == SYMBOL_BIND) {
        TbSymbolMergedView_t view;
        bool historical;
        if (!tb_symbol_browser_view(app->symbols.browser, (size_t)pane, &view, &historical) || historical)
            return "A current captured search is required; historical results cannot be advanced or inspected.";
        if (control.value == SYMBOL_PREVIOUS && !view.begin)
            return "Already at the first result window.";
        if (control.value == SYMBOL_NEXT && view.end == view.total)
            return "Already at the final result window.";
        if (control.value == SYMBOL_DETAIL || control.value == SYMBOL_WATCH ||
            control.value == SYMBOL_MEMORY || control.value == SYMBOL_CODE_BREAK ||
            control.value == SYMBOL_CODE_VIEW || control.value == SYMBOL_BIND) {
            int selected = app->demo.panes[pane].row[TB_SYMBOLS];
            if (selected < 0 || (uint64_t)selected >= view.end - view.begin)
                return "Select a physical symbol record first.";
            if (tb_symbol_browser_detail_outcome(app->symbols.browser, (size_t)pane) == TB_SYMBOL_PENDING)
                return "Wait for this pane's pending detail operation or cancel it explicitly.";
            if (tb_symbol_browser_bind_outcome(app->symbols.browser, (size_t)pane) == TB_SYMBOL_PENDING)
                return "Wait for this pane's pending binding operation or cancel it explicitly.";
        } else if (tb_symbol_browser_query_outcome(app->symbols.browser, (size_t)pane) == TB_SYMBOL_PENDING) {
            return "Wait for this pane's pending Search/window request or cancel it explicitly.";
        }
    }
    if (control.value == SYMBOL_WATCH || control.value == SYMBOL_MEMORY || control.value == SYMBOL_BIND) {
        size_t member;
        TbSymbolWindowView_t scope;
        TbSymbolWindowRow_t row;
        if (!tb_symbol_browser_row(app->symbols.browser, (TbSymbolBrowserPosition_t) {
            .pane = (size_t)pane,
            .item = (size_t)app->demo.panes[pane].row[TB_SYMBOLS]
        }, &member, &scope, &row) ||
            (row.kind != TB_SYMBOL_ENTITY_DATA &&
             (control.value != SYMBOL_BIND || row.kind != TB_SYMBOL_ENTITY_FUNCTION)) ||
            row.role != TB_SYMBOL_ROLE_DEFINITION)
            return "Select an exact nonlocal data definition for native Watch intent.";
        if ((state && state->watch_pending) || app->transfer.native ||
            tb_symbol_browser_prepare_outcome(app->symbols.browser, (size_t)pane) == TB_SYMBOL_PENDING)
            return "Wait for or cancel the pending preparation/transfer review.";
    }
    if (control.value == SYMBOL_SEARCH && (!state || (!state->all && !state->draft.selected)))
        return "Select an admitted primary artifact, or explicitly choose All Open.";
    if (control.value == SYMBOL_SOURCE || control.value == SYMBOL_MAPPING) {
        TbSymbolDetailView_t detail;
        TbSymbolDetailSource_t source;
        bool historical;
        size_t item = app->symbols.detail_section == 5 ? app->symbols.detail_item : 0;
        if (tb_symbol_browser_detail_outcome(app->symbols.browser, (size_t)pane) == TB_SYMBOL_PENDING)
            return "Wait for the requested details; the previous accepted record is still displayed.";
        if (!tb_symbol_browser_detail_view(app->symbols.browser, (size_t)pane, &detail, &historical) ||
            historical ||
            !tb_symbol_browser_detail_source(app->symbols.browser,
                (TbSymbolBrowserPosition_t) {
                    .pane = (size_t)pane,
                    .item = item,
                }, &source) || !source.has_line || !source.line || source.line > INT_MAX ||
            !source.path.bytes || source.path.bytes >= TB_CODE_PATH)
            return "A current supported native file/line derivation within Source limits is required.";
        if (tb_symbol_browser_source_busy(app->symbols.browser, (size_t)pane))
            return "Wait for this pane's Source operation and confirmed backing cleanup.";
    }

    return NULL;
}


static const char *action_unavailable(const App_t *app, Control_t control)
{
    if (control.kind == CONSOLE_REVIEW_ACTION && control.value == 3) {
        TbGdbConsoleView_t review = tb_session_console_view(app->debugger);
        if (review.state != TB_GDB_CONSOLE_REVIEW || review.inventory.uncertain)
            return "Refresh this review or reconcile uncertain installation ownership first.";
        if (review.inventory.installed && tb_session_state(app->debugger) != TB_SESSION_STOPPED)
            return "Stop explicitly, then refresh review before guarded retirement.";
    }
    if (control.kind == SYMBOL_ACTION &&
        (control.value == SYMBOL_BREAKPOINT || control.value == SYMBOL_RUN_TO)) {
        TbSymbolRuntimeContext_t current;
        if (!app->live || !tb_break_native_source_supported(tb_session_breakpoints(app->debugger)) ||
            !native_source_context(app, &current))
            return "A qualified stopped native runtime profile is required for exact Source actions.";
    }
    if (control.kind == TOOL && app->symbols.offline)
        return "Offline metadata does not authorize live debugger actions.";
    int pane = control.pane;
    if (app->page == ROW_MENU && control.kind != BACK && control.kind != INTERACTION &&
        control.kind != MENU_NOTE && !(control.kind == TOOL && control.pane < 0)) {
        TbView_e view = app->row_context.view;
        TbGdbGeneration_t generation = app->live
            ? tb_context_snapshot(tb_session_context(app->debugger))->generation : (TbGdbGeneration_t) {0};
        if (!tb_layout_has_pane(&app->layout, pane) ||
            app->layout.identities[pane] != app->row_context.identity ||
            app->demo.panes[pane].tabs[app->demo.panes[pane].active] != view ||
            app->demo.panes[pane].row[view] != app->row_context.row ||
            row_revision(app, view) != app->row_context.revision ||
            (app->live && tb_session_state(app->debugger) != app->row_context.state) ||
            generation.session != app->row_context.generation.session ||
            generation.stop != app->row_context.generation.stop ||
            generation.context != app->row_context.generation.context)
            return "The selected content changed; dismiss and reopen row actions.";
    }
    if (control.kind == SYMBOL_ACTION)
        return symbol_unavailable(app, control);
    if (control.kind == TRANSFER_ACTION && control.value < 3) {
        char expression[FIELD_SIZE];
        if (control.value == 0 && pane >= 0 && pane < TB_MAX_PANES &&
            app->demo.panes[pane].tabs[app->demo.panes[pane].active] == TB_WATCHES) {
            const TbVariable_t *row = tb_variables_row(tb_session_variables(app->debugger),
                TB_VARIABLE_WATCHES, (size_t)app->demo.panes[pane].row[TB_WATCHES]);
            if (row && row->native)
                return NULL;
        }
        return transfer_expression(app, pane, expression, sizeof(expression)) ? NULL
            : "Select a supported root expression or a fresh complete numeric address; "
              "child names are not paths.";
    }
    bool variable = control.kind == VARIABLE_ACTION && app->page != VARIABLE_EDIT;
    bool memory = control.kind == MEMORY_ACTION;
    bool register_action = control.kind == REGISTER_REFRESH || control.kind == REGISTER_EDIT_ACTION;
    bool stack_read = control.kind == STACK_ACTION &&
        (control.value == ST_READ || control.value == ST_FRAME || control.value == ST_NAMES);
    bool code_run = control.kind == CODE_ACTION && control.value == CODE_RUN_TO;
    if (!variable && !memory && !register_action && !stack_read && !code_run &&
        control.kind != CONTEXT_ARGUMENTS &&
        control.kind != FRAME_DETAILS && control.kind != BREAK_ACTION)
        return NULL;
    if (!app->live && variable && pane >= 0 && pane < TB_MAX_PANES && app->symbols.offline &&
        app->demo.panes[pane].tabs[app->demo.panes[pane].active] == TB_WATCHES &&
        (control.value == 2 || control.value == 6))
        return NULL;
    if (!app->live)
        return "A live debugger session is required.";
    if (pane < 0 || pane >= TB_MAX_PANES)
        return "The selected pane is no longer available.";

    TbSessionState_e state = tb_session_state(app->debugger);
    bool stopped = state == TB_SESSION_STOPPED;
    if (variable) {
        TbView_e view = app->demo.panes[pane].tabs[app->demo.panes[pane].active];
        TbVariableView_e kind = view == TB_LOCALS ? TB_VARIABLE_LOCALS : TB_VARIABLE_WATCHES;
        const TbVariable_t *row = tb_variables_row(tb_session_variables(app->debugger), kind,
                                                  (size_t)app->demo.panes[pane].row[view]);
        if (row && row->native && control.value == 7)
            return "Native hardware watchpoints require a separate exact-location consumer; "
                   "no name fallback.";
        if (row && row->native && control.value == 2)
            return row->available ? NULL : "Read object bytes before local formatting.";
        if (row && row->native && control.value == 0)
            return tb_variables_native_unavailable(tb_session_variables(app->debugger),
                                                    (size_t)app->demo.panes[pane].row[view]);
        if (control.value == 5 || (control.value == 6 && view == TB_WATCHES))
            return NULL;
        if (!stopped)
            return "Halt the target before inspecting this value.";
        if (!tb_variables_settled(tb_session_variables(app->debugger), kind) && control.value != 11)
            return "Wait for the pending variable operation.";
        if (control.value != 6 && control.value != 11 && !row)
            return "Select an available variable row first.";
        if ((control.value == 1 || control.value == 2 || control.value == 10) &&
            (!row || !row->fresh || !row->available))
            return "Read the selected value in the current context first.";
        if ((control.value == 1 || control.value == 3 || control.value == 4) &&
            (!row || !row->children))
            return "The selected row has no expandable children.";
    } else if (memory) {
        const TbMemoryView_t *view = tb_memory_view(tb_session_memory(app->debugger), pane);
        if (control.value == 2 || control.value == 3 || control.value == 6 || control.value == 8 ||
            control.value == 11 || (control.value == 0 && (app->page == MEMORY_MENU || view->mmio)))
            return NULL;
        if (!stopped)
            return "Halt the target before requesting a Memory read or edit.";
        if (view->pending || view->register_pending)
            return "Wait for the pending Memory operation.";
        if (view->mmio && (control.value == 1 || control.value == 10)) {
            TbMemory_t *model = tb_session_memory(app->debugger);
            uint64_t address;
            if (!tb_memory_unit_address(model, pane, (size_t)app->demo.panes[pane].row[TB_MEMORY], &address))
                return "Select a declared MMIO unit first.";
            if (!tb_memory_register_ready(model, pane, address, view->unit_width))
                return "Review MMIO setup and this view's exact-width range consent; wait for pending reads.";
        }
        if (control.value == 1 && !view->configured && !view->mmio)
            return "Enter a Memory address and use Go first.";
        if ((control.value == 7 || control.value == 9) && !view->mmio &&
            (!view->ready || tb_memory_stale(tb_session_memory(app->debugger), pane)))
            return "Read a current Memory range before selecting a row.";
        if (control.value == 9 && view->mmio)
            return "MMIO byte editing is unsupported.";
        if (view->native && (control.value == 4 || control.value == 5 || control.value == 9))
            return "Native ranges retain exact selected storage; "
                   "relative paging and byte edits are unsupported.";
    } else if (register_action) {
        if (!stopped && control.kind == REGISTER_EDIT_ACTION)
            return "Halt the target before requesting CPU-register access.";
        if (control.kind == REGISTER_EDIT_ACTION && control.value == 0) {
            const TbRegister_t *row = tb_registers_row(tb_session_registers(app->debugger),
                (size_t)app->demo.panes[pane].row[TB_REGISTERS]);
            if (!row || !row->fresh || !row->available || row->truncated)
                return "Refresh and select a complete CPU-register sample first.";

            const TbRegisterEdit_t *edit = tb_registers_edit(tb_session_registers(app->debugger));
            bool retained = edit->state == TB_REGISTER_EDIT_UNCERTAIN ||
                edit->state == TB_REGISTER_EDIT_PENDING ||
                (edit->state == TB_REGISTER_EDIT_ACKNOWLEDGED && (!edit->verified || !edit->matches));
            if (!retained && !tb_registers_edit_available(tb_session_registers(app->debugger),
                                                         (size_t)app->demo.panes[pane].row[TB_REGISTERS]))
                return "Wait for probe cleanup and an idle stopped frame-0 context before editing.";
        }
    } else if (stack_read) {
        const TbStackView_t *view = tb_stack_view(tb_session_stack(app->debugger), pane);
        if (!stopped)
            return "Halt the target before requesting Stack data.";
        if (view->reading)
            return "Wait for or cancel the pending Stack operation.";
    } else if (code_run) {
        if (!stopped)
            return "Halt the target before Run to Selected.";
        const TbDemoPane_t *tile = &app->demo.panes[pane];
        TbView_e view = tile->tabs[tile->active];
        const TbCodeView_t *code = tb_code_view(tb_session_code(app->debugger), pane);
        if (view == TB_SOURCE && (!*code->path || tile->row[view] < 0 ||
                                  (size_t)tile->row[view] >= code->line_count))
            return "Select a source location first.";
        if (view == TB_DISASSEMBLY) {
            char expression[FIELD_SIZE];
            if (!transfer_expression(app, pane, expression, sizeof(expression)))
                return "Select a current instruction row first.";
        }
    } else if (control.kind == CONTEXT_ARGUMENTS) {
        const TbContextSnapshot_t *context = tb_context_snapshot(tb_session_context(app->debugger));
        if (!stopped || !context->ready || context->stale)
            return "Halt and select a current frame before reading arguments.";
        if (app->page == ROW_MENU) {
            int row = app->demo.panes[pane].row[TB_CALL_STACK];
            if (row < 0 || (size_t)row >= context->frame_count ||
                context->frames[row].level != context->selected.level)
                return "Select this frame with Enter before requesting its arguments.";
        }
    } else if (control.kind == FRAME_DETAILS) {
        const TbContextSnapshot_t *context = tb_context_snapshot(tb_session_context(app->debugger));
        int row = app->demo.panes[pane].row[TB_CALL_STACK];
        if (row < 0 || (size_t)row >= context->frame_count)
            return "Select a cached frame first.";
    } else if (control.kind == BREAK_ACTION && control.value >= 1 && control.value <= 4) {
        if (tb_break_busy(tb_session_breakpoints(app->debugger)))
            return "Wait for breakpoint reconciliation.";
        if (!tb_break_row(tb_session_breakpoints(app->debugger),
                         (size_t)app->demo.panes[pane].row[TB_BREAKPOINTS]))
            return "Select a breakpoint first.";
    }

    return NULL;
}


static void row_choices(App_t *app)
{
    int pane = app->row_pane;
    TbView_e view = app->demo.panes[pane].tabs[app->demo.panes[pane].active];
    (void)snprintf(app->popup.title, sizeof(app->popup.title), "%s row actions", tb_view_names[view]);
    if (view == TB_SYMBOLS || symbol_preview(app, pane)) {
        popup_item(app,
                   view == TB_SYMBOLS ? "Details for selected physical record" : "Offline Source options",
                   SYMBOL_ACTION, view == TB_SYMBOLS ? SYMBOL_DETAIL : SYMBOL_SOURCE_OPTIONS, pane);
        if (view == TB_SYMBOLS)
            popup_item(app, "Symbols query options", SYMBOL_ACTION, SYMBOL_OPTIONS, pane);
        return;
    }
    if (view == TB_LOCALS || view == TB_WATCHES) {
        popup_item(app, "Read selected root", VARIABLE_ACTION, 0, pane);
        popup_item(app, "Expand / collapse", VARIABLE_ACTION, 1, pane);
        popup_item(app, "Format selected value", VARIABLE_ACTION, 2, pane);
        popup_item(app, variable_edit_label(app, pane), VARIABLE_ACTION, 10, pane);
        popup_item(app, "Hardware data watchpoint...", VARIABLE_ACTION, 7, pane);
        const TbVariable_t *row = tb_variables_row(tb_session_variables(app->debugger),
            view == TB_LOCALS ? TB_VARIABLE_LOCALS : TB_VARIABLE_WATCHES,
            (size_t)app->demo.panes[pane].row[view]);
        popup_item(app, row && row->native ? "Copy native object storage to Memory draft (no read)"
                                           : "Copy expression to Memory draft (no read)",
                   TRANSFER_ACTION, 0, pane);
        popup_item(app, "Copy expression to Watch draft (unread)", TRANSFER_ACTION, 1, pane);
    } else if (view == TB_MEMORY) {
        bool mmio = app->live && tb_memory_view(tb_session_memory(app->debugger), pane)->mmio;
        popup_item(app, mmio ? "Read selected MMIO unit (explicit hardware read)"
                       : "Refresh this range (explicit read)", MEMORY_ACTION, mmio ? 10 : 1, pane);
        if (!mmio)
            popup_item(app, "Cycle grouping", MEMORY_ACTION, 2, pane);
        popup_item(app, "Review temporary access ranges (no read)", MEMORY_ACTION, 8, pane);
        if (!app->live || !tb_memory_view(tb_session_memory(app->debugger), pane)->mmio)
            popup_item(app, "Edit selected ordinary-RAM row", MEMORY_ACTION, 9, pane);
        popup_item(app, "Hardware watchpoint at selected row", MEMORY_ACTION, 7, pane);
        popup_item(app, "Selected address to Disassembly draft", TRANSFER_ACTION, 2, pane);
    } else if (view == TB_REGISTERS) {
        popup_item(app, "Refresh CPU registers", REGISTER_REFRESH, 0, pane);
        popup_item(app, "Cycle register format", REGISTER_FORMAT, 0, pane);
        popup_item(app, "Review selected register edit", REGISTER_EDIT_ACTION, 0, pane);
        popup_item(app, "Sampled address value to Memory draft", TRANSFER_ACTION, 0, pane);
        popup_item(app, "Sampled address value to Disassembly draft", TRANSFER_ACTION, 2, pane);
    } else if (view == TB_SOURCE || view == TB_DISASSEMBLY) {
        popup_item(app, "Toggle breakpoint at selected location", TOOL, TB_BREAKPOINT, pane);
        popup_item(app, "Run to selected location", CODE_ACTION, CODE_RUN_TO, pane);
        popup_item(app, "Return to stopped context", CODE_ACTION,
                   view == TB_SOURCE ? CODE_STOPPED : CODE_ASSEMBLY_STOP, pane);
        if (view == TB_SOURCE) {
            popup_item(app, "Find in current file", CODE_ACTION, CODE_FIND, pane);
            popup_item(app, "Fullscreen / restore Source", CODE_ACTION, CODE_FULLSCREEN, pane);
        } else {
            popup_item(app, "Selected address to Memory draft", TRANSFER_ACTION, 0, pane);
        }
    } else if (view == TB_CALL_STACK) {
        popup_item(app, "Select this inspection frame (no value read)", BODY, 0, pane);
        popup_item(app, "Cached frame details / provenance", FRAME_DETAILS, 0, pane);
        popup_item(app, "Read selected frame arguments", CONTEXT_ARGUMENTS, 0, pane);
        popup_item(app, "Frame address to Disassembly draft", TRANSFER_ACTION, 2, pane);
    } else if (view == TB_THREADS) {
        popup_item(app, "Refresh thread/context metadata", CONTEXT_REFRESH, 0, pane);
        popup_item(app, "Select this thread", BODY, 0, pane);
    } else if (view == TB_STACK) {
        popup_item(app, "Complete row details / provenance", STACK_ACTION, ST_DETAILS, pane);
        popup_item(app, "Read exact window", STACK_ACTION, ST_READ, pane);
        popup_item(app, "Cycle grouping (no read)", STACK_ACTION, ST_GROUP, pane);
        popup_item(app, "Review temporary access ranges", STACK_ACTION, ST_PERMISSIONS, pane);
    } else if (view == TB_BREAKPOINTS) {
        popup_item(app, "Enable / disable selected", BREAK_ACTION, 1, pane);
        popup_item(app, "Remove selected", BREAK_ACTION, 2, pane);
        popup_item(app, "Edit condition", BREAK_ACTION, 3, pane);
        popup_item(app, "Set ignore count", BREAK_ACTION, 4, pane);
    } else if (view == TB_CONSOLE) {
        popup_item(app, "Save retained session log", SAVE_OPEN, 0, pane);
    } else {
        popup_item(app, "This view is not implemented", MENU_NOTE, 0, pane);
    }
    if (view == TB_LOCALS || view == TB_WATCHES || view == TB_MEMORY || view == TB_REGISTERS ||
        view == TB_SOURCE || view == TB_DISASSEMBLY)
        popup_item(app, "Complete cached details / safety", DETAILS_ACTION, 0, pane);
    if (view == TB_WATCHES)
        popup_item(app, "Remove selected watch", VARIABLE_ACTION, 6, pane);
    popup_item(app, "Pane controls / resize / docking", INTERACTION, TB_BIND_COUNT, pane);
}


static void help_choices(App_t *app)
{
    (void)snprintf(app->popup.title, sizeof(app->popup.title), "Keyboard and interaction help");
    for (int ordinal = 0; ordinal < TB_BIND_COUNT; ++ordinal) {
        int i = ordinal < 4 ? TB_BIND_HELP + ordinal : ordinal - 4;
        if (ordinal >= 4 && i >= TB_BIND_LEFT)
            continue;
        char key[24];
        char label[160];
        tb_keybind_name(app->preferences.keys[i], key, sizeof(key));
        (void)snprintf(label, sizeof(label), "%s: %s", tb_keybind_action((size_t)i), key);
        popup_item(app, label, MENU_NOTE, 0, 0);
    }
    popup_item(app, "Ctrl+arrows: visible neighboring pane, controls or content", MENU_NOTE, 0, 0);
    popup_item(app, "Tab: controls | Enter: activate | Esc: return / cancel", MENU_NOTE, 0, 0);
    popup_item(app, "Alt+1/2/3: peek lower column | Esc: restore", MENU_NOTE, 0, 0);
    popup_item(app, "Row actions show shortcuts; letters stay literal in fields", MENU_NOTE, 0, 0);
    popup_item(app, "Config > Keybinds: complete editable keymap", MENU_NOTE, 0, 0);
}


static void context_choices(App_t *app)
{
    app->popup.count = 0;
    if (app->page == SYMBOL_MENU || app->page == SYMBOL_ARTIFACTS || app->page == SYMBOL_DETAILS) {
        symbol_choices(app);
    } else if (app->page == TRANSFER_REVIEW) {
        transfer_choices(app);
    } else if (app->page == ROW_MENU) {
        row_choices(app);
    } else if (app->page == HELP_MENU) {
        help_choices(app);
    } else if (app->menu >= 0) {
        int pane = app->menu;
        const char *const actions[] = {
            "Split right", "Split below", "Close selected tab", "Close split pane",
            "Resize dividers", "Fullscreen Source"
        };
        (void)snprintf(app->popup.title, sizeof(app->popup.title), "%s",
                       app->menu_actions ? "PANE ACTIONS"
                       : app->live || app->symbols.offline ? "SHOW VIEW" : "SHOW VIEW (DEMO)");
        int count = app->menu_actions
            ? (app->demo.panes[pane].tabs[app->demo.panes[pane].active] == TB_SOURCE ? 6 : 5)
            : TB_VIEW_COUNT;
        for (int i = 0; i < count; ++i) {
            char label[160];
            (void)snprintf(label, sizeof(label), "%s%s",
                           app->menu_actions ? actions[i] : tb_view_names[i],
                           !app->menu_actions && i == TB_PERIPHERALS
                               ? " [not implemented]" : "");
            popup_item(app, label, app->menu_actions ? PANE_ACTION : SHOW_VIEW, i, pane);
        }
        if (app->menu_actions)
            popup_item(app, "Expand / minimize lower partner", INTERACTION, TB_BIND_COUNT + 1, pane);
        popup_item(app, app->menu_actions ? "< Show views" : "Pane actions >", MENU_SECTION, 0, pane);
    } else if (app->page == CODE_MENU) {
        const TbDemoPane_t *tile = &app->demo.panes[app->code_pane];
        bool source = tile->tabs[tile->active] == TB_SOURCE;
        const CodeAction_e source_actions[] = {
            CODE_CHOOSE_FILE, CODE_FIND, CODE_LINE, CODE_STOPPED,
            CODE_SOURCE_SETTINGS, CODE_RUN_TO, CODE_FULLSCREEN
        };
        const CodeAction_e asm_actions[] = {
            CODE_ADDRESS, CODE_ASSEMBLY_STOP, CODE_FOLLOW_FRAME,
            CODE_SOURCE_SETTINGS, CODE_RAW, CODE_RUN_TO, CODE_IMAGE_MAP
        };
        int count = source ? 7 : tb_session_kind(app->debugger) == TB_SESSION_LOCAL ? 6 : 7;
        (void)snprintf(app->popup.title, sizeof(app->popup.title), "Code view actions");
        for (int i = 0; i < count; ++i) {
            CodeAction_e action = source ? source_actions[i] : asm_actions[i];
            char label[160];
            (void)snprintf(label, sizeof(label), "%s%s",
                           action == CODE_MIXED ? tb_code_view(tb_session_code(app->debugger),
                                                               app->code_pane)->mixed ? "[x] " : "[ ] " : "",
                           action == CODE_FULLSCREEN && app->fullscreen_source >= 0
                               ? "Restore tiled workspace" : code_labels[action]);
            popup_item(app, label, CODE_ACTION, action, app->code_pane);
        }
    } else if (app->page == MEMORY_MENU) {
        int                   pane = app->memory_pane;
        const TbMemoryView_t *view = tb_memory_view(tb_session_memory(app->debugger), pane);
        const char *const labels[] = {
            "Address / Read", "Refresh this range", "Cycle grouping: 1/2/4/8 bytes",
            "Byte count: 1 to 1024", "Previous range (read)", "Next range (read)"
        };
        const char *const units[] = {
            "Navigate address (no read)", "Refresh selected sample (hardware read)",
            "Return to byte memory (no read)", "", "Previous units (no read)", "Next units (no read)"
        };
        (void)snprintf(app->popup.title, sizeof(app->popup.title), "Memory inspection options");
        for (int i = 0; i < 6; ++i) {
            if (!view->mmio || i != 3)
                popup_item(app, view->mmio ? units[i] : labels[i], MEMORY_ACTION, i, pane);
        }
        popup_item(app, "Hardware watchpoint at selected row (first group)", MEMORY_ACTION, 7, pane);
        popup_item(app, "Temporary ranges: Add / Inspect / Authorize / Revoke", MEMORY_ACTION, 8, pane);
        if (!view->mmio)
            popup_item(app, "Edit selected row (ordinary writable RAM only)", MEMORY_ACTION, 9, pane);
        if (tb_memory_edit_state(tb_session_memory(app->debugger)) == TB_MEMORY_EDIT_UNCERTAIN)
            popup_item(app, "Reconcile uncertain write after explicit Refresh", MEMORY_ACTION, 11, pane);
    } else if (app->page == VARIABLE_MENU) {
        int           pane = app->variable_pane;
        TbDemoPane_t *tile = &app->demo.panes[pane];
        TbVariableView_e kind = tile->tabs[tile->active] == TB_LOCALS
            ? TB_VARIABLE_LOCALS : TB_VARIABLE_WATCHES;
        TbVariables_t *variables = tb_session_variables(app->debugger);
        const char *const labels[] = {
            "Read selected root (discard previous child page)",
            "Expand / collapse selected row (up to 32 children)", "Cycle selected value format",
            "Previous child page", "Next child page", "Add watch expression",
            kind == TB_VARIABLE_LOCALS ? "Refresh local names (no value read)" : "Remove selected watch",
            "Hardware data watchpoint..."
        };
        (void)snprintf(app->popup.title, sizeof(app->popup.title), "Locals / Watches inspection");
        for (int i = 0; i < 8; ++i)
            popup_item(app, labels[i], VARIABLE_ACTION, i, pane);
        if (tb_variables_row(variables, kind, (size_t)tile->row[tile->tabs[tile->active]]))
            popup_item(app, variable_edit_label(app, pane), VARIABLE_ACTION, 10, pane);
        if (tb_variables_edit_state(variables) == TB_VARIABLE_EDIT_UNCERTAIN)
            popup_item(app, "Reconcile uncertain write after explicit Read", VARIABLE_ACTION, 11, pane);
    } else if (app->page == NATIVE_BREAK_MENU) {
        TbBreakpoints_t *breaks = tb_session_breakpoints(app->debugger);
        (void)snprintf(app->popup.title, sizeof(app->popup.title),
            "Exact native breakpoint intent / installations");
        size_t count = tb_break_native_count(breaks);
        for (size_t i = app->native_break_page; i < count && i < app->native_break_page + 6; ++i) {
            TbNativeBreakView_t view;
            if (!tb_break_native_view(breaks, i, &view))
                continue;
            char label[240];
            (void)snprintf(label, sizeof(label), "Set %llu / member %llu | C%llu | %s | ignore %u | %s",
                (unsigned long long)view.set, (unsigned long long)view.identity,
                (unsigned long long)view.context, *view.backend ? view.backend : "uninstalled", view.ignore,
                view.reason);
            popup_item(app, label, NATIVE_BREAK_ACTION, 1, (int)i);
        }
        if (!count)
            popup_item(app, "No native breakpoint intent retained.", MENU_NOTE, 0, 0);
        popup_item(app, "Selected native location: complete identity and outcome", NATIVE_BREAK_ACTION, 6, 0);
        popup_item(app, "Retire selected managed set (preserve intent)", NATIVE_BREAK_ACTION, 2, 0);
        popup_item(app, "Forget selected fully retired / unavailable set", NATIVE_BREAK_ACTION, 3, 0);
        popup_item(app, "Explicitly reconcile known owned installations while stopped",
            NATIVE_BREAK_ACTION, 4, 0);
        if (app->native_break_page)
            popup_item(app, "Previous locations", NATIVE_BREAK_ACTION, -1, 0);
        if (app->native_break_page + 6 < count)
            popup_item(app, "Next locations", NATIVE_BREAK_ACTION, 5, 0);
        popup_item(app, "Back to workspace", BACK, 0, 0);
    } else if (app->page == BREAK_MENU) {
        int pane = app->break_pane;
        const TbBreakpoint_t *bp = tb_break_row(tb_session_breakpoints(app->debugger),
                                               (size_t)app->demo.panes[pane].row[TB_BREAKPOINTS]);
        const char *const labels[] = {
            "Add code breakpoint", bp && bp->enabled ? "Disable selected" : "Enable selected",
            "Remove selected", "Edit condition", "Set ignore count",
            app->break_hardware ? "[x] New breakpoint: Require hardware" : "[ ] New breakpoint: Default",
            "Refresh", "Add hardware data watchpoint..."
        };
        (void)snprintf(app->popup.title, sizeof(app->popup.title), "Breakpoint / data-watchpoint management");
        for (int i = 0; i < 8; ++i)
            popup_item(app, labels[i], BREAK_ACTION, i, pane);
        popup_item(app, "Exact native breakpoint intent / installations", NATIVE_BREAK_ACTION, 0, pane);
    } else {
        int                  pane = app->stack_pane;
        const TbStackView_t *view = tb_stack_view(tb_session_stack(app->debugger), pane);
        const char *const labels[] = {
            "Read / Refresh exact window (explicit bytes)", "Follow frame-0 SP (no byte read)",
            "Navigate literal address / signed SP offset", "Cycle 1/2/4/8-byte grouping (no read)",
            "Set requested byte count (1-1024; no read)", "Selected row: complete details / provenance",
            "Query selected-frame SP point (may be reconstructed)",
            "Query local/argument names, then select one address",
            "Declare bounds / growth direction (no permission)",
            "Inspect previous cached sample (no read)", "Inspect next cached sample (no read)",
            "Cancel active Stack operation", "Remove point annotations",
            "Temporary read ranges (separate from Memory)", "Previous address window (no read)",
            "Next address window (no read)"
        };
        (void)snprintf(app->popup.title, sizeof(app->popup.title), "%s", app->page == STACK_MENU
                       ? "Stack options" : app->page == STACK_NAMES_PAGE ? "Stack local/argument names"
                       : "Remove Stack point annotations");
        if (app->page == STACK_MENU) {
            if (view->guard_confirmation)
                popup_item(app, "[ Review session-wide no-call change ]", STACK_ACTION, ST_GUARD, pane);
            for (int i = 0; i < (int)(sizeof(labels) / sizeof(labels[0])); ++i)
                popup_item(app, labels[i], STACK_ACTION, i, pane);
        } else {
            size_t count = app->page == STACK_NAMES_PAGE ? view->name_count : view->point_count;
            for (size_t i = 0; i < count; ++i) {
                char label[160];
                if (app->page == STACK_NAMES_PAGE) {
                    (void)snprintf(label, sizeof(label), "%.100s%s", view->names[i].name,
                                   view->names[i].eligible ? " (query address)" : " (unsupported/ambiguous)");
                } else {
                    (void)snprintf(label, sizeof(label), "Remove @%zu: 0x%llx %.90s", i + 1,
                                   (unsigned long long)view->points[i].address, view->points[i].label);
                }
                popup_item(app, label, STACK_ACTION,
                           app->page == STACK_NAMES_PAGE ? ST_NAME_PICK : ST_POINT_REMOVE, (int)i);
            }
        }
    }
    if (app->menu < 0)
        popup_item(app, "[ Back ]", BACK, 0, 0);
}


static void draw_context_list(App_t *app)
{
    bool retain = app->popup.list && app->popup.selected >= 0 &&
                  app->popup.selected < app->popup.count;
    PopupItem_t previous = retain ? app->popup.items[app->popup.selected] : (PopupItem_t) {0};

    context_choices(app);
    int count = app->popup.count;
    if (retain) {
        int selected = app->popup.selected;
        /* Informational rows have no action identity. Preserve their ordinal
         * instead of repeatedly selecting the first note on each redraw. */
        bool same_note = previous.kind == MENU_NOTE && selected < count &&
            app->popup.items[selected].kind == MENU_NOTE;
        if (!same_note) {
            app->popup.selected = count - 1;
            for (int i = 0; i < count; ++i) {
                const PopupItem_t *item = &app->popup.items[i];
                if (item->kind == previous.kind && item->value == previous.value &&
                    item->pane == previous.pane) {
                    app->popup.selected = i;
                    break;
                }
            }
        }
    }
    int width = (int)strlen(app->popup.title) + 4;
    for (int i = 0; i < count; ++i) {
        int needed = (int)strlen(app->popup.items[i].label) +
                     (app->popup.items[i].kind == SHOW_VIEW ? 6 : 4) +
                     (app->popup.items[i].shortcut ? 6 : 0) +
                     (app->popup.items[i].unavailable ? 15 : 0);
        if (needed > width)
            width = needed;
    }
    TbRect_t bounds = {
        .x = 1,
        .y = 1,
        .w = COLS - 2,
        .h = LINES - 3
    };
    TbRect_t card = tb_dropdown_rect(app->popup.trigger.rect, bounds, width, count < 2 ? 2 : count);
    int visible   = card.h - 3;
    int scrolling = count - 1;
    if (app->popup.selected >= count)
        app->popup.selected = count - 1;
    if (app->popup.selected < 0)
        app->popup.selected = 0;
    if (app->popup.rect.w != card.w || app->popup.rect.h != card.h) {
        if (app->popup.selected < app->popup.offset)
            app->popup.offset = app->popup.selected;
        if (app->popup.selected >= app->popup.offset + visible)
            app->popup.offset = app->popup.selected - visible + 1;
    }
    TbScroll_t bar = axis_scroll(scrolling, visible, app->popup.offset);
    app->popup.offset = bar.offset;
    app->popup.rect   = card;
    app->popup.list   = true;
    app->count        = 0;
    app->focus        = app->popup.selected;
    tb_fill(card, TB_PANEL);
    tb_border(card, TB_BORDER, false);
    tb_text(card.y, card.x + 2, card.w - 4, TB_PINK, A_BOLD, app->popup.title);
    for (int i = 0; i < count; ++i) {
        PopupItem_t *item = &app->popup.items[i];
        if (i == count - 1) {
            button(app, card.y + card.h - 2, card.x + 1, card.w - 3,
                   item->label, item->kind, item->value, item->pane);
        } else if (i >= bar.offset && i < bar.offset + visible) {
            button(app, card.y + 1 + i - bar.offset, card.x + 1, card.w - 3,
                   item->label, item->kind, item->value, item->pane);
            if (item->kind == SHOW_VIEW &&
                tb_demo_has_view(&app->demo.panes[item->pane], (TbView_e)item->value)) {
                TbStyle_e style = i == app->focus ? TB_SELECTED : TB_SURFACE;
                int y = card.y + 1 + i - bar.offset;
                tb_style(style, A_BOLD);
                if (MB_CUR_MAX > 1 && wcwidth(L'\u25cf') == 1) {
                    (void)mvaddnwstr(y, card.x + card.w - 4, L"\u25cf", 1);
                } else {
                    tb_text(y, card.x + card.w - 4, 1, style, A_BOLD, "*");
                }
            }
        } else {
            (void)add_control(app, (TbRect_t) {0}, item->kind, item->value, item->pane);
        }
        if (i != count - 1 && i >= bar.offset && i < bar.offset + visible) {
            int y = card.y + 1 + i - bar.offset;
            TbStyle_e style = i == app->focus ? TB_SELECTED : TB_SURFACE;
            int end = card.x + card.w - 3;
            if (item->unavailable) {
                tb_text(y, card.x + 1, card.w - 3, style, A_DIM, item->label);
                tb_text(y, end - 13, 13, style, A_DIM | A_BOLD, "[unavailable]");
                end -= 15;
            }
            if (item->shortcut) {
                char key[24];
                tb_keybind_name(item->shortcut, key, sizeof(key));
                tb_text(y, end - (int)strlen(key), (int)strlen(key), style, A_BOLD, key);
            }
        }
    }
    if (bar.maximum > 0) {
        TbRect_t track = tb_scrollbar_track(card, false);
        tb_render_scrollbar(track, bar, false);
        (void)add_control(app, track, POPUP_SCROLLBAR, 0, 0);
    }
}


static void draw_context_summary(const App_t *app)
{
    char summary[1000];
    int selected = app->popup.selected;
    if (selected >= 0 && selected < app->popup.count && app->popup.items[selected].unavailable) {
        tb_text(LINES - 2, 1, COLS - 2, TB_ORANGE, A_BOLD, app->popup.items[selected].unavailable);
        return;
    }
    if (app->page == TRANSFER_REVIEW) {
        tb_text(LINES - 2, 1, COLS - 2, TB_CYAN, 0, app->transfer.text);
        (void)snprintf(summary, sizeof(summary),
                       "%s | Choose a destination; replacing a draft grants no access.",
                       tb_session_state_name(app->debugger));
        tb_text(LINES - 1, 1, COLS - 2, TB_MUTED, 0, summary);
    } else if (app->page == MEMORY_MENU) {
        const TbMemoryView_t *view = tb_memory_view(tb_session_memory(app->debugger), app->memory_pane);
        (void)snprintf(summary, sizeof(summary), "Pane %d | requested range %u bytes | grouping %uB | %s",
                       app->memory_pane + 1, view->length, view->grouping,
                       view->mmio ? "MMIO: explicit hardware reads only" : "Reads and edits are explicit");
        tb_text(LINES - 2, 1, COLS - 2, TB_CYAN, 0, summary);
    } else if (app->page == BREAK_MENU) {
        const TbBreakpoint_t *row = tb_break_row(tb_session_breakpoints(app->debugger),
            (size_t)app->demo.panes[app->break_pane].row[TB_BREAKPOINTS]);
        if (row) {
            char safe[1200];
            (void)snprintf(summary, sizeof(summary), "Selected %s | %.400s | %.400s",
                           row->id, row->location, row->condition);
            tb_code_safe(safe, sizeof(safe), summary, strlen(summary));
            tb_text(LINES - 2, 1, COLS - 2, TB_CYAN, 0, safe);
        }
    } else if (app->page == VARIABLE_MENU) {
        const TbDemoPane_t *pane = &app->demo.panes[app->variable_pane];
        TbView_e view = pane->tabs[pane->active];
        TbVariables_t *variables = tb_session_variables(app->debugger);
        const TbVariable_t *row = tb_variables_row(variables,
            view == TB_LOCALS ? TB_VARIABLE_LOCALS : TB_VARIABLE_WATCHES, (size_t)pane->row[view]);
        if (row) {
            (void)snprintf(summary, sizeof(summary), "%.255s | %.191s | %s | children %u, page %u | %s",
                           row->name, row->type, tb_variables_format_name(row->format), row->children,
                           row->first / TB_VARIABLE_CHILDREN + 1,
                           row->format_pending ? "format read required; value is natural"
                               : row->fresh ? "sampled" : "read required");
            tb_fill((TbRect_t) {
                .x = 0,
                .y = LINES - 2,
                .w = COLS,
                .h = 2
            }, TB_WORKSPACE);
            tb_text(LINES - 2, 1, COLS - 2, TB_CYAN, 0, summary);
            (void)snprintf(summary, sizeof(summary), "%s | Value: %.800s",
                           tb_session_state_name(app->debugger), row->value);
            tb_text(LINES - 1, 1, COLS - 2, row->fresh ? TB_GREEN : TB_MUTED, 0, summary);
        }
    }
}


static void row_details(App_t *app, int pane)
{
    if (pane < 0 || pane >= TB_MAX_PANES || !tb_layout_has_pane(&app->layout, pane))
        return;

    char raw[8192];
    raw[0] = 0;
    TbDemoPane_t *tile = &app->demo.panes[pane];
    TbView_e view = tile->tabs[tile->active];
    int row = tile->row[view];
    TbNativeWatchView_t native;
    TbSymbolPreparedView_t intent;
    if (view == TB_WATCHES && row >= 0 && tb_variables_native_sample(tb_session_variables(app->debugger),
        (size_t)row, &native, &intent)) {
        char bytes[TB_SYMBOL_SCALAR_BYTES * 2 + 1] = {0};
        for (size_t i = 0; i < native.raw_bytes && i < TB_SYMBOL_SCALAR_BYTES; ++i)
            (void)snprintf(bytes + i * 2, sizeof(bytes) - i * 2, "%02x", native.raw[i]);
        (void)snprintf(raw, sizeof(raw),
            "Native exact selection: context %llu; content %llu; kind %u; "
            "section %llu; unit 0x%llx; record 0x%llx\n"
            "%s\nType: %s\nValue: %s\nRaw object bytes in address order: %s\n%s\n"
            "Pointer values describe pointer-object storage; no pointee is read. "
            "Unnamed enum values describe storage representability, not source-language validity. "
            "Transfer, formatting and these details never authorize access.",
            (unsigned long long)intent.capture.context, (unsigned long long)intent.capture.content,
            (unsigned)intent.location.record.kind, (unsigned long long)intent.location.record.section_index,
            (unsigned long long)intent.location.record.unit_offset,
            (unsigned long long)intent.location.record.record_offset,
            native.fresh ? "Sample belongs to the current stopped context" : "UNREAD / STALE / UNAVAILABLE",
            native.type, native.value, native.raw_bytes ? bytes : "unavailable", native.error);
    } else if (!app->live) {
        (void)snprintf(raw, sizeof(raw), "DEMO only. No target values, provenance or access permissions.");
    } else if (view == TB_LOCALS || view == TB_WATCHES) {
        TbVariableView_e kind = view == TB_LOCALS ? TB_VARIABLE_LOCALS : TB_VARIABLE_WATCHES;
        TbVariables_t *variables = tb_session_variables(app->debugger);
        const TbVariable_t *value = row < 0 ? NULL : tb_variables_row(variables, kind, (size_t)row);
        (void)snprintf(raw, sizeof(raw),
            "Cached variable details. %s\n%s\nName: %s\nType: %s\nValue: %s\n"
            "* marks a changed sample; ? requires Read; ! is unavailable.\n"
            "Read authorizes only the selected operation at the current stopped context. "
            "Expansion may inspect pointed-to storage. A pointer does not establish ordinary RAM.\n"
            "Edit state: %d. %s",
            value && value->fresh ? "Sample recorded in the current context."
                : "Unread or stale; no current value proven.",
            tb_variables_error(variables, kind), value ? value->name : "No selected row",
            value ? value->type : "", value ? value->value : "",
            (int)tb_variables_edit_state(variables), tb_variables_edit_error(variables));
    } else if (view == TB_MEMORY) {
        TbMemory_t *memory = tb_session_memory(app->debugger);
        const TbMemoryView_t *sample = tb_memory_view(memory, pane);
        TbMemoryDraft_t draft;
        char native_details[1024] = "";
        if (tb_memory_draft(memory, pane, &draft) && draft.kind == TB_MEMORY_DRAFT_NATIVE)
            (void)snprintf(native_details, sizeof(native_details),
                "Native draft: context %llu, content %llu, section %llu, unit 0x%llx, record 0x%llx. "
                "Go resolves pointer-object storage, never its pointee. Transfer grants no access. "
                "Displayed bytes belong to the last explicit read, not to an unapplied draft.\n",
                (unsigned long long)draft.context, (unsigned long long)draft.record.content_id,
                (unsigned long long)draft.record.section_index, (unsigned long long)draft.record.unit_offset,
                (unsigned long long)draft.record.record_offset);
        if (sample->native) {
            size_t used = strlen(native_details);
            (void)snprintf(native_details + used, sizeof(native_details) - used,
                "Native configuration: context %llu, content %llu, section %llu, unit 0x%llx, "
                "record 0x%llx. Bytes remain stale until a complete explicit read succeeds.\n",
                (unsigned long long)sample->native_context,
                (unsigned long long)sample->native_record.content_id,
                (unsigned long long)sample->native_record.section_index,
                (unsigned long long)sample->native_record.unit_offset,
                (unsigned long long)sample->native_record.record_offset);
        }
        int written = snprintf(raw, sizeof(raw),
            "%sMemory draft: %ls\nConfigured expression: %s\nAddress: 0x%llx. Requested: %u bytes. "
            "Available: %zu bytes. %s\n%s\n%s\n"
            "Unknown regions are not automatic-read permission. Mapping readability is not proof "
            "of side-effect-free storage. MMIO requires its separate reviewed setup, exact width "
            "and range consent. Writes require separate Review/Apply and explicit verification.\n%s\n",
            native_details, app->memory_input[pane], sample->expression, (unsigned long long)sample->address,
            sample->length, sample->readable,
            tb_memory_stale(memory, pane) ? "STALE / UNREAD" : "Current sample",
            sample->error, sample->register_error, tb_memory_edit_error(memory));
        size_t used = written > 0 && (size_t)written < sizeof(raw) ? (size_t)written : 0;
        for (unsigned i = 0; i < TB_MEMORY_RANGES; ++i) {
            const TbMemoryRange_t *range = tb_memory_range(memory, pane, i);
            if (!range || !range->used || used >= sizeof(raw))
                continue;
            written = snprintf(raw + used, sizeof(raw) - used,
                "Range %u: [0x%llx, 0x%llx), %s, %s. Side effects: %s\n", i + 1,
                (unsigned long long)range->begin, (unsigned long long)range->end,
                range->policy == TB_MEMORY_MMIO ? "MMIO" : "ordinary declaration",
                tb_memory_range_authorized(memory, pane, i) ? "authorized now" : "not authorized",
                *range->risks ? range->risks : "UNKNOWN");
            if (written < 0 || (size_t)written >= sizeof(raw) - used)
                break;
            used += (size_t)written;
        }
    } else if (view == TB_REGISTERS) {
        TbRegisters_t *registers = tb_session_registers(app->debugger);
        const TbRegister_t *sample = row < 0 ? NULL : tb_registers_row(registers, (size_t)row);
        (void)snprintf(raw, sizeof(raw),
            "CPU register: %s\nCached value: %s\n%s\n%s\n%s\n"
            "Register editability is not proof that every bit is physically writable. "
            "Review/Apply is separate from explicit Verify. No automatic retry or rollback.",
            sample ? sample->name : "No selected row", sample ? sample->value : "",
            sample && sample->fresh && sample->available && !sample->truncated
                ? "Complete current sample" : "Unavailable, stale or truncated sample",
            tb_registers_error(registers), tb_registers_edit(registers)->message);
    } else if (view == TB_SOURCE || view == TB_DISASSEMBLY) {
        const TbCodeView_t *code = tb_code_view(tb_session_code(app->debugger), pane);
        (void)snprintf(raw, sizeof(raw), "Source path: %s\n%s\n%s\n%s\n"
            "Browsing does not move the program counter. Native physical Source/symbol actions "
            "remain separate Symbol Engine consumer gates.", code->path, code->source_error,
            code->assembly_error, code->stale ? "Historical / stale metadata" : "Current code context");
    } else {
        (void)snprintf(raw, sizeof(raw), "Use this view's existing details and action controls.");
    }

    size_t used = 0;
    for (const char *part = raw; *part && used < sizeof(app->details.text) - 1;) {
        size_t count = strcspn(part, "\n");
        tb_code_safe(app->details.text + used, sizeof(app->details.text) - used, part, count);
        used += strlen(app->details.text + used);
        part += count;
        if (*part && used < sizeof(app->details.text) - 1) {
            app->details.text[used++] = '\n';
            ++part;
        }
    }
    app->details.text[used] = 0;
    app->details.offset = 0;
    page(app, ROW_DETAILS);
}


static void draw_row_details(App_t *app)
{
    TbRect_t card = menu_card(app, 100, LINES - 4);
    int width = card.w - 4;
    int visible = card.h - 5;
    int total = paragraph_rows(app->details.text, width);
    int maximum = total > visible ? total - visible : 0;
    if (app->details.offset > maximum)
        app->details.offset = maximum;
    if (app->details.offset < 0)
        app->details.offset = 0;

    int row = 0;
    const char *part = app->details.text;
    while (*part) {
        int length = paragraph_chunk(part, width);
        if (row >= app->details.offset && row < app->details.offset + visible) {
            char text[512];
            (void)snprintf(text, sizeof(text), "%.*s", length, part);
            tb_text(card.y + 2 + row - app->details.offset, card.x + 2, width, TB_PANEL, 0, text);
        }
        part += length;
        while (*part == ' ' || *part == '\n')
            ++part;
        ++row;
    }
    (void)snprintf(app->popup.title, sizeof(app->popup.title), "Cached details / safety and provenance");
    button(app, card.y + card.h - 2, card.x + 2, 10, "[ Back ]", BACK, 0, 0);
    button(app, card.y + card.h - 2, card.x + 14, 12, "Previous", DETAILS_ACTION, -1, 0);
    button(app, card.y + card.h - 2, card.x + 28, 10, "Next", DETAILS_ACTION, 1, 0);
}


static size_t console_locations(const App_t *app, size_t ordinal, TbNativeBreakView_t *selected)
{
    TbBreakpoints_t *breaks = tb_session_breakpoints(app->debugger);
    size_t count = 0;
    for (size_t i = 0; i < tb_break_native_count(breaks); ++i) {
        TbNativeBreakView_t view;
        if (!tb_break_native_view(breaks, i, &view) ||
            (!*view.backend && view.state != TB_NATIVE_BREAK_PENDING &&
             view.state != TB_NATIVE_BREAK_DISABLED && view.state != TB_NATIVE_BREAK_RETIRING &&
             view.state != TB_NATIVE_BREAK_UNCERTAIN))
            continue;
        if (count == ordinal && selected)
            *selected = view;
        ++count;
    }

    return count;
}


static void draw_console_review(App_t *app)
{
    TbGdbConsoleView_t review  = tb_session_console_view(app->debugger);
    TbRect_t           card    = menu_card(app, 96, 13);
    const char        *command = review.command ? review.command : "";
    size_t             bytes   = strlen(command);
    size_t             offset  = app->console_review_offset;
    if (offset > bytes)
        offset = 0;

    menu_paragraph(
        card, 0, 4,
        "Sending an arbitrary Console command permanently disables the guarded native DSO breakpoint "
        "profile for this GDB process. Restoring eligibility requires an explicitly started fresh "
        "frontend-configured GDB session. Symbol-bound live reads and code actions also become unavailable.",
        TB_ORANGE);
    char summary[160];
    (void)snprintf(summary, sizeof(summary), "Guarded installations: %zu | pending: %zu | command: %zu bytes",
                   review.inventory.installed, review.inventory.pending, bytes);
    tb_text(card.y + 4, card.x + 2, card.w - 4, TB_PANEL, A_BOLD, summary);
    TbNativeBreakView_t installation = {0};
    size_t locations = console_locations(app, app->console_review_location, &installation);
    if (locations && app->console_review_location >= locations) {
        app->console_review_location = 0;
        (void)console_locations(app, 0, &installation);
    }
    if (app->console_review_locations) {
        (void)snprintf(summary, sizeof(summary), "Backend installation: %s",
            *installation.backend ? installation.backend : "not yet established");
        tb_text(card.y + 6, card.x + 2, card.w - 4, TB_CYAN, 0, summary);
        (void)snprintf(summary, sizeof(summary), "Set %llu / member %llu",
            (unsigned long long)installation.set, (unsigned long long)installation.identity);
        tb_text(card.y + 7, card.x + 2, card.w - 4, TB_CYAN, 0, summary);
        (void)snprintf(summary, sizeof(summary), "Current owned/pending ledger %zu / %zu",
            locations ? app->console_review_location + 1 : 0, locations);
        tb_text(card.y + 8, card.x + 2, card.w - 4, TB_MUTED, 0, summary);
    } else {
        for (size_t row = 0; row < 2; ++row) {
            size_t begin = offset + row * 16;
            if (begin > bytes)
                break;
            size_t length = bytes - begin;
            if (length > 16)
                length = 16;
            char safe[65];
            tb_code_safe(safe, sizeof(safe), command + begin, length);
            tb_text(card.y + 6 + (int)row, card.x + 2, card.w - 4, TB_CYAN, 0, safe);
        }
        (void)snprintf(summary, sizeof(summary), "Command bytes %zu-%zu of %zu (escaped display)",
                       bytes ? offset + 1 : 0, offset + 32 < bytes ? offset + 32 : bytes, bytes);
        tb_text(card.y + 8, card.x + 2, card.w - 4, TB_MUTED, 0, summary);
    }
    menu_paragraph(card, 9, 2, review.reason ? review.reason : "", TB_ORANGE);
    button(app, card.y + 11, card.x + 2, 10, "[ Cancel ]", CONSOLE_REVIEW_ACTION, 0, 0);
    if (app->console_review_locations ? app->console_review_location > 0 : offset > 0)
        button(app, card.y + 11, card.x + 13, 8, "[ Prev ]", CONSOLE_REVIEW_ACTION, -1, 0);
    if (app->console_review_locations ? app->console_review_location + 1 < locations : offset + 32 < bytes)
        button(app, card.y + 11, card.x + 22, 8, "[ Next ]", CONSOLE_REVIEW_ACTION, 1, 0);
    if (locations)
        button(app, card.y + 11, card.x + 31, 14,
            app->console_review_locations ? "[ Command ]" : "[ Locations ]", CONSOLE_REVIEW_ACTION, 4, 0);
    if (review.state == TB_GDB_CONSOLE_STALE || review.state == TB_GDB_CONSOLE_FAILED)
        button(app, card.y + 11, card.x + card.w - 28, 12, "[ Refresh ]", CONSOLE_REVIEW_ACTION, 2, 0);
    if (review.state == TB_GDB_CONSOLE_REVIEW)
        button(app, card.y + 11, card.x + card.w - 15, 13, "[ Authorize ]", CONSOLE_REVIEW_ACTION, 3, 0);
}


static void draw_page(App_t *app)
{
    if (app->page == CONSOLE_REVIEW && app->console_review_pending &&
        tb_session_console_view(app->debugger).state == TB_GDB_CONSOLE_NONE) {
        int pane = app->console_review_pane;
        app->command_input[pane][0] = 0;
        app->command_cursor[pane] = 0;
        page(app, WORKSPACE);
    }

    if (app->popup.restore && app->page == WORKSPACE && app->popup.base == WORKSPACE)
        app->content_pane = app->popup.content;

    if (app->live && app->page != WORKSPACE && !app->popup.active) {
        for (int id = 0; id < TB_MAX_PANES; ++id) {
            bool inspecting = (stack_page(app->page) && id == app->stack_pane) ||
                              ((app->page == MEMORY_RANGES || app->page == MEMORY_RANGE ||
                                app->page == MEMORY_CONSENT || app->page == MEMORY_RANGE_INPUT) &&
                               app->memory_pane == tb_memory_stack_client(id));

            tb_stack_visible(tb_session_stack(app->debugger), id, inspecting);
        }
    }

    app->viewport_refocus = app->count > 0 &&
        ((app->page == KEYBINDS && !app->key_confirm) ||
         (app->page == SCRIPT_LIST && !app->script_refocus));
    if (app->viewport_refocus) {
        app->viewport_focus = app->controls[app->focus];
        app->focus = -1;
    }

    app->count           = 0;
    app->command_caret_y = -1;

    (void)leaveok(stdscr, TRUE);
    tb_fill((TbRect_t) {
        0,
        0,
        COLS,
        LINES
    }, TB_WORKSPACE);
    app->popup.card = (TbRect_t) {0};
    if (app->popup.active && COLS >= 80 && LINES >= 20) {
        int focus = app->focus;
        Page_e overlay = app->page;
        app->page = app->popup.base;
        app->focus = -1;
        if (app->popup.base == CONFIGURE) {
            int scroll = app->form_scroll;
            size_t cursor = app->cursor;
            app->popup.active = false;
            app->form_scroll = app->popup.form_scroll;
            draw_form(app, false);
            app->form_scroll = scroll;
            app->cursor = cursor;
            app->popup.active = true;
        } else {
            int content = app->content_pane;
            app->content_pane = app->popup.content;
            draw_workspace(app);
            app->content_pane = content;
            frame_display_present(app);
        }
        draw_vim_fields(app, true);
        app->page = overlay;
        for (int i = 0; i < app->count; ++i) {
            Control_t control = app->controls[i];
            if (control.kind == app->popup.trigger.kind && control.value == app->popup.trigger.value &&
                control.pane == app->popup.trigger.pane && control.kind != BODY) {
                app->popup.trigger.rect = control.rect;
                break;
            }
        }
        app->count = 0;
        app->focus = focus;
        app->command_caret_y = -1;
    }
    if (COLS < 80 || LINES < 20) {
        char dimensions[64];
        (void)snprintf(dimensions, sizeof(dimensions), "Current: %dx%d", COLS, LINES);
        tb_text(0, 0, COLS, TB_ORANGE, A_BOLD, "Terminal too small");
        tb_text(1, 0, COLS, TB_PANEL, 0, dimensions);
        tb_text(2, 0, COLS, TB_PANEL, 0, "Resize to at least 80x20.");
        tb_text(4, 0, COLS, TB_PANEL, 0, "State retained. Ctrl+Q quits.");
    } else if (app->page == LAUNCHER) {
        draw_launcher(app);
    } else if (app->page == KEYBINDS) {
        draw_keybinds(app);
    } else if (app->page == CONFIG_MENU || app->page == THEMES) {
        draw_config(app);
    } else if (app->page == THEME_PREVIEW) {
        draw_theme_preview(app);
    } else if (app->page == CONFIGURE || app->page == REVIEW) {
        draw_form(app, app->page == REVIEW);
    } else if (app->page == SCRIPT_LIST) {
        draw_scripts(app);
    } else if (app->page == SETUP_MENU || app->page == SETUP_SAVE || app->page == SETUP_INFO ||
               app->page == SETUP_RESTORE_REVIEW) {
        draw_setup(app);
    } else if (app->page == NATIVE_SOURCE_REVIEW) {
        TbRect_t card = menu_card(app, 90, 10);
        char proposal[160];
        (void)snprintf(proposal, sizeof(proposal), "Requested line %llu; compiled line %llu proposed.",
            (unsigned long long)app->native_source.line, (unsigned long long)app->native_source.proposed);
        menu_paragraph(card, 0, 2, proposal, TB_ORANGE);
        menu_paragraph(card, 3, 3,
            "No breakpoint has been installed. Confirm this compiled line explicitly; all supported compiled "
            "locations form one managed set. Ignore counts apply independently to each location.", TB_PANEL);
        button(app, card.y + 8, card.x + 2, 12, "[ Cancel ]", NATIVE_SOURCE_ACTION, 0, 0);
        button(app, card.y + 8, card.x + card.w - 25, 23, "[ Use compiled line ]",
            NATIVE_SOURCE_ACTION, 1, 0);
    } else if (app->page == CONSOLE_REVIEW) {
        draw_console_review(app);
    } else if (app->page == ROW_DETAILS) {
        draw_row_details(app);
    } else if (dropdown_page(app->page)) {
        draw_context_list(app);
    } else if (app->page == RAM_REVIEW) {
        draw_ram_review(app);
    } else if (app->page == IMAGE_REVIEW) {
        draw_image_review(app);

    } else if (stack_page(app->page)) {
        draw_stack_pages(app);

    } else if (app->page == MEMORY_RANGES || app->page == MEMORY_RANGE || app->page == MEMORY_CONSENT ||
               app->page == MMIO_SETUP) {
        draw_memory_ranges(app);

    } else if (app->page == VARIABLE_EDIT) {
        draw_variable_edit(app);
    } else if (app->page == REGISTER_EDIT) {
        draw_register_edit(app);
    } else if (app->page == PROFILE_LIST || app->page == PROFILE_OPTIONS || app->page == PROFILE_ITEMS ||
               app->page == PROFILE_CONFIRM) {
        draw_profiles(app);
    } else if (app->page == CODE_FILES) {
        draw_code_files(app);
    } else if (app->page == SOURCE_SETTINGS) {
        draw_source_settings(app);
    } else if (editing_page(app)) {
        draw_input(app);
    } else if (app->page == CLOSE_CONFIRM || app->page == RESET_CONFIRM) {
        bool closing = app->page == CLOSE_CONFIRM;
        draw_header(app, closing ? (app->exit_after_close ? "Quit application?"
            : app->session ? "Disconnect target session?"
            : "Close native session?")
            : app->live ? "Reset and halt target?"
            : "Reset DEMO state?");

        TbRect_t card = menu_card(app, 88, closing && app->session == 1 ? 12 : 10);
        const char *question =
            closing
                ? (app->session
                    ? "Disconnect from the existing server? Running targets are interrupted first; server "
                       "controls the final target state."
                    : tb_session_attached(app->debugger) ? "Detach and resume the attached process?"
                    : "Terminate the launched program and close GDB?")
                : app->live ? "Reset and halt the connected OpenOCD target?"
                : "Reset simulated execution?";

        menu_paragraph(card, 1, 3, question, TB_ORANGE);
        menu_paragraph(
            card, 4, 2,
            closing
                ? (app->exit_after_close ? "After closing, quit The Bugger. Cancel keeps debugging."
                    : "After closing, return to the launcher. Cancel keeps debugging.")
                : app->live
                ? "Explicit reset; target scripts/hardware determine reset behavior. No firmware is "
                "programmed."
                : "No hardware or process will be reset.",
            TB_MUTED);
        if (closing && app->session == 1) {
            button(app, card.y + card.h - 5, card.x + 2, card.w - 4,
                   app->close_resume ? "Target on disconnect: Resume (backend-dependent)"
                       : "Target on disconnect: Leave halted (backend-dependent)",
                   CLOSE_POLICY, 0, 0);
            menu_paragraph(
                card, card.h - 4, 2,
                "Only an owned OpenOCD is stopped; custom detach events may override target state.",
                TB_MUTED);
        }

        button(app, card.y + card.h - 2, card.x + 2, 14, "[ Cancel ]", CANCEL_RESET, 0, 0);
        button(app, card.y + card.h - 2, card.x + card.w - 26, 24,
               closing ? (app->exit_after_close ? "[ Close session & quit ]" : "[ Close session ]")
                   : app->live ? "[ Reset and halt ]"
                   : "[ Reset DEMO state ]",
               closing ? CLOSE_ACCEPT : CONFIRM_RESET, 0, 0);
    } else {
        if (app->menu >= 0)
            app->focus = -1;
        draw_workspace(app);
    }

    if (COLS >= 80 && LINES >= 20) {
        if (app->page == WORKSPACE && app->menu >= 0) {
            draw_vim_fields(app, true);
            for (int i = 0; i < app->count; ++i) {
                Control_t control = app->controls[i];
                if (control.kind == MENU && control.pane == app->menu) {
                    app->popup.trigger.rect = control.rect;
                    break;
                }
            }
            if (app->menu_focus) {
                app->popup.selected = 0;
                app->popup.offset   = 0;
                app->popup.drag     = -1;
                app->menu_focus     = false;
            }
            app->command_caret_y = -1;
            draw_context_list(app);
        } else if (app->popup.active && !dropdown_page(app->page) && app->popup.card.w > 0) {
            tb_border(app->popup.card, TB_BORDER, false);
            tb_text(app->popup.card.y + 1, app->popup.card.x + 2, app->popup.card.w - 4,
                    TB_PINK, A_BOLD, app->popup.title);
        }
        if (app->popup.active || app->popup.list) {
            char hints[192];
            (void)snprintf(hints, sizeof(hints), "%s%sTab / arrows / Enter | Esc back | Ctrl+Q quit app",
                           app->live && app->popup.base == WORKSPACE
                               ? tb_session_state_name(app->debugger) : "",
                           app->live && app->popup.base == WORKSPACE ? " | " : "");
            draw_footer(footer_message(app), hints, TB_STATUS_TEXT, TB_HINT_TEXT);
        }
        if (app->popup.list)
            draw_context_summary(app);
        if (app->popup.restore && app->page == app->popup.base && app->menu < 0) {
            app->popup.restore = false;
            if (app->popup.base == WORKSPACE)
                app->content_pane = app->popup.content;
            for (int i = 0; i < app->count; ++i) {
                Control_t control = app->controls[i];
                if (control.kind == app->popup.trigger.kind && control.value == app->popup.trigger.value &&
                    control.pane == app->popup.trigger.pane) {
                    app->focus = i;
                    break;
                }
            }
        }
    }

    if (app->console_review_restore && app->page == WORKSPACE) {
        for (int i = 0; i < app->count; ++i) {
            Control_t control = app->controls[i];
            if (control.kind == COMMAND_FIELD && control.pane == app->console_review_pane) {
                app->focus = i;
                app->field_tracking = true;
                app->field_page = WORKSPACE;
                app->field_identity = control;
                app->field_insert = app->console_review_insert;
                app->console_review_restore = false;
                break;
            }
        }
    }

    /* An offscreen selection keeps its identity without a mouse hit region. */
    if (app->viewport_refocus && app->focus < 0 && app->count > 0) {
        Control_t selected = app->viewport_focus;
        app->focus = add_control(app, (TbRect_t) {0}, selected.kind, selected.value, selected.pane);
    }

    app->viewport_refocus = false;
    if (app->focus < 0 || app->focus >= app->count)
        app->focus = app->count > 0 ? app->count - 1 : 0;
}


/* Rectangles are rebuilt by rendering; identities survive scrollbar and tab changes. */
static bool same_control(Control_t a, Control_t b)
{
    return a.kind == b.kind && a.value == b.value && a.pane == b.pane;
}


static bool navigable(const App_t *app, Control_t control)
{
    return exposed_control(app, control) && control.rect.w > 0 && control.rect.h > 0 &&
           control.kind != BODY && control.kind != SCROLLBAR && control.kind != HSCROLLBAR &&
           control.kind != KEY_SCROLLBAR && control.kind != SCRIPT_SCROLLBAR &&
           control.kind != THEME_SCROLLBAR && control.kind != POPUP_SCROLLBAR && control.kind != DIVIDER;
}


static void leave_content(App_t *app)
{
    app->content_pane = -1;
    app->focus        = 0;
    for (int i = 0; i < app->count; ++i) {
        if (navigable(app, app->controls[i]) && same_control(app->controls[i], app->last_control)) {
            app->focus = i;
            break;
        }
    }
}


static bool text_control(const App_t *app, Control_t control)
{
    return control.kind == MEMORY_FIELD || control.kind == COMMAND_FIELD ||
           (control.kind == FIELD &&
            (editing_page(app) || (app->page == CONFIGURE && !((app->session < 2 && control.value == 0) ||
                                                               (app->session == 1 && control.value == 8) ||
                                                               (app->session == 2 && control.value == 3)))));
}


static wchar_t *editable_value(App_t *app, Control_t control, size_t **cursor)
{
    *cursor = &app->cursor;
    if (control.kind == MEMORY_FIELD) {
        *cursor = &app->memory_cursor[control.pane];
        return app->memory_input[control.pane];
    }

    if (control.kind == COMMAND_FIELD) {
        *cursor = &app->command_cursor[control.pane];
        return app->command_input[control.pane];
    }

    return editing_page(app) ? app->input : app->forms[app->session].values[control.value];
}


static void sync_field(App_t *app)
{
    if (!app->count || !app->preferences.vim || !text_control(app, app->controls[app->focus])) {
        app->field_tracking       = app->field_insert = false;
        app->field_delete_pending = false;
        return;
    }

    Control_t control = app->controls[app->focus];
    if (!app->field_tracking || app->field_page != app->page || !same_control(control, app->field_identity)) {
        app->field_insert         = false;
        app->field_delete_pending = false;
        app->field_identity       = control;
        app->field_page           = app->page;
        app->field_tracking       = true;
    }
}


static void draw_vim_fields(App_t *app, bool underlay)
{
    if (!app->preferences.vim)
        return;

    for (int i = 0; i < app->count; ++i) {
        Control_t control = app->controls[i];
        if (!text_control(app, control) || control.rect.w <= 0 || control.rect.h <= 0)
            continue;

        TbRect_t rect = control.rect;

        bool     focused     = i == app->focus;
        size_t  *cursor;
        wchar_t *value       = editable_value(app, control, &cursor);
        size_t   idle_cursor = 0;

        if (!focused && control.kind != MEMORY_FIELD && control.kind != COMMAND_FIELD)
            cursor = &idle_cursor;

        size_t length = wcslen(value);
        if (*cursor > length)
            *cursor = length;

        if (focused && !app->field_insert && length && *cursor == length)
            --*cursor;

        if (rect.w < 4)
            continue;

        size_t start = 0;
        int    cells = 0;

        for (size_t at = *cursor; at; --at) {
            int width = wcwidth(value[at - 1]);
            cells += width > 0 ? width : 1;
            if (cells >= rect.w - 3) {
                start = at;
                break;
            }
        }

        tb_fill(rect, TB_SURFACE);

        TbStyle_e edge = !focused ? TB_BORDER : app->field_insert ? TB_GREEN : TB_CYAN;
        tb_style(edge, focused ? A_BOLD : 0);
        (void)mvaddch(rect.y, rect.x, ACS_VLINE);
        (void)mvaddch(rect.y, rect.x + rect.w - 1, ACS_VLINE);
        if (!*value && (control.kind == MEMORY_FIELD || control.kind == COMMAND_FIELD)) {
            tb_text(rect.y, rect.x + 1, rect.w - 2, TB_SURFACE, A_DIM,
                    control.kind == MEMORY_FIELD ? "Enter memory address..." : "Enter GDB command...");
        } else {
            wide_text(rect.y, rect.x + 1, rect.w - 2, value, start, false);
        }
        if (focused) {
            app->command_caret_x = rect.x + 1;
            app->command_caret_y = rect.y;
            for (size_t at = start; at < *cursor; ++at) {
                int width = wcwidth(value[at]);
                app->command_caret_x += width > 0 ? width : 1;
            }
        }
    }

    if (app->field_tracking && !underlay) {
        char message[256];
        if (app->page == WORKSPACE) {
            workspace_message(app, message);
        } else {
            (void)snprintf(message, sizeof(message), "%s", footer_message(app));
        }

        draw_footer_spaced(message,
                           app->field_insert
                               ? "VIM INSERT | Esc Normal | Enter submit | Tab next field"
                               : app->field_delete_pending
                                   ? "VIM NORMAL | d pending: d clears line | other key cancels"
                                   : "VIM NORMAL | i/a/I/A insert | h/l 0/$ w/b/e move | x/dd/D delete | Esc back",
                           app->page == WORKSPACE ? TB_HINT_TEXT : TB_STATUS_TEXT,
                           app->field_insert ? TB_INSERT_TEXT : TB_NORMAL_TEXT, app->page == WORKSPACE);
    }
}


static void draw(App_t *app)
{
    bool      viewport = app->page == SCRIPT_LIST || (app->page == KEYBINDS && !app->key_confirm);
    bool      retain   = app->count > 0 && !app->menu_focus && !app->resizing && !viewport &&
                         !app->popup.list && !app->popup.restore;
    Control_t previous = retain ? app->controls[app->focus] : (Control_t) {0};

    draw_page(app);

    int next = -1;
    for (int i = 0; i < app->count; ++i) {
        Control_t c = app->controls[i];
        if (app->content_pane >= 0) {
            if (c.kind == BODY && exposed_control(app, c) && c.pane == app->content_pane) {
                next = i;
                break;
            }
        } else if (retain && navigable(app, c) && same_control(c, previous)) {
            next = i;
            break;
        }
    }

    if (app->count && !app->resizing && !viewport) {
        if (next < 0) {
            app->content_pane = -1;
            next              = navigable(app, app->controls[app->focus]) ? app->focus : 0;
            if (!navigable(app, app->controls[next])) {
                for (int i = 0; i < app->count; ++i) {
                    if (navigable(app, app->controls[i])) {
                        next = i;
                        break;
                    }
                }
            }
        }

        if (next != app->focus) {
            app->focus = next;
            draw_page(app);
        }

        if (app->content_pane < 0 && navigable(app, app->controls[app->focus]))
            app->last_control = app->controls[app->focus];
    }

    if (!app->popup.active && !app->popup.list)
        frame_display_present(app);
    sync_field(app);
    draw_vim_fields(app, false);

    app->redraw_pending = true;
}


static void present(App_t *app)
{
    if (!app->redraw_pending)
        return;

    app->redraw_pending = false;
    if (app->synchronized_output) {
        (void)fputs("\033[?2026h", stdout);
        (void)fflush(stdout);
    }
    if (app->command_caret_y >= 0) {
        (void)curs_set(app->field_tracking && !app->field_insert ? 2 : 1);
        (void)leaveok(stdscr, FALSE);
        (void)move(app->command_caret_y, app->command_caret_x);
    } else {
        (void)curs_set(0);
    }

    (void)wnoutrefresh(stdscr);
    (void)doupdate();
    if (app->synchronized_output) {
        (void)fputs("\033[?2026l", stdout);
        (void)fflush(stdout);
    }
}


static TbRect_t navigation_rect(const App_t *app, int pane)
{
    return app->panes[pane];
}


/* At most MAX_CONTROLS candidates: use exposed geometry for controls and panes. */
static int spatial_target(const App_t *app, int key, bool content)
{
    TbRect_t from       = content ? navigation_rect(app, app->content_pane) : app->controls[app->focus].rect;
    bool     horizontal = key == KEY_LEFT || key == KEY_RIGHT;
    bool     forward    = key == KEY_RIGHT || key == KEY_DOWN;

    if (!content && app->page == CONFIGURE && !horizontal) {
        int best        = app->focus;
        int best_row    = INT_MAX;
        int best_offset = INT_MAX;

        for (int i = 0; i < app->count; ++i) {
            Control_t c   = app->controls[i];
            int       row = forward ? c.rect.y - from.y : from.y - c.rect.y;

            if (!navigable(app, c) || row <= 0)
                continue;

            int offset = abs(c.rect.x - from.x);
            if (row < best_row || (row == best_row && offset < best_offset)) {
                best        = i;
                best_row    = row;
                best_offset = offset;
            }
        }

        return best;
    }

    int best          = app->focus;
    int best_gap      = INT_MAX;
    int best_distance = INT_MAX;
    int best_offset   = INT_MAX;

    for (int i = 0; i < app->count; ++i) {
        Control_t c = app->controls[i];
        if (content ? c.kind != BODY || !exposed_control(app, c) || c.rect.w <= 0 || c.rect.h <= 0
            : !navigable(app, c)) {
            continue;
        }

        TbRect_t to = content ? navigation_rect(app, c.pane) : c.rect;
        int primary =
            horizontal ? to.x * 2 + to.w - (from.x * 2 + from.w) : to.y * 2 + to.h - (from.y * 2 + from.h);
        int distance = forward ? primary : -primary;

        if (distance <= 0)
            continue;

        /* Same-row controls are never above/below each other, even if widths differ. */
        if (horizontal ? to.x < from.x + from.w && from.x < to.x + to.w
            : to.y < from.y + from.h && from.y < to.y + to.h) {
            continue;
        }

        int start     = horizontal ? from.y : from.x;
        int end       = start + (horizontal ? from.h : from.w);
        int other     = horizontal ? to.y : to.x;
        int other_end = other + (horizontal ? to.h : to.w);
        int gap       = other >= end ? other - end + 1 : start >= other_end ? start - other_end + 1 : 0;

        if ((content || horizontal) && gap > 0)
            continue;

        int offset = abs((other + other_end) - (start + end));
        /* Prefer the same visual row/column, then the closest forward control. */
        if (gap < best_gap || (gap == best_gap && (distance < best_distance ||
                                                   (distance == best_distance && offset < best_offset)))) {
            best          = i;
            best_gap      = gap;
            best_distance = distance;
            best_offset   = offset;
        }
    }

    return best;
}


static void spatial_focus(App_t *app, int key)
{
    app->focus = spatial_target(app, key, false);
    if (app->page == WORKSPACE) {
        int pane = app->controls[app->focus].pane;
        int root = tb_layout_root(&app->layout, pane);

        if (root >= 3 && app->layout.lower_open[root - 3])
            select_pane(app, pane);
    }

    app->cursor = 0;
}


static void spatial_content(App_t *app, int key)
{
    int next = spatial_target(app, key, true);
    if (app->controls[next].kind != BODY)
        return;

    app->focus        = next;
    app->content_pane = app->demo.pane = app->controls[next].pane;

    code_focus(app, app->content_pane);
}


static int content_direction(const App_t *app, wint_t key, bool special)
{
    if (special) {
        switch (key) {
        case CONTENT_LEFT:
            return KEY_LEFT;
        case CONTENT_DOWN:
            return KEY_DOWN;
        case CONTENT_UP:
            return KEY_UP;
        case CONTENT_RIGHT:
            return KEY_RIGHT;
        default:
            break;
        }
    }

    const int arrows[] = {KEY_LEFT, KEY_DOWN, KEY_UP, KEY_RIGHT};
    for (int i = 0; i < 4; ++i) {
        if (tb_keybind_matches(app->preferences.keys[TB_BIND_CONTENT_LEFT + i], key, special))
            return arrows[i];
    }

    return 0;
}


static int interaction_pane(const App_t *app)
{
    if (app->content_pane >= 0)
        return app->content_pane;

    if (app->focus >= 0 && app->focus < app->count) {
        Control_t control = app->controls[app->focus];
        if (control.kind == TAB || control.kind == MENU || control.kind == BODY ||
            control.kind == MEMORY_FIELD || control.kind == COMMAND_FIELD)
            return control.pane;
        if (control.kind == FOCUS_PANE)
            return control.value;
    }

    return app->demo.pane;
}


static void enter_content(App_t *app, int pane)
{
    if (pane < 0 || pane >= TB_MAX_PANES || !tb_layout_has_pane(&app->layout, pane))
        return;

    select_pane(app, pane);
    app->content_pane = pane;
    for (int i = 0; i < app->count; ++i) {
        if (app->controls[i].kind == BODY && app->controls[i].pane == pane) {
            app->focus = i;
            break;
        }
    }
}


static void directional_pane(App_t *app, int direction)
{
    bool content = app->content_pane >= 0;
    int  origin  = interaction_pane(app);
    app->content_pane = origin;
    int next = spatial_target(app, direction, true);
    app->content_pane = content ? origin : -1;

    if (next < 0 || next >= app->count || app->controls[next].kind != BODY)
        return;

    int pane = app->controls[next].pane;
    if (pane < 0 || pane >= TB_MAX_PANES)
        return;

    if (content) {
        spatial_content(app, direction);
        return;
    }

    select_pane(app, pane);
    for (int i = 0; i < app->count; ++i) {
        Control_t control = app->controls[i];
        if (control.kind == TAB && control.pane == pane &&
            control.value == app->demo.panes[pane].active) {
            app->focus = i;
            break;
        }
    }
}


static bool restore_peek(App_t *app)
{
    if (!app->peek.active)
        return false;

    app->peek.active = false;
    if (app->layout.serial != app->peek.layout.serial ||
        !tb_layout_has_pane(&app->layout, app->peek.pane)) {
        status(app, "Pane structure changed; temporary view retained as an ordinary expansion.");
        return true;
    }

    app->layout            = app->peek.layout;
    app->demo.pane         = app->peek.pane;
    app->content_pane      = app->peek.content;
    app->fullscreen_source = app->peek.fullscreen;
    app->execution_pane    = app->peek.execution_pane;
    app->instruction_mode  = app->peek.instruction_mode;
    app->last_control      = app->peek.control;
    app->popup.base        = WORKSPACE;
    app->popup.trigger     = app->peek.control;
    app->popup.content     = app->peek.content;
    app->popup.restore     = true;
    status(app, "Peek dismissed; previous layout and focus restored.");

    return true;
}


static void interaction(App_t *app, Control_t control)
{
    int action = control.value;
    int pane   = control.pane;

    if (app->page == ROW_MENU && action == TB_BIND_COUNT) {
        int content = app->popup.content;
        page_result(app, WORKSPACE);
        app->popup.restore = false;
        app->content_pane = content;
    }
    if (app->page != WORKSPACE)
        return;

    if (pane < 0)
        pane = interaction_pane(app);
    if (pane < 0 || pane >= TB_MAX_PANES || !tb_layout_has_pane(&app->layout, pane))
        return;

    if (action == TB_BIND_CONTENT) {
        if (app->content_pane >= 0)
            leave_content(app);
        else
            enter_content(app, pane);
        return;
    }

    if (action == TB_BIND_PEEK) {
        int lower = tb_layout_root(&app->layout, pane) % 3;
        if (app->peek.active && lower == app->peek.lower) {
            (void)restore_peek(app);
            return;
        }
        if (app->peek.active)
            (void)restore_peek(app);
        if (app->layout.lower_open[lower]) {
            enter_content(app, app->layout.root_focus[lower + 3]);
            status(app, "Lower partner is already expanded; Escape returns to controls.");
            return;
        }

        app->peek.active           = true;
        app->peek.layout           = app->layout;
        app->peek.pane             = app->demo.pane;
        app->peek.content          = app->content_pane;
        app->peek.fullscreen       = app->fullscreen_source;
        app->peek.control          = app->content_pane >= 0 ? app->last_control : app->controls[app->focus];
        app->peek.lower            = lower;
        app->peek.execution_pane   = app->execution_pane;
        app->peek.instruction_mode = app->instruction_mode;
        app->fullscreen_source = -1;
        app->layout.lower_open[lower] = true;
        enter_content(app, app->layout.root_focus[lower + 3]);
        status(app, "PEEK | Escape or the same peek key restores the previous layout and focus.");
        return;
    }

    app->popup.trigger = (Control_t) {
        .kind = BODY,
        .pane = pane,
        .rect = app->panes[pane]
    };
    app->popup.content = app->content_pane;
    app->popup.trigger.rect.h = 1;
    if (action == TB_BIND_HELP) {
        page(app, HELP_MENU);
        return;
    }
    if (action == TB_BIND_COUNT) {
        select_pane(app, pane);
        app->popup.base   = WORKSPACE;
        app->menu         = pane;
        app->menu_focus   = true;
        app->menu_actions = true;
        return;
    }
    if (action == TB_BIND_COUNT + 1) {
        int root = tb_layout_root(&app->layout, pane);
        toggle_lower(app, root % 3);
        return;
    }

    TbView_e view = app->demo.panes[pane].tabs[app->demo.panes[pane].active];
    TbScroll_t scroll = workspace_scroll(app, &app->demo.panes[pane], app->panes[pane].h - 3);
    int row = app->demo.panes[pane].row[view] - scroll.offset;
    int top = body_top(app, pane);
    if (row < 0)
        row = 0;
    if (row >= scroll.visible)
        row = scroll.visible > 0 ? scroll.visible - 1 : 0;
    app->popup.trigger.rect.y += top + row;
    app->row_pane = pane;
    app->row_context.identity = app->layout.identities[pane];
    app->row_context.revision = row_revision(app, view);
    app->row_context.view = view;
    app->row_context.row = app->demo.panes[pane].row[view];
    app->row_context.state = app->live ? tb_session_state(app->debugger) : TB_SESSION_CLOSED;
    app->row_context.generation = app->live
        ? tb_context_snapshot(tb_session_context(app->debugger))->generation : (TbGdbGeneration_t) {0};
    page(app, ROW_MENU);
}


static void transfer_action(App_t *app, Control_t control)
{
    int action = control.value;
    int pane   = control.pane;

    if (action == 0 && pane >= 0 && pane < TB_MAX_PANES &&
        app->demo.panes[pane].tabs[app->demo.panes[pane].active] == TB_WATCHES) {
        int row = app->demo.panes[pane].row[TB_WATCHES];
        TbWatchDefinition_t definition;
        TbSymbolPreparedFact_t *fact = row < 0 ? NULL : tb_variables_native_fact(
            tb_session_variables(app->debugger), (size_t)row, &definition);
        if (fact) {
            app->transfer.native = fact;
            app->transfer.native_definition = definition.identity;
            app->transfer.source = pane;
            app->transfer.source_view = TB_WATCHES;
            app->transfer.row = row;
            app->transfer.identity = app->layout.identities[pane];
            app->transfer.view = TB_MEMORY;
            (void)snprintf(app->transfer.text, sizeof(app->transfer.text), "%s", definition.label);
            transfer_destinations(app);
            page(app, TRANSFER_REVIEW);
            return;
        }
    }
    if (action < 3) {
        char expression[FIELD_SIZE];
        if (!transfer_expression(app, pane, expression, sizeof(expression))) {
            status(app, "No transferable root expression or fresh numeric address. "
                   "Child display names are not paths.");
            return;
        }

        app->transfer.view = action == 0 ? TB_MEMORY : action == 1 ? TB_WATCHES : TB_DISASSEMBLY;
        app->transfer.source = pane;
        app->transfer.generation = tb_context_snapshot(tb_session_context(app->debugger))->generation;
        app->transfer.source_view = app->demo.panes[pane].tabs[app->demo.panes[pane].active];
        app->transfer.row = app->demo.panes[pane].row[app->transfer.source_view];
        app->transfer.identity = app->layout.identities[pane];
        memcpy(app->transfer.text, expression, strlen(expression) + 1);
        app->transfer.native_definition = 0;
        transfer_destinations(app);
        page(app, TRANSFER_REVIEW);
        return;
    }

    if (app->transfer.native) {
        int source = app->transfer.source;
        TbSymbolPreparedView_t selection;
        bool current = source >= 0 && source < TB_MAX_PANES && pane >= 0 && pane < TB_MAX_PANES &&
            tb_layout_has_pane(&app->layout, source) && tb_layout_has_pane(&app->layout, pane) &&
            app->layout.identities[source] == app->transfer.identity &&
            tb_symbol_prepared_view(app->transfer.native, &selection);
        if (current && app->transfer.source_view == TB_SYMBOLS) {
            TbSymbolWindowView_t scope;
            TbSymbolWindowRow_t selected;
            size_t member;
            current = tb_symbol_browser_row(app->symbols.browser, (TbSymbolBrowserPosition_t) {
                .pane = (size_t)source,
                .item = (size_t)app->transfer.row
            }, &member, &scope, &selected) &&
                tb_symbol_record_equal(&selection.location.record, &selected.identity) &&
                selection.capture.context == scope.cursor.capture.context;
        } else if (current) {
            TbWatchDefinition_t definition;
            TbSymbolPreparedFact_t *fact = tb_variables_native_fact(tb_session_variables(app->debugger),
                (size_t)app->transfer.row, &definition);
            current = fact && definition.identity == app->transfer.native_definition &&
                tb_symbol_record_equal(&definition.record, &selection.location.record);
            tb_symbol_prepared_release(fact);
        }
        TbMemoryDraft_t draft;
        if (current && app->transfer.view == TB_MEMORY)
            current = tb_memory_draft(tb_session_memory(app->debugger), pane, &draft) &&
                draft.revision == app->transfer.destinations[pane];
        if (!current) {
            status(app, "Exact source selection or destination draft changed; cancel and review again.");
            return;
        }
        if (app->transfer.view == TB_MEMORY) {
            if (!tb_memory_draft_native(tb_session_memory(app->debugger), pane, app->transfer.native,
                                        app->transfer.text)) {
                status(app, "Native Memory draft capacity/evidence unavailable; prior draft retained.");
                return;
            }
            app->peek.active = false;
            app->demo.pane = pane;
            tb_demo_view(&app->demo, TB_MEMORY);
            select_pane(app, pane);
            app->memory_input[pane][0] = 0;
            app->memory_cursor[pane] = 0;
            app->popup.content = pane;
            app->popup.trigger = (Control_t) {
                .kind = MEMORY_FIELD,
                .pane = pane
            };
            page_result(app, WORKSPACE);
            app->popup.restore = true;
            status(app, "Exact Memory draft retained; Go separately resolves and authorizes object storage.");
            return;
        }
        if (!tb_variables_native_watch(tb_session_variables(app->debugger), app->transfer.native,
                                        app->transfer.text)) {
            status(app, "Native Watch capacity or ownership unavailable; no intent replaced.");
            return;
        }
        app->peek.active = false;
        app->demo.pane = pane;
        tb_demo_view(&app->demo, TB_WATCHES);
        select_pane(app, pane);
        size_t count = tb_variables_count(tb_session_variables(app->debugger), TB_VARIABLE_WATCHES);
        app->demo.panes[pane].row[TB_WATCHES] = count ? (int)(count - 1) : 0;
        app->demo.panes[pane].scroll[TB_WATCHES] = app->demo.panes[pane].row[TB_WATCHES];
        app->popup.content = pane;
        app->popup.trigger = (Control_t) {
            .kind = BODY,
            .pane = pane
        };
        page_result(app, WORKSPACE);
        app->popup.restore = true;
        status(app, "Exact native Watch intent added unread. "
                    "Binding, authorization and Read remain separate.");
        return;
    }
    int source = app->transfer.source;
    TbGdbGeneration_t now = tb_context_snapshot(tb_session_context(app->debugger))->generation;
    TbGdbGeneration_t captured = app->transfer.generation;
    char expression[FIELD_SIZE];
    if (source < 0 || source >= TB_MAX_PANES || pane < 0 || pane >= TB_MAX_PANES ||
        !tb_layout_has_pane(&app->layout, source) || !tb_layout_has_pane(&app->layout, pane) ||
        app->layout.identities[source] != app->transfer.identity ||
        app->demo.panes[source].tabs[app->demo.panes[source].active] != app->transfer.source_view ||
        app->demo.panes[source].row[app->transfer.source_view] != app->transfer.row ||
        now.session != captured.session || now.stop != captured.stop || now.context != captured.context ||
        !transfer_expression(app, source, expression, sizeof(expression)) ||
        strcmp(expression, app->transfer.text) != 0) {
        status(app, "Transfer selection changed; cancel and prepare a fresh draft.");
        return;
    }

    app->peek.active = false;
    select_pane(app, pane);
    if (!tb_demo_has_view(&app->demo.panes[pane], app->transfer.view)) {
        if (!tb_demo_toggle_view(&app->demo, app->transfer.view)) {
            status(app, "Destination tab capacity exhausted; no draft changed.");
            return;
        }
    }
    tb_demo_view(&app->demo, app->transfer.view);
    app->popup.content = -1;
    app->popup.restore = false;
    if (app->transfer.view == TB_MEMORY) {
        TbMemoryDraft_t draft;
        if (!tb_memory_draft(tb_session_memory(app->debugger), pane, &draft) ||
            draft.revision != app->transfer.destinations[pane] ||
            !tb_memory_draft_expression(tb_session_memory(app->debugger), pane, expression)) {
            status(app, "Destination draft changed; cancel and review again.");
            return;
        }
        size_t length = strlen(expression);
        for (size_t i = 0; i <= length; ++i)
            app->memory_input[pane][i] = (unsigned char)expression[i];
        app->memory_cursor[pane] = length;
        app->popup.trigger = (Control_t) {
            .kind = MEMORY_FIELD,
            .pane = pane
        };
        page_result(app, WORKSPACE);
        app->popup.restore = true;
        status(app, "Memory draft prepared; Go is a separate explicit read. No value was evaluated or read.");
    } else {
        size_t length = strlen(expression);
        for (size_t i = 0; i <= length; ++i)
            app->input[i] = (unsigned char)expression[i];
        if (app->transfer.view == TB_WATCHES) {
            app->variable_pane = pane;
            page(app, WATCH_INPUT);
        } else {
            app->code_pane = pane;
            app->code_action = CODE_ADDRESS;
            page(app, CODE_INPUT);
        }
        app->cursor = length;
        status(app, "Draft prepared only; submit explicitly. "
               "No evaluation, target read or execution occurred.");
    }
}


static void cycle_pane(App_t *app, int direction)
{
    if (app->fullscreen_source >= 0)
        return;

    for (int i = 0; i < app->layout.count; ++i) {
        if (app->layout.order[i] == app->demo.pane) {
            int next = (i + direction + app->layout.count) % app->layout.count;
            select_pane(app, app->layout.order[next]);
            app->menu  = -1;
            app->focus = 0;
            return;
        }
    }
}


static void toggle_source_fullscreen(App_t *app, int pane)
{
    if (!tb_layout_has_pane(&app->layout, pane) ||
        app->demo.panes[pane].tabs[app->demo.panes[pane].active] != TB_SOURCE) {
        return;
    }

    app->fullscreen_source = app->fullscreen_source >= 0 ? -1 : pane;
    app->demo.pane         = pane;

    code_focus(app, pane);
    page(app, WORKSPACE);
    status(app, app->fullscreen_source >= 0
        ? "Source fullscreen; Escape or Restore returns to the tiled workspace."
        : "Tiled workspace restored.");
}


static void pane_action(App_t *app, int action, int pane)
{
    app->peek.active = false;
    if (action == 5) {
        toggle_source_fullscreen(app, pane);
        return;
    }

    app->menu  = -1;
    app->focus = 0;
    if (action < 2) {
        int added = tb_layout_split(&app->layout, pane, action == 0 ? TB_SPLIT_RIGHT : TB_SPLIT_BELOW);
        if (added < 0) {
            status(app, app->layout.count == TB_MAX_PANES
                ? "Pane limit reached (32). Close a split before adding another."
                : "Not enough space to split. Enlarge the terminal or resize dividers.");
            return;
        }

        memset(&app->demo.panes[added], 0, sizeof(app->demo.panes[added]));
        memset(app->horizontal[added], 0, sizeof(app->horizontal[added]));
        memset(&app->frame_details[added], 0, sizeof(app->frame_details[added]));
        memset(app->source_tabs[added], 0, sizeof(app->source_tabs[added]));
        if (app->live)
            tb_code_clear(tb_session_code(app->debugger), added);

        app->memory_input[added][0]  = 0;
        app->memory_cursor[added]    = 0;
        app->command_input[added][0] = 0;
        app->command_cursor[added]   = 0;
        if (app->live) {
            tb_memory_clear(tb_session_memory(app->debugger), added);
            tb_stack_clear(tb_session_stack(app->debugger), added);
        }

        app->demo.pane = added;
        tb_demo_view(&app->demo, TB_DISASSEMBLY);
        status(app, action == 0 ? "Pane split right." : "Pane split below.");
    } else if (action == 2) {
        status(app, tb_demo_close_tab(&app->demo)
            ? "Selected tab closed."
            : "Keep at least one tab per pane. Choose a different view in ...");
    } else if (action == 3) {
        int survivor = tb_layout_close(&app->layout, pane);
        if (survivor < 0) {
            status(app, "Only nested split panes can close. Keep the six workspace tiles.");
        } else {
            memset(&app->demo.panes[pane], 0, sizeof(app->demo.panes[pane]));
            memset(&app->frame_details[pane], 0, sizeof(app->frame_details[pane]));
            memset(app->source_tabs[pane], 0, sizeof(app->source_tabs[pane]));
            if (app->live)
                tb_code_clear(tb_session_code(app->debugger), pane);

            if (app->live) {
                tb_memory_clear(tb_session_memory(app->debugger), pane);
                tb_stack_clear(tb_session_stack(app->debugger), pane);
            }

            app->demo.pane = survivor;
            status(app, "Split pane closed; sibling expanded.");
        }
    } else if (app->layout.divider_count == 0) {
        status(app, "Enlarge the terminal to resize tiled dividers.");
    } else {
        app->resizing       = true;
        app->resize_divider = 0;
        for (int i = 0; i < app->count; ++i) {
            if (app->controls[i].kind == DIVIDER) {
                app->focus          = i;
                app->resize_divider = app->controls[i].value;
                app->resize_node    = app->layout.dividers[app->resize_divider].node;
                break;
            }
        }

        status(app, "Resize dividers with arrows; Tab selects another; Enter finishes.");
    }
}


static bool field_utf8(const wchar_t *value, char *target, size_t capacity)
{
    size_t length = wcstombs(target, value, capacity);
    if (length == (size_t)-1 || length >= capacity)
        return false;

    target[length] = '\0';

    return true;
}


static bool form_string(Form_t *form, int field, const char *text)
{
    size_t length = mbstowcs(form->values[field], text, FIELD_SIZE);
    if (length == (size_t)-1 || length >= FIELD_SIZE)
        return false;

    form->values[field][length] = 0;

    return true;
}


static bool profile_load(App_t *app, const TbProfile_t *p)
{
    if (!p) {
        status(app, "Profile no longer exists; Reload the list.");
        return false;
    }

    Form_t next = {0};
    next.alternate    = p->kind == 0 ? p->attach : p->adapter_target;
    next.start_server = p->start_server;

    bool ok;
    if (p->kind == 0) {
        char   arguments[FIELD_SIZE * 4];
        size_t at = 0;

        for (size_t i = 0; i < p->arguments.count; ++i) {
            if (at + 3 >= sizeof(arguments)) {
                status(app, "Profile arguments exceed the configuration field limit.");
                return false;
            }

            if (i)
                arguments[at++] = ' ';

            arguments[at++] = '"';
            for (const char *s = p->arguments.values[i]; *s; ++s) {
                if (at + 4 >= sizeof(arguments)) {
                    status(app, "Profile arguments exceed the configuration field limit.");
                    return false;
                }

                if (*s == '\\' || *s == '"')
                    arguments[at++] = '\\';

                arguments[at++] = *s;
            }

            arguments[at++] = '"';
        }

        arguments[at] = 0;
        ok = form_string(&next, p->attach ? 4 : 1, p->executable) && form_string(&next, 2, arguments) &&
             form_string(&next, 3, p->directory) && form_string(&next, 5, p->gdb);
    } else if (p->kind == 1) {
        ok = form_string(&next, 1, p->board) && form_string(&next, 2, p->adapter) &&
             form_string(&next, 3, p->target) && form_string(&next, 4, p->executable) &&
             form_string(&next, 5, p->gdb) && form_string(&next, 6, p->endpoint) &&
             form_string(&next, 7, p->openocd);
    } else {
        ok = form_string(&next, 0, p->endpoint) && form_string(&next, 1, p->executable) &&
             form_string(&next, 2, p->gdb);
    }

    if (!ok) {
        status(app, "Profile text exceeds the form's 255-character limit or has invalid encoding.");
        return false;
    }

    *app->profile       = *p;
    app->forms[p->kind] = next;
    app->session        = p->kind;

    page(app, CONFIGURE);
    status(app, p->kind == 1
        ? "OpenOCD profile loaded for review. Scripts are not executed until explicitly started."
        : p->kind == 2
        ? "Remote profile loaded for review. Connect explicitly; server stays externally owned."
        : "Profile loaded for review. PID/environment/runtime state are not restored.");

    return true;
}


static bool profile_sources(App_t *app, TbProfile_t *next, bool effective)
{
    TbCode_t *code = tb_session_code(app->debugger);
    next->directory_count = tb_code_directory_count(code);
    next->rule_count      = tb_code_rule_count(code);
    for (size_t i = 0; i < next->directory_count; ++i) {
        const char *path = effective ? tb_code_effective_directory(code, i) : tb_code_directory(code, i);
        if (strlen(path) >= TB_PROFILE_PATH) {
            status(app, "Applied source path exceeds profile field limit.");
            return false;
        }

        memcpy(next->directories[i], path, strlen(path) + 1);
    }

    for (size_t i = 0; i < next->rule_count; ++i) {
        const TbSourceRule_t *rule = effective ? tb_code_effective_rule(code, i) : tb_code_rule(code, i);
        if (strlen(rule->from) >= TB_PROFILE_PATH || strlen(rule->to) >= TB_PROFILE_PATH) {
            status(app, "Applied source mapping exceeds profile field limit.");
            return false;
        }

        memcpy(next->rules[i].from, rule->from, strlen(rule->from) + 1);
        memcpy(next->rules[i].to, rule->to, strlen(rule->to) + 1);
    }

    return true;
}


static bool profile_capture(App_t *app)
{
    TbProfile_t next = *app->profile;
    next.kind = app->session;

    char values[FORM_FIELDS][FIELD_SIZE * 4];
    for (int i = 0; i < FORM_FIELDS; ++i) {
        if (!field_utf8(app->forms[app->session].values[i], values[i], sizeof(values[i]))) {
            status(app, "Invalid configuration text.");
            return false;
        }
    }

    Form_t *form = &app->forms[app->session];
    if (!app->session) {
        next.attach = form->alternate;
        (void)snprintf(next.executable, sizeof(next.executable), "%s", values[form->alternate ? 4 : 1]);
        (void)snprintf(next.directory, sizeof(next.directory), "%s", values[3]);
        (void)snprintf(next.gdb, sizeof(next.gdb), "%s", values[5]);

        TbSessionWords_t words = {0};
        char             error[160];

        if (!form->alternate && !tb_session_words(values[2], &words, error, sizeof(error))) {
            status(app, error);
            return false;
        }

        if (form->alternate)
            next.directory[0] = 0;

        next.arguments.count = words.count;
        memcpy(next.arguments.values, words.values, sizeof(words.values));
    } else if (app->session == 1) {
        next.adapter_target = form->alternate;
        next.start_server   = form->start_server;

        (void)snprintf(next.board, sizeof(next.board), "%s", values[1]);
        (void)snprintf(next.adapter, sizeof(next.adapter), "%s", values[2]);
        (void)snprintf(next.target, sizeof(next.target), "%s", values[3]);
        (void)snprintf(next.executable, sizeof(next.executable), "%s", values[4]);
        (void)snprintf(next.gdb, sizeof(next.gdb), "%s", values[5]);
        if (strlen(values[6]) >= sizeof(next.endpoint)) {
            status(app, "Endpoint exceeds 255 bytes.");
            return false;
        }

        memcpy(next.endpoint, values[6], strlen(values[6]) + 1);
        (void)snprintf(next.openocd, sizeof(next.openocd), "%s", values[7]);
    } else {
        if (strlen(values[0]) >= sizeof(next.endpoint)) {
            status(app, "Endpoint exceeds 255 bytes.");
            return false;
        }

        memcpy(next.endpoint, values[0], strlen(values[0]) + 1);
        (void)snprintf(next.executable, sizeof(next.executable), "%s", values[1]);
        (void)snprintf(next.gdb, sizeof(next.gdb), "%s", values[2]);
    }

    if (app->live && !profile_sources(app, &next, false))
        return false;

    *app->profile = next;

    return true;
}


static void setup_native_cancel(App_t *app)
{
    if (app->setup_native_revision < UINT64_MAX)
        ++app->setup_native_revision;

    free(app->setup_native_review);
    app->setup_native_review = NULL;

    for (size_t i = 0; i < TB_MAX_PANES; ++i) {
        SymbolPane_t *state = app->symbols.panes[i];
        if (state && state->setup_identity) {
            if (state->setup_source_pending)
                tb_symbol_browser_compile_cancel(app->symbols.browser, i);
            state->watch_pending = false;
            state->setup_source_pending = false;
            state->setup_identity = 0;
        }
    }
}


static bool setup_source_capture(void *context, int pane, TbSymbolPreparedFact_t **fact,
                                  char local_path[TB_SETUP_PATH])
{
    App_t *app = context;
    *fact = NULL;
    if (!app->symbols.browser || !app->symbols.panes[pane] || !app->symbols.panes[pane]->preview)
        return false;

    TbSourcePreviewView_t view;
    if (tb_symbol_browser_source_view(app->symbols.browser, (size_t)pane, &view) && !view.historical &&
        view.local_path && strlen(view.local_path) < TB_SETUP_PATH) {
        memcpy(local_path, view.local_path, strlen(view.local_path) + 1);
        (void)tb_symbol_browser_prepare_preview(app->symbols.browser, (size_t)pane, view.raw.identity, fact);
    }
    return true;
}


static const TbSetupNative_t *setup_native_entry(App_t *app, uint64_t identity)
{
    for (size_t i = 0; i < tb_setup_capture_native_count(app->setup); ++i) {
        const TbSetupNative_t *entry = tb_setup_capture_native_entry(app->setup, i);
        if (entry && entry->id == identity)
            return entry;
    }
    return NULL;
}


static const char *setup_native_kind(TbSetupNativeKind_e kind)
{
    return kind == TB_SETUP_NATIVE_WATCH ? "Watch" : kind == TB_SETUP_NATIVE_MEMORY ? "Memory draft"
        : kind == TB_SETUP_NATIVE_SOURCE ? "Source" : "Breakpoint";
}


static int setup_native_pane(const App_t *app, uint64_t identity)
{
    const TbSetup_t *setup = tb_setup_capture_current(app->setup);
    if (!setup || !identity)
        return -1;
    for (int i = 0; i < TB_SETUP_PANES; ++i) {
        if (setup->panes[i].used && setup->panes[i].id == identity &&
            tb_layout_has_pane(&app->layout, i))
            return i;
    }
    return -1;
}


static bool setup_capture(App_t *app)
{
    char        memory[TB_MAX_PANES][256];
    const char *expressions[TB_MAX_PANES];

    for (int i = 0; i < TB_MAX_PANES; ++i) {
        expressions[i] = memory[i];
        memory[i][0]   = 0;
        if (tb_layout_has_pane(&app->layout, i) &&
            !field_utf8(app->memory_input[i], memory[i], sizeof(memory[i]))) {
            status(app, "Memory expression exceeds the 255-byte saved-definition limit.");
            return false;
        }
    }

    bool ok = tb_setup_capture_update(app->setup, &app->layout, &app->demo, tb_session_code(app->debugger),
                                      tb_session_memory(app->debugger), tb_session_variables(app->debugger),
                                      tb_session_breakpoints(app->debugger), expressions);

    if (!ok) {
        status(app, "Cannot capture bounded setup definitions. Existing saved data is unchanged.");
        return false;
    }
    ok = tb_setup_capture_symbols(app->setup, (TbSetupNativeCapture_t) {
            .artifacts   = app->symbols.artifacts,
            .memory      = tb_session_memory(app->debugger),
            .variables   = tb_session_variables(app->debugger),
            .breakpoints = tb_session_breakpoints(app->debugger),
            .source      = setup_source_capture,
            .context     = app
        });
    if (!ok)
        status(app, tb_setup_capture_native_error(app->setup));

    return ok;
}


static bool setup_available(App_t *app)
{
    TbSessionState_e state = tb_session_state(app->debugger);
    if (tb_setup_restore_active(app->restoration) || !app->setup || state == TB_SESSION_STARTING ||
        state == TB_SESSION_CLOSING || state == TB_SESSION_FAILED ||
        tb_code_settings_busy(tb_session_code(app->debugger))) {
        status(app, "Wait for session/source configuration to settle before saving setup.");
        return false;
    }

    if (!tb_break_definitions_ready(tb_session_breakpoints(app->debugger))) {
        status(app, "Breakpoint work or changed/uncertain managed definitions prevent saving setup.");
        return false;
    }

    return true;
}


typedef struct {
    App_t    *app;
    TbRect_t  card;
    int       logical;
    int       visible;
} SetupText_t;

static int setup_chunk(const char *text, int width)
{
    size_t    at     = 0;
    size_t    space  = 0;
    size_t    length = strlen(text);
    int       cells  = 0;
    mbstate_t state  = {0};

    while (at < length) {
        wchar_t character;
        size_t  bytes = mbrtowc(&character, text + at, length - at, &state);
        int     columns;

        if (bytes == (size_t)-1 || bytes == (size_t)-2) {
            state   = (mbstate_t){0};
            bytes   = 1;
            columns = 4;
        } else {
            columns = wcwidth(character);
            if (columns < 0)
                columns = 4;
        }

        if (cells + columns > width || at + bytes >= 512)
            break;

        if (text[at] == ' ')
            space = at;

        at    += bytes;
        cells += columns;
    }

    return (int)(at < length && space ? space : at);
}


static void setup_text(SetupText_t *r, const char *text)
{
    int width = r->card.w - 4;
    do {
        size_t remaining = strlen(text);
        int    count     = setup_chunk(text, width);
        char   part[512];

        if (count <= 0 && remaining)
            count = 1;

        if ((size_t)count > remaining)
            count = (int)remaining;

        (void)snprintf(part, sizeof(part), "%.*s", count, text);

        int row = r->logical++ - r->app->setup_offset;
        if (row >= 0 && row < r->visible)
            tb_text(r->card.y + 3 + row, r->card.x + 2, width, TB_PANEL, 0, part);

        text      += count;
        remaining -= (size_t)count;
        while (remaining && *text == ' ') {
            ++text;
            --remaining;
        }
    } while (*text);
}


// display label, session value and saved value have named presentation roles.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static void setup_pair(SetupText_t *r, const char *label, const char *session, const char *saved)
{
    if (strcmp(session, saved) == 0)
        return;

    char line[1200];
    setup_text(r, label);
    (void)snprintf(line, sizeof(line), "  Saved: %s", *saved ? saved : "(empty)");
    setup_text(r, line);
    (void)snprintf(line, sizeof(line), "  Session: %s", *session ? session : "(empty)");
    setup_text(r, line);
}


static void setup_words(SetupText_t *r, const char *label, const TbProfileWords_t *a,
                        const TbProfileWords_t *b)
{
    size_t count = a->count > b->count ? a->count : b->count;
    for (size_t i = 0; i < count; ++i) {
        char name[96];
        (void)snprintf(name, sizeof(name), "%s[%zu]", label, i);
        setup_pair(r, name, i < a->count ? a->values[i] : "(absent)",
                   i < b->count ? b->values[i] : "(absent)");
    }
}


static void setup_differences(SetupText_t *r, const TbProfile_t *a, const TbProfile_t *b)
{
    uint32_t changes = tb_profile_differences(a, b);
    if (!changes) {
        setup_text(r, "Connection snapshot matches the saved profile.");
        return;
    }

    setup_text(r, "Connection differences (saved profile is not changed):");
    if (changes & TB_PROFILE_MODE) {
        char left[80];
        char right[80];

        (void)snprintf(left, sizeof(left), "kind %d, attach %d, owned server %d", a->kind, a->attach,
                       a->start_server);
        (void)snprintf(right, sizeof(right), "kind %d, attach %d, owned server %d", b->kind, b->attach,
                       b->start_server);
        setup_pair(r, "Mode", left, right);
    }

    if (changes & TB_PROFILE_TOOLS) {
        setup_pair(r, "GDB", a->gdb, b->gdb);
        if (a->kind == 1 && b->kind == 1)
            setup_pair(r, "OpenOCD", a->openocd, b->openocd);
    }

    if (changes & TB_PROFILE_ELF)
        setup_pair(r, "ELF", a->executable, b->executable);

    if (changes & TB_PROFILE_DIRECTORY)
        setup_pair(r, "Working directory", a->directory, b->directory);

    if (changes & TB_PROFILE_ENDPOINT) {
        setup_pair(r, "Endpoint", a->endpoint, b->endpoint);
        setup_pair(r, "Protocol", a->protocol, b->protocol);
    }

    if (changes & TB_PROFILE_ARGUMENTS)
        setup_words(r, "Argument", &a->arguments, &b->arguments);

    if (changes & TB_PROFILE_SEARCH)
        setup_words(r, "Search path", &a->search, &b->search);

    if (changes & TB_PROFILE_SCRIPTS) {
        setup_words(r, "Script", &a->scripts, &b->scripts);
        if (!a->scripts.count && !b->scripts.count) {
            setup_pair(r, "Script mode", a->adapter_target ? "adapter + target" : "board",
                       b->adapter_target ? "adapter + target" : "board");
            if (a->adapter_target && b->adapter_target) {
                setup_pair(r, "Adapter", a->adapter, b->adapter);
                setup_pair(r, "Target", a->target, b->target);
            } else if (!a->adapter_target && !b->adapter_target) {
                setup_pair(r, "Board", a->board, b->board);
            }
        }
    }

    if (changes & TB_PROFILE_SOURCE) {
        size_t count = a->directory_count > b->directory_count ? a->directory_count : b->directory_count;
        for (size_t i = 0; i < count; ++i) {
            setup_pair(r, "Source directory", i < a->directory_count ? a->directories[i] : "(absent)",
                       i < b->directory_count ? b->directories[i] : "(absent)");
        }

        count = a->rule_count > b->rule_count ? a->rule_count : b->rule_count;
        for (size_t i = 0; i < count; ++i) {
            setup_pair(r, "Source mapping from", i < a->rule_count ? a->rules[i].from : "(absent)",
                       i < b->rule_count ? b->rules[i].from : "(absent)");
            setup_pair(r, "Source mapping to", i < a->rule_count ? a->rules[i].to : "(absent)",
                       i < b->rule_count ? b->rules[i].to : "(absent)");
        }
    }
}


static bool setup_prepare_restore(App_t *app)
{
    if (!profile_capture(app))
        return false;

    if (!app->restore_connection)
        app->restore_connection = malloc(sizeof(*app->restore_connection));

    if (!app->setup_review_connection)
        app->setup_review_connection = malloc(sizeof(*app->setup_review_connection));

    free(app->restore_definition);
    app->restore_definition = tb_profiles_setup(app->profiles, app->profile->name);
    if (!app->restore_connection || !app->setup_review_connection || !app->restore_definition ||
        !getcwd(app->restore_directory, sizeof(app->restore_directory)) ||
        !tb_profiles_setup_connection(app->profiles, app->profile->name, app->restore_connection,
                                      app->restore_saved_directory)) {
        status(app, "Cannot prepare saved setup review. Saved data is unchanged.");
        return false;
    }

    if (!prepare_paths(app))
        return false;

    *app->setup_review_connection = *app->review_paths;
    tb_profile_image_stamp(app->review_paths, app->restore_directory, app->restore_stamp);
    (void)tb_profiles_setup_stamp(app->profiles, app->profile->name, app->restore_saved_stamp);
    app->restore_selected = true;
    app->setup_offset     = 0;

    return true;
}


static void setup_entry_actions(SetupText_t *text, int retry, int remove, int entry)
{
    int row = text->logical++ - text->app->setup_offset;
    if (row < 0 || row >= text->visible)
        return;

    int y = text->card.y + 3 + row;
    int x = text->card.x + 2;

    if (retry) {
        button(text->app, y, x, 12, "[ Retry ]", SETUP_ACTION, retry, entry);
        x += 14;
    }

    button(text->app, y, x, 12, "[ Remove ]", SETUP_ACTION, remove, entry);
}


static void draw_setup(App_t *app)
{
    draw_header(app, app->page == SETUP_RESTORE_REVIEW ? "Session setup restoration review"
        : app->page == SETUP_MENU ? "Setup"
        : app->page == SETUP_SAVE ? "Save setup review"
        : "Setup information");

    TbRect_t card  = menu_card(app, 100, app->page == SETUP_MENU ? 12 : 25);
    int      left  = card.x + 2;
    int      width = card.w - 4;
    const TbSetup_t *s =
        app->page == SETUP_RESTORE_REVIEW ? app->restore_definition : tb_setup_capture_current(app->setup);
    const TbProfile_t *associated = tb_profiles_find(
        app->profiles, app->page == SETUP_RESTORE_REVIEW ? app->profile->name : app->setup_profile);
    char line[256];

    (void)snprintf(line, sizeof(line), "Profile: %s",
                   associated ? associated->name : "none - save a connection profile first");
    tb_text(card.y, left, width, TB_CYAN, A_BOLD, line);
    if (app->page == SETUP_MENU) {
        button(app, card.y + 2, left, width,
               tb_setup_capture_dirty(app->setup) ? "Save setup*" : "Save setup", SETUP_ACTION, 1, 0);
        button(app, card.y + 3, left, width, "Unresolved setup entries", SETUP_ACTION, 2, 0);
        button(app, card.y + 4, left, width, "Restoration information", SETUP_ACTION, 3, 0);
        button(app, card.y + 5, left, width, "Review GDB breakpoints", SETUP_ACTION, 4, 0);
        if (tb_session_kind(app->debugger) != TB_SESSION_LOCAL) {
            button(app, card.y + 6, left, width,
                   tb_session_ram_confirmed(app->debugger) ? "RAM evidence: USER-CONFIRMED (review)"
                       : "Review STM32F446RE RAM evidence",
                   RAM_ACTION, 0, 0);
            if (tb_session_ram_confirmed(app->debugger))
                button(app, card.y + 8, left, width, "Revoke RAM evidence", RAM_ACTION, 3, 0);
        }

        if (!associated)
            button(app, card.y + 7, left, width, "[ Save profile ]", PROFILE_OPEN, 2, 0);

        button(app, card.y + card.h - 2, left, 12, "[ Back ]", BACK, 0, 0);
        return;
    }

    if (s) {
        unsigned panes = 0;
        unsigned files = 0;

        for (size_t i = 0; i < TB_SETUP_PANES; ++i) {
            panes += s->panes[i].used;
            files += (unsigned)s->panes[i].source_count;
        }

        (void)snprintf(line, sizeof(line),
                       "%u panes | %u pinned sources | %zu Watches | %zu code breakpoints", panes, files,
                       s->watch_count, s->break_count);
        tb_text(card.y + 1, left, width, TB_MUTED, 0, line);
    }

    SetupText_t text = {
        app,
        card,
        0,
        card.h - 7
    };

    if (app->page == SETUP_RESTORE_REVIEW) {
        setup_text(
            &text,
            "Scope: pane splits/proportions, tabs, Source pins, Memory settings, Watch roots and saved "
            "code-breakpoint intent.");
        setup_text(
            &text,
            "No samples, stopped context, permissions or lower overlays are restored. Memory remains unread; "
            "Watches require Read.");
        setup_text(
            &text,
            "Code breakpoints are created disabled and verified before enabling. Literal addresses require "
            "matching native mapping metadata or explicit current-session approval.");
        if (app->restore_connection && app->setup_review_connection)
            setup_differences(&text, app->setup_review_connection, app->restore_connection);

        if (strcmp(app->restore_directory, app->restore_saved_directory) != 0 &&
            (tb_profile_relative_paths(app->setup_review_connection) ||
             tb_profile_relative_paths(app->restore_connection))) {
            setup_text(&text, "Relative-path launch context changed. Renew consent before restoring.");
            setup_pair(&text, "Launch context", app->restore_directory, app->restore_saved_directory);
        }

        if (strcmp(app->restore_stamp, app->restore_saved_stamp) != 0 || !*app->restore_saved_stamp ||
            strcmp(app->restore_stamp, "unavailable") == 0) {
            setup_text(&text, "ELF metadata changed or is unavailable. Renew consent before restoring.");
        }

        setup_text(
            &text,
            "Matching settings/local ELF metadata do not establish firmware identity. Starting below "
            "confirms this review.");
        button(app, card.y + card.h - 4, left, width,
               app->restore_selected ? "[x] Restore saved setup" : "[ ] Restore saved setup", SETUP_ACTION, 6,
               0);
        button(app, card.y + card.h - 2, left, 19, "[ Start session ]", SETUP_ACTION, 7, 0);
    } else if (app->page == SETUP_SAVE) {
        size_t watch_omissions = tb_setup_capture_native_omissions(app->setup);
        size_t memory_omissions = tb_setup_capture_memory_omissions(app->setup);
        size_t breakpoint_omissions = tb_setup_capture_breakpoint_omissions(app->setup);
        size_t source_omissions = 0;
        size_t native_omissions = watch_omissions + memory_omissions + breakpoint_omissions + source_omissions;
        if (native_omissions) {
            (void)snprintf(line, sizeof(line),
                           "%zu native Watches, %zu native Memory drafts, %zu native breakpoint locations "
                           "and %zu native Source previews will be omitted. "
                           "Ordinary expressions and other supported setup fields are retained.",
                           watch_omissions, memory_omissions, breakpoint_omissions, source_omissions);
            setup_text(&text, line);
        }
        if (s && s->native_count) {
            (void)snprintf(line, sizeof(line), "%zu native definitions will reload as UNREASSOCIATED intent.",
                           s->native_count);
            setup_text(&text, line);
            setup_text(&text, "Reload never discovers artifacts, binds runtime images, reads values or "
                             "restores permissions. Reassociate each exact selection explicitly.");
        }
        if (app->setup_skipped) {
            setup_text(
                &text,
                "Saved setup was not restored. Replace discards its hidden definitions; nothing is merged.");
        }

        if (!associated) {
            setup_text(&text, "Save setup requires an associated saved connection profile.");
        } else {
            if (app->setup_review_connection)
                setup_differences(&text, app->setup_review_connection, associated);

            setup_text(&text, "Launch context:");
            setup_text(&text, app->launch_directory);
            setup_text(
                &text,
                "Only definitions are saved. Backend-only breakpoints are excluded; values, permissions and "
                "lower overlays are not saved.");
        }

        if (associated && s) {
            button(app, card.y + card.h - 2, left, native_omissions ? 34 : 18,
                   native_omissions ? "[ Save without native intent ]"
                       : app->setup_skipped ? "[ Replace setup ]" : "[ Save setup ]", SETUP_ACTION, 5, 0);
        } else {
            button(app, card.y + card.h - 2, left, 18, "[ Save profile ]", PROFILE_OPEN, 2, 0);
        }
    } else if (app->setup_information == 6 && app->setup_native_review) {
        const TbSetupNative_t *entry = setup_native_entry(app, app->setup_native_review->id);
        if (!entry) {
            setup_text(&text, "Native intent no longer exists; return to unresolved entries.");
        } else {
            (void)snprintf(line, sizeof(line), "Native %s %llu | %.180s", setup_native_kind(entry->kind),
                           (unsigned long long)entry->id, entry->label);
            setup_text(&text, line);
            setup_text(&text, "Artifact origin:");
            setup_text(&text, entry->origin);
            setup_text(&text, "Complete retained SHA-256 fingerprint (provenance, not current authority):");
            setup_text(&text, entry->digest);
            (void)snprintf(line, sizeof(line), "Record kind %llu, section %llu, unit 0x%llx, offset 0x%llx",
                           (unsigned long long)entry->record.kind, (unsigned long long)entry->record.section,
                           (unsigned long long)entry->record.unit, (unsigned long long)entry->record.offset);
            setup_text(&text, line);
            if (*entry->location.path)
                setup_text(&text, entry->location.path);
            if (*entry->local_path) {
                setup_text(&text, "Reviewed local Source mapping (read only after explicit Open):");
                setup_text(&text, entry->local_path);
            }
            if (entry->group) {
                setup_text(&text, "Complete saved set; every member and Source support requires "
                                 "a current match:");
                for (size_t i = 0; i < tb_setup_capture_native_count(app->setup); ++i) {
                    const TbSetupNative_t *member = tb_setup_capture_native_entry(app->setup, i);
                    if (member->group != entry->group)
                        continue;
                    (void)snprintf(line, sizeof(line), "%s %llu: record section %llu / 0x%llx; ignore %u; %s",
                        setup_native_kind(member->kind), (unsigned long long)member->id,
                        (unsigned long long)member->record.section, (unsigned long long)member->record.offset,
                        member->ignore, member->hardware ? "hardware" : "software");
                    setup_text(&text, line);
                }
            }
            if (entry->kind == TB_SETUP_NATIVE_MEMORY) {
                int destination = setup_native_pane(app, entry->pane);
                TbMemoryDraft_t draft;
                setup_text(&text, "Current destination draft (replaced only by explicit Apply):");
                setup_text(&text, destination >= 0 &&
                    tb_memory_draft(tb_session_memory(app->debugger), destination, &draft)
                        ? (*draft.text ? draft.text : "<empty>") : "Saved destination pane is unavailable.");
            }
            setup_text(&text, "Select the exact current Symbols row or native Source preview, then match. "
                             "Nothing is discovered, evaluated, installed or read by matching.");
            TbSymbolPreparedFact_t *fact = tb_setup_capture_native_fact(app->setup, entry->id);
            bool matched = fact && tb_setup_native_matches(entry, app->symbols.artifacts, fact);
            tb_symbol_prepared_release(fact);
            bool applied = tb_setup_capture_native_applied(app->setup, entry->id);
            setup_text(&text, applied ? "ACTIVE definition; its saved copy reloads as unreassociated intent."
                : matched ? "MATCHED to a current explicit selection; no runtime authority."
                : "UNREASSOCIATED: missing, changed or unselected artifact/metadata.");
            int row = text.logical++ - app->setup_offset;
            if (row >= 0 && row < text.visible)
                button(app, card.y + 3 + row, left, width,
                       entry->kind == TB_SETUP_NATIVE_BREAKPOINT
                           ? "[ Match current selection / compiled set ]" : "[ Match current selection ]",
                       SETUP_ACTION, 22, 0);
            setup_text(&text, entry->kind == TB_SETUP_NATIVE_MEMORY
                ? "Apply replaces this saved pane's Memory draft only; Go and authorization remain separate."
                : entry->kind == TB_SETUP_NATIVE_WATCH
                    ? "Apply adds an inert Watch definition; Read and edit authorization remain separate."
                : entry->kind == TB_SETUP_NATIVE_SOURCE && !entry->group
                    ? "Open explicitly browses the selected recorded Source; no debugger action."
                    : "Install rechecks every member and the current live profile.");
            bool ready = tb_setup_capture_native_ready(app->setup, entry->id, app->symbols.artifacts) &&
                (!entry->group || tb_break_native_supported(tb_session_breakpoints(app->debugger))) &&
                (!entry->pane || setup_native_pane(app, entry->pane) >= 0);
            row = text.logical++ - app->setup_offset;
            if (row >= 0 && row < text.visible && ready)
                button(app, card.y + 3 + row, left, width,
                    entry->group ? "[ Install reviewed native set ]"
                    : entry->kind == TB_SETUP_NATIVE_WATCH ? "[ Apply inert Watch ]"
                    : entry->kind == TB_SETUP_NATIVE_MEMORY ? "[ Replace Memory draft ]"
                    : "[ Open recorded Source ]", SETUP_ACTION, 23, 0);
            else if (row >= 0 && row < text.visible)
                tb_text(card.y + 3 + row, left, width, TB_MUTED, A_DIM,
                    applied ? "[unavailable] Already applied; inspect status in its owning pane."
                    : entry->group ? "[unavailable] Match every member; "
                                     "a qualified stopped profile is required."
                    : "[unavailable] Match this intent and review its destination first.");
            if (tb_setup_capture_native_applied(app->setup, entry->id))
                setup_text(&text, "Active definitions are captured automatically. Remove this definition "
                                 "in its owning pane to stop saving it.");
            else
                setup_entry_actions(&text, 0, 25, 0);
        }
    } else if (app->setup_information == 5) {
        setup_text(
            &text,
            "Review the complete supported definition. Import changes only the unsaved setup draft; no GDB "
            "breakpoint is created or changed.");

        TbBreakpoints_t *b = tb_session_breakpoints(app->debugger);
        setup_text(&text, *app->import_definition.source ? app->import_definition.source
            : app->import_definition.location);
        if (*app->import_definition.source) {
            (void)snprintf(line, sizeof(line), "Original source line: %u", app->import_definition.line);
            setup_text(&text, line);
        }

        setup_text(&text, app->import_definition.enabled ? "Enabled intent: yes" : "Enabled intent: no");
        setup_text(&text, "Condition:");
        setup_text(&text, *app->import_definition.condition ? app->import_definition.condition : "none");

        const TbBreakpoint_t *observed = NULL;
        for (size_t i = 0; i < tb_break_count(b); ++i) {
            if (!strcmp(tb_break_row(b, i)->id, app->import_backend)) {
                observed = tb_break_row(b, i);
                break;
            }
        }

        if (observed) {
            (void)snprintf(line, sizeof(line),
                           "Observed implementation: %s; remaining ignore count: %u; hits: %llu",
                           observed->hardware ? "hardware" : "software", observed->ignore,
                           (unsigned long long)observed->hits);
            setup_text(&text, line);
        }

        setup_text(
            &text,
            "Choose new hardware policy and ignore-count intent explicitly. Observations do not establish "
            "historical configuration intent.");

        int row = text.logical++ - app->setup_offset;
        if (row >= 0 && row < text.visible) {
            button(app, card.y + 3 + row, left, width,
                   app->import_hardware < 0 ? "Hardware policy: choose Default / Require hardware"
                       : app->import_hardware ? "Hardware policy: Require hardware"
                       : "Hardware policy: Default",
                   SETUP_ACTION, 17, 0);
        }

        row = text.logical++ - app->setup_offset;
        if (row >= 0 && row < text.visible) {
            button(app, card.y + 3 + row, left, width,
                   app->import_ignore < 0 ? "Ignore count: choose none / new configured count"
                       : app->import_ignore ? "Ignore count: configure the reviewed remaining count"
                       : "Ignore count: none",
                   SETUP_ACTION, 18, 0);
        }

        row = text.logical++ - app->setup_offset;
        if (row >= 0 && row < text.visible) {
            button(app, card.y + 3 + row, left, width, "[ Include reviewed definition ]", SETUP_ACTION, 19,
                   0);
        }
    } else if (app->setup_information == 4) {
        setup_text(
            &text,
            "Import requires a complete current listing and explicit decisions. Unsupported entries are "
            "excluded whole. Managed external changes require review.");

        TbBreakpoints_t *b = tb_session_breakpoints(app->debugger);
        for (size_t i = 0; i < tb_break_count(b); ++i) {
            const TbBreakpoint_t *row = tb_break_row(b, i);
            if (row->child)
                continue;

            (void)snprintf(line, sizeof(line), "#%s | %s | observed %s | %.120s", row->id,
                           row->enabled ? "enabled" : "disabled", row->hardware ? "hardware" : "software",
                           row->location);
            setup_text(&text, line);

            TbBreakDefinition_t definition;
            if (tb_break_importable(b, row->id, &definition) &&
                (!tb_break_owned(b, row->id) || tb_break_managed(b, row->id))) {
                int logical = text.logical++ - app->setup_offset;
                if (logical >= 0 && logical < text.visible) {
                    button(app, card.y + 3 + logical, left, width,
                           tb_break_managed(b, row->id) ? "[ Review managed definition ]"
                               : "[ Review for import ]",
                           SETUP_ACTION, 16, (int)i);
                }
            } else {
                setup_text(&text,
                           *row->unsupported
                               ? row->unsupported
                               : "Already retained/imported, temporary, or listing is not complete/current.");
            }
        }

        for (size_t i = 0; i < tb_break_definition_count(b); ++i) {
            const char *conflict = tb_break_conflict(b, i);
            if (!conflict)
                continue;

            (void)snprintf(
                line, sizeof(line),
                "Managed #%s changed externally or is absent. Review it above, or exclude its entire saved "
                "definition. GDB is unchanged.",
                conflict);
            setup_text(&text, line);

            int logical = text.logical++ - app->setup_offset;
            if (logical >= 0 && logical < text.visible) {
                button(app, card.y + 3 + logical, left, width, "[ Exclude managed definition ]", SETUP_ACTION,
                       21, (int)i);
            }
        }

        int row = text.logical++ - app->setup_offset;
        if (row >= 0 && row < text.visible)
            button(app, card.y + 3 + row, left, width, "[ Refresh metadata ]", SETUP_ACTION, 20, 0);
    } else {
        setup_text(
            &text,
            app->setup_skipped
                ? "Saved setup was deliberately skipped. Save requires explicit replacement; hidden "
                "definitions are not merged."
                : tb_setup_restore_status(app->restoration));
        if (app->setup_information == 2) {
            TbCode_t *code    = tb_session_code(app->debugger);
            unsigned  entries = 0;

            for (int pane = 0; pane < TB_MAX_PANES; ++pane) {
                for (size_t tab = 1; tab < tb_code_tab_count(code, pane); ++tab) {
                    if (!tb_code_tab_unavailable(code, pane, tab))
                        continue;

                    const TbCodeFile_t *file = tb_code_tab_file(code, pane, tab);
                    (void)snprintf(line, sizeof(line), "Source pane %d: %.200s | unavailable", pane + 1,
                                   file->file);
                    setup_text(&text, line);
                    setup_entry_actions(&text, 9, 10, pane * TB_CODE_TABS + (int)tab);
                    ++entries;
                }
            }

            TbVariables_t *variables = tb_session_variables(app->debugger);
            for (size_t i = 0; i < tb_variables_definitions(variables); ++i) {
                TbWatchDefinition_t w;
                if (!tb_variables_definition(variables, i, &w) || w.kind == TB_WATCH_NATIVE ||
                    tb_memory_expression(w.expression))
                    continue;

                (void)snprintf(line, sizeof(line), "Watch: %.200s | unsupported saved expression",
                               w.expression);
                setup_text(&text, line);
                setup_entry_actions(&text, 0, 13, (int)i);
                ++entries;
            }

            for (size_t i = 0; i < tb_setup_capture_retained(app->setup); ++i) {
                const TbSetupBreak_t *b = tb_setup_capture_retained_break(app->setup, i);
                (void)snprintf(
                    line, sizeof(line), "Breakpoint %llu | %s | %s | %.140s", (unsigned long long)b->id,
                    b->enabled ? "enabled intent" : "disabled intent",
                    tb_break_restoration(tb_session_breakpoints(app->debugger), b->id)
                        ? tb_break_restore_state(
                              tb_break_restoration(tb_session_breakpoints(app->debugger), b->id)->state)
                        : tb_session_state(app->debugger) == TB_SESSION_RUNNING ? "awaiting stop"
                        : "pending",
                    *b->source ? b->source : b->location);
                setup_text(&text, line);

                const TbBreakRestoration_t *progress =
                    tb_break_restoration(tb_session_breakpoints(app->debugger), b->id);

                if (progress && *progress->reason)
                    setup_text(&text, progress->reason);

                if (progress && progress->state == TB_RESTORE_ADDRESS)
                    setup_text(&text, "Retry explicitly approves this address in the current session only.");

                setup_entry_actions(&text,
                                    progress && progress->state != TB_RESTORE_DRAFT &&
                                            progress->state != TB_RESTORE_UNCERTAIN
                                        ? 14
                                        : 0,
                                    11, (int)i);
                ++entries;
            }

            for (size_t i = 0; i < tb_setup_capture_native_count(app->setup); ++i) {
                const TbSetupNative_t *entry = tb_setup_capture_native_entry(app->setup, i);
                if (tb_setup_capture_native_applied(app->setup, entry->id))
                    continue;
                (void)snprintf(line, sizeof(line), "Native %s %llu | reassociation required | %.120s",
                               setup_native_kind(entry->kind), (unsigned long long)entry->id, entry->label);
                setup_text(&text, line);
                int row = text.logical++ - app->setup_offset;
                if (row >= 0 && row < text.visible) {
                    button(app, card.y + 3 + row, left, width, "[ Review native intent ]", SETUP_ACTION, 21,
                           (int)i);
                }
                ++entries;
            }
            if (!entries)
                setup_text(&text, "No retained unresolved Source, Watch or breakpoint entries.");
        } else {
            setup_text(
                &text,
                "Local definitions are restored before connection/symbols, source settings, then bounded "
                "Source reopening. Missing files retain identity/order/selection and no prior contents.");
            setup_text(
                &text,
                "Breakpoints restore disabled, then condition/ignore count/hardware policy are verified "
                "before enable. Saved enabled intent never means successful installation. Matching native "
                "mapping metadata is provenance, not live-byte or firmware verification.");
        }

        if (tb_setup_restore_active(app->restoration) ||
            strstr(tb_setup_restore_status(app->restoration), "Awaiting stop")) {
            int row = text.logical++ - app->setup_offset;
            if (row >= 0 && row < text.visible)
                button(app, card.y + 3 + row, left, width, "[ Cancel restoration ]", SETUP_ACTION, 8, 0);
        }

        if (tb_setup_restore_acknowledgment(app->restoration)) {
            setup_text(
                &text,
                "Enabled saved breakpoints are unresolved. Acknowledgment permits execution without claiming "
                "they are installed.");

            int row = text.logical++ - app->setup_offset;
            if (row >= 0 && row < text.visible)
                button(app, card.y + 3 + row, left, width, "[ Acknowledge failures ]", SETUP_ACTION, 12, 0);
        }

        if (!tb_break_definitions_ready(tb_session_breakpoints(app->debugger))) {
            setup_text(
                &text,
                "Breakpoint work or external/uncertain managed changes prevent saving. Review managed "
                "definitions or reconcile uncertainty.");
        }
    }

    if (app->debugger && tb_break_restoration_uncertain(tb_session_breakpoints(app->debugger))) {
        int row = text.logical++ - app->setup_offset;
        if (row >= 0 && row < text.visible) {
            button(app, card.y + 3 + row, left, width, "[ Retry metadata reconciliation ]", SETUP_ACTION, 15,
                   0);
        }
    }

    button(app, card.y + card.h - 3, left, 12, "Previous", SETUP_ACTION, -1, 0);
    if (app->setup_offset + text.visible < text.logical)
        button(app, card.y + card.h - 3, left + 14, 12, "Next", SETUP_ACTION, -2, 0);

    button(app, card.y + card.h - 2, card.x + card.w - 16, 14, "[ Back ]", BACK, 0, 0);
}


static void setup_native_action(App_t *app, Control_t control)
{
    int action  = control.value;
    int ordinal = control.pane;

    if (action == 21 || action == 24) {
        const TbSetupNative_t *entry = ordinal >= 0
            ? tb_setup_capture_native_entry(app->setup, (size_t)ordinal) : NULL;
        if (!entry)
            return;
        if (action == 24) {
            (void)tb_setup_capture_native_remove(app->setup, entry->id);
            status(app, "Saved native intent removed; live definitions are unchanged.");
            return;
        }
        setup_native_cancel(app);
        if (app->setup_native_revision == UINT64_MAX) {
            status(app, "Native setup review identity exhausted; restart the frontend.");
            return;
        }
        app->setup_native_review = malloc(sizeof(*app->setup_native_review));
        if (!app->setup_native_review) {
            status(app, "Cannot allocate native intent review.");
            return;
        }
        *app->setup_native_review = *entry;
        int pane = setup_native_pane(app, entry->pane);
        TbMemoryDraft_t draft;
        app->setup_native_draft_revision = pane >= 0 &&
            tb_memory_draft(tb_session_memory(app->debugger), pane, &draft) ? draft.revision : 0;
        app->setup_information = 6;
        app->setup_offset = 0;
        return;
    }
    if (!app->setup_native_review)
        return;
    const TbSetupNative_t *entry = setup_native_entry(app, app->setup_native_review->id);
    if (!entry) {
        status(app, "Native intent changed or was removed; return and review again.");
        return;
    }
    if (action == 25) {
        if (tb_setup_capture_native_applied(app->setup, entry->id)) {
            status(app, "Remove the active native definition in its owning pane "
                        "before forgetting saved intent.");
            return;
        }
        (void)tb_setup_capture_native_remove(app->setup, entry->id);
        app->setup_information = 2;
        app->setup_offset = 0;
        status(app, "Saved native intent/set removed; live definitions are unchanged.");
        return;
    }
    if (action == 22) {
        if (entry->kind == TB_SETUP_NATIVE_BREAKPOINT) {
            for (size_t i = 0; i < tb_setup_capture_native_count(app->setup); ++i) {
                const TbSetupNative_t *origin = tb_setup_capture_native_entry(app->setup, i);
                if (origin->kind != TB_SETUP_NATIVE_SOURCE || origin->group != entry->group)
                    continue;
                bool ok = tb_setup_capture_native_match_set(app->setup, app->setup_native_review,
                    app->symbols.artifacts, tb_session_breakpoints(app->debugger));
                status(app, ok ? "Complete exact compiled set matched; Install remains explicit."
                    : "Match the group's Source first. Its complete exact compiled set requires "
                      "a supported metadata producer; no partial or nearby match is accepted.");
                return;
            }
        }
        int pane = app->demo.pane;
        SymbolPane_t *state = symbol_pane(app, pane);
        if (!state || !app->symbols.browser) {
            status(app, "Open an artifact and explicitly select its exact Symbols row "
                        "or Source preview first.");
            return;
        }
        if (entry->kind == TB_SETUP_NATIVE_SOURCE) {
            TbSymbolPreparedFact_t *fact = NULL;
            TbView_e active = app->demo.panes[pane].tabs[app->demo.panes[pane].active];
            if (active == TB_SOURCE && state->preview) {
                TbSourcePreviewView_t preview;
                if (tb_symbol_browser_source_view(app->symbols.browser, (size_t)pane, &preview))
                    (void)tb_symbol_browser_prepare_preview(app->symbols.browser, (size_t)pane,
                                                            preview.raw.identity, &fact);
            } else if (active == TB_SYMBOLS && app->demo.panes[pane].row[TB_SYMBOLS] >= 0) {
                TbSymbolDetailView_t detail;
                TbSymbolWindowView_t scope;
                TbSymbolWindowRow_t row;
                size_t member;
                bool historical;
                if (tb_symbol_browser_detail_view(app->symbols.browser, (size_t)pane, &detail, &historical) &&
                    !historical && detail.sources == 1 &&
                    tb_symbol_browser_row(app->symbols.browser, (TbSymbolBrowserPosition_t) {
                        .pane = (size_t)pane,
                        .item = (size_t)app->demo.panes[pane].row[TB_SYMBOLS]
                    }, &member, &scope, &row) && tb_symbol_record_equal(&detail.record, &row.identity) &&
                    detail.capture.context == scope.cursor.capture.context)
                    (void)tb_symbol_browser_prepare_source(app->symbols.browser,
                        (TbSymbolBrowserPosition_t) {
                            .pane = (size_t)pane,
                            .item = 0
                        }, &fact);
            }
            bool ok = fact && tb_setup_capture_native_associate(app->setup, app->setup_native_review,
                                                                 app->symbols.artifacts, fact);
            tb_symbol_prepared_release(fact);
            if (ok && entry->group) {
                uint64_t line = 0;
                bool valid = true;
                size_t members = 0;
                for (size_t i = 0; i < tb_setup_capture_native_count(app->setup); ++i) {
                    const TbSetupNative_t *member = tb_setup_capture_native_entry(app->setup, i);
                    if (member->group != entry->group || member->kind != TB_SETUP_NATIVE_BREAKPOINT)
                        continue;
                    valid = valid && member->location.line &&
                        (!line || line == member->location.line);
                    line = member->location.line;
                    ++members;
                }
                TbSymbolPreparedFact_t *matched = tb_setup_capture_native_fact(app->setup, entry->id);
                TbSymbolOutcome_e outcome = valid && members && members <= TB_BREAK_ROWS &&
                    !state->watch_pending && !state->setup_source_pending && matched
                    ? tb_symbol_browser_compile_source(app->symbols.browser, (size_t)pane, matched, line)
                    : TB_SYMBOL_UNSUPPORTED;
                tb_symbol_prepared_release(matched);
                if (outcome == TB_SYMBOL_SUCCESS) {
                    state->setup_source_pending = true;
                    state->setup_identity = entry->id;
                    state->setup_revision = app->setup_native_revision;
                }
                status(app, outcome == TB_SYMBOL_SUCCESS
                    ? "Preparing the saved exact compiled line for complete set matching; "
                      "Install remains explicit."
                    : "Source matched; compiled set preparation is unavailable. "
                      "No installation was requested.");
                return;
            }
            status(app, ok ? "Exact Source intent matched; Open/Install remains a separate explicit action."
                : "No exact current Source match; missing, changed or ambiguous metadata "
                  "remains unreassociated.");
            return;
        }
        int row_index = app->demo.panes[pane].row[TB_SYMBOLS];
        TbSymbolMergedView_t query;
        TbSymbolWindowView_t scope;
        TbSymbolWindowRow_t row;
        size_t member;
        bool historical;
        if (state->watch_pending || row_index < 0 ||
            app->demo.panes[pane].tabs[app->demo.panes[pane].active] != TB_SYMBOLS ||
            !tb_symbol_browser_view(app->symbols.browser, (size_t)pane, &query, &historical) || historical ||
            !tb_symbol_browser_row(app->symbols.browser, (TbSymbolBrowserPosition_t) {
                .pane = (size_t)pane,
                .item = (size_t)row_index
            }, &member, &scope, &row)) {
            status(app, "Select a current Symbols result first; no search or discovery was started.");
            return;
        }
        TbSymbolPreparedFact_t *previous = tb_symbol_browser_prepared(app->symbols.browser, (size_t)pane);
        TbSymbolPreparedView_t old;
        state->watch_previous = tb_symbol_prepared_view(previous, &old) ? old.identity : 0;
        tb_symbol_prepared_release(previous);
        TbSymbolOutcome_e outcome = tb_symbol_browser_prepare(app->symbols.browser,
            (TbSymbolBrowserPosition_t) {
                .pane = (size_t)pane,
                .item = (size_t)row_index
            }, entry->kind == TB_SETUP_NATIVE_WATCH ? TB_SYMBOL_PREPARE_WATCH
                : entry->kind == TB_SETUP_NATIVE_MEMORY ? TB_SYMBOL_PREPARE_MEMORY
                : TB_SYMBOL_PREPARE_BREAKPOINT);
        if (outcome != TB_SYMBOL_SUCCESS) {
            status(app, symbol_outcome(outcome));
            return;
        }
        state->setup_identity = entry->id;
        state->setup_revision = app->setup_native_revision;
        state->watch_record = row.identity;
        state->watch_query = query.query.request;
        state->watch_row = row_index;
        state->watch_pending = true;
        page(app, WORKSPACE);
        status(app, "Preparing only the explicitly selected record for native intent matching.");
        return;
    }
    if (action != 23)
        return;

    TbSymbolPreparedFact_t *fact = tb_setup_capture_native_fact(app->setup, entry->id);
    bool current = fact && tb_setup_capture_native_ready(app->setup, entry->id, app->symbols.artifacts) &&
        tb_setup_capture_native_associate(app->setup, app->setup_native_review,
                                                              app->symbols.artifacts, fact);
    bool applied = tb_setup_capture_native_applied(app->setup, entry->id);
    bool ok = false;
    int pane = setup_native_pane(app, entry->pane);
    if (current && entry->group) {
        ok = tb_setup_capture_native_install(app->setup, app->setup_native_review,
                                              app->symbols.artifacts, tb_session_breakpoints(app->debugger));
    } else if (current && !applied && entry->kind == TB_SETUP_NATIVE_WATCH) {
        uint64_t identity = 0;
        ok = tb_variables_native_restore(tb_session_variables(app->debugger), fact, entry->label,
                                          (TbVariableFormat_e)entry->format, &identity);
        if (ok)
            (void)tb_setup_capture_native_adopt(app->setup, (TbSetupNativeAdoption_t) {
                .saved = entry->id,
                .model = identity
            });
    } else if (current && entry->kind == TB_SETUP_NATIVE_MEMORY && pane >= 0) {
        TbMemoryDraft_t draft;
        ok = tb_memory_draft(tb_session_memory(app->debugger), pane, &draft) &&
             draft.revision == app->setup_native_draft_revision &&
             tb_memory_draft_native(tb_session_memory(app->debugger), pane, fact, entry->label);
        if (ok) {
            (void)tb_setup_capture_native_adopt(app->setup, (TbSetupNativeAdoption_t) {
                .saved = entry->id,
                .model = entry->pane
            });
            app->memory_input[pane][0] = 0;
            app->memory_cursor[pane] = 0;
            select_pane(app, pane);
            tb_demo_view(&app->demo, TB_MEMORY);
            page(app, WORKSPACE);
        }
    } else if (current && entry->kind == TB_SETUP_NATIVE_SOURCE && pane >= 0) {
        ok = tb_symbol_browser_source_prepared(app->symbols.browser, fact, entry->local_path,
                                                (size_t)pane) == TB_SYMBOL_SUCCESS;
        if (ok) {
            SymbolPane_t *state = symbol_pane(app, pane);
            if (state)
                state->preview = true;
            (void)tb_setup_capture_native_adopt(app->setup, (TbSetupNativeAdoption_t) {
                .saved = entry->id,
                .model = entry->pane
            });
            select_pane(app, pane);
            tb_demo_view(&app->demo, TB_SOURCE);
            page(app, WORKSPACE);
        }
    }
    tb_symbol_prepared_release(fact);
    status(app, ok ? "Native intent applied explicitly; no permissions or previous live binding restored."
        : "Unavailable or changed selection/destination/profile; intent retained. Review and match again.");
}


// action code and entry index come from separate control fields.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static void setup_activate(App_t *app, int action, int entry)
{
    if (action >= 21 && action <= 25) {
        setup_native_action(app, (Control_t) {
            .kind  = SETUP_ACTION,
            .value = action,
            .pane  = entry
        });
        return;
    }
    if (action == 6 && app->page == SETUP_RESTORE_REVIEW) {
        app->restore_selected = !app->restore_selected;
        return;
    }

    if (action == 7 && app->page == SETUP_RESTORE_REVIEW) {
        char directory[TB_SETUP_PATH];
        char stamp[256];

        if (!profile_capture(app) || !getcwd(directory, sizeof(directory)))
            return;

        TbProfile_t effective;
        char        error[160];
        if (!tb_profile_paths(app->profile, &effective, error, sizeof(error))) {
            status(app, error);
            return;
        }

        tb_profile_image_stamp(&effective, directory, stamp);
        if (tb_profile_differences(&effective, app->setup_review_connection) ||
            strcmp(directory, app->restore_directory) != 0 || strcmp(stamp, app->restore_stamp) != 0) {
            if (setup_prepare_restore(app))
                status(app, "Connection or ELF changed during review. Review again before starting.");

            return;
        }

        app->restore_confirmed = true;
        if (start_session(app))
            page_result(app, WORKSPACE);

        return;
    }

    if (!app->live && app->page != SETUP_RESTORE_REVIEW)
        return;

    if (action < 0) {
        int amount = LINES - 14;
        if (amount < 1)
            amount = 1;

        app->setup_offset += action == -1 ? -amount : amount;
        if (app->setup_offset < 0)
            app->setup_offset = 0;

        return;
    }

    if (!action) {
        page(app, SETUP_MENU);
        (void)setup_capture(app);
        return;
    }

    if (action == 1) {
        if (!setup_available(app) || !setup_capture(app))
            return;

        if (!app->setup_review)
            app->setup_review = malloc(sizeof(*app->setup_review));

        if (!app->setup_review_connection)
            app->setup_review_connection = malloc(sizeof(*app->setup_review_connection));

        if (!app->setup_review || !app->setup_review_connection) {
            status(app, "Cannot allocate setup review.");
            return;
        }

        *app->setup_review            = *tb_setup_capture_current(app->setup);
        *app->setup_review_connection = *app->session_profile;
        if (!profile_sources(app, app->setup_review_connection, true))
            return;

        page(app, SETUP_SAVE);
        app->setup_offset = 0;
        return;
    }

    if (action >= 2 && action <= 4) {
        if (action == 4)
            tb_break_refresh(tb_session_breakpoints(app->debugger));

        app->setup_information = action;
        app->setup_offset      = 0;

        page(app, SETUP_INFO);
        return;
    }

    if (action == 8) {
        tb_setup_restore_cancel(app->restoration, app->debugger);
        return;
    }

    if (action == 9 || action == 10) {
        int       pane = entry / TB_CODE_TABS;
        size_t    tab  = (size_t)(entry % TB_CODE_TABS);
        TbCode_t *code = tb_session_code(app->debugger);

        if (tb_setup_restore_active(app->restoration)) {
            status(app, "Wait for restoration to settle before retry/removal.");
            return;
        }

        bool okay = action == 9 ? tb_code_tab_retry(code, pane, tab) : tb_code_tab_close(code, pane, tab);
        if (action == 9 && !okay && !tb_code_files_ready(code)) {
            status(app, "Wait for the current source catalog; use Choose source file to refresh it.");
        } else {
            status(
                app,
                okay
                    ? "Source definition updated; debugger execution unchanged."
                    : "Source still unavailable; correct source lookup settings, refresh the catalog and "
                    "Retry.");
        }

        (void)setup_capture(app);
        return;
    }

    if (action == 11) {
        if (tb_setup_restore_active(app->restoration))
            return;

        const TbSetupBreak_t *b =
            entry >= 0 ? tb_setup_capture_retained_break(app->setup, (size_t)entry) : NULL;

        if (b) {
            uint64_t id = b->id;
            (void)tb_setup_capture_remove_break(app->setup, id);
            tb_break_restore_forget(tb_session_breakpoints(app->debugger), id);
            (void)setup_capture(app);
        }

        return;
    }

    if (action == 13 && !tb_setup_restore_active(app->restoration)) {
        TbVariables_t       *variables = tb_session_variables(app->debugger);
        TbWatchDefinition_t  w;

        if (entry >= 0 && tb_variables_definition(variables, (size_t)entry, &w)) {
            (void)tb_variables_remove_definition(variables, w.identity);
            (void)setup_capture(app);
        }

        return;
    }

    if (action == 14 && !tb_setup_restore_active(app->restoration)) {
        const TbSetupBreak_t *definition =
            entry >= 0 ? tb_setup_capture_retained_break(app->setup, (size_t)entry) : NULL;

        if (definition) {
            (void)tb_break_restore(tb_session_breakpoints(app->debugger), definition, true);
            tb_setup_restore_pump(app->restoration, app->setup, app->debugger);
        }

        return;
    }

    if (action == 15) {
        (void)tb_break_reconcile(tb_session_breakpoints(app->debugger));
        return;
    }

    if (action == 20) {
        tb_break_refresh(tb_session_breakpoints(app->debugger));
        return;
    }

    if (action == 21) {
        TbBreakpoints_t           *b = tb_session_breakpoints(app->debugger);
        const TbBreakDefinition_t *d = entry >= 0 ? tb_break_definition(b, (size_t)entry) : NULL;

        if (d && tb_break_discard_intent(b, d->identity)) {
            (void)setup_capture(app);
            status(app, "Entire managed definition excluded from the unsaved draft; GDB unchanged.");
        } else {
            status(app, "Wait for a complete current breakpoint listing before exclusion.");
        }

        return;
    }

    if (action == 16) {
        TbBreakpoints_t      *b   = tb_session_breakpoints(app->debugger);
        const TbBreakpoint_t *row = entry >= 0 ? tb_break_row(b, (size_t)entry) : NULL;

        if (!row || !tb_break_importable(b, row->id, &app->import_definition) ||
            (tb_break_owned(b, row->id) && !tb_break_managed(b, row->id))) {
            status(app, "Refresh the complete breakpoint listing before review.");
            return;
        }

        (void)snprintf(app->import_backend, sizeof(app->import_backend), "%s", row->id);
        app->import_revision          = tb_break_revision(b);
        app->import_hardware          = app->import_ignore = -1;
        app->import_definition.ignore = row->ignore;
        app->setup_information        = 5;
        app->setup_offset             = 0;
        return;
    }

    if (action == 17) {
        app->import_hardware = app->import_hardware < 0 ? 0 : !app->import_hardware;
        return;
    }

    if (action == 18) {
        app->import_ignore = app->import_ignore < 0 ? 0 : !app->import_ignore;
        return;
    }

    if (action == 19) {
        TbBreakpoints_t     *b = tb_session_breakpoints(app->debugger);
        TbBreakDefinition_t  current;

        if (app->import_hardware < 0 || app->import_ignore < 0) {
            status(app, "Choose hardware and ignore-count intent before inclusion.");
            return;
        }

        if (tb_setup_restore_active(app->restoration) || app->import_revision != tb_break_revision(b) ||
            !tb_break_importable(b, app->import_backend, &current)) {
            status(app, "Breakpoint metadata changed; refresh and review again.");
            return;
        }

        app->import_definition.hardware   = app->import_hardware != 0;
        app->import_definition.ignore_set = app->import_ignore != 0;
        if (!app->import_ignore)
            app->import_definition.ignore = 0;

        if (tb_break_managed(b, app->import_backend)) {
            if (!tb_break_review_intent(b, app->import_backend, &app->import_definition)) {
                status(
                    app,
                    "Reviewed intent does not match current supported attributes; resolve the external "
                    "change before saving.");
                return;
            }
        } else {
            if (tb_break_owned(b, app->import_backend)) {
                status(app, "Breakpoint is already included.");
                return;
            }

            TbSetupBreak_t candidate = {0};
            uint64_t       address;

            memcpy(candidate.location, app->import_definition.location, sizeof(candidate.location));
            if (tb_session_kind(app->debugger) == TB_SESSION_LOCAL &&
                tb_session_state(app->debugger) == TB_SESSION_STOPPED &&
                tb_break_literal(&candidate, &address) && address) {
                (void)tb_images_native_mapping(tb_session_target_pid(app->debugger), address,
                                               &app->import_definition.mapping);
            }

            uint64_t id = tb_setup_capture_import_break(app->setup, &app->import_definition);
            if (!id || !tb_break_restore_draft(b, id, app->import_backend)) {
                if (id) {
                    (void)tb_setup_capture_remove_break(app->setup, id);
                    (void)setup_capture(app);
                }

                status(app, "Cannot include definition; the saved-entry limit or allocation failed.");
                return;
            }
        }

        (void)setup_capture(app);
        app->setup_information = 4;
        app->setup_offset      = 0;

        status(app, "Reviewed definition included in the unsaved setup draft.");
        return;
    }

    if (action == 12) {
        tb_setup_restore_acknowledge(app->restoration);
        tb_setup_restore_pump(app->restoration, app->setup, app->debugger);
        return;
    }

    if (action == 5) {
        if (!tb_profiles_find(app->profiles, app->setup_profile) || !setup_available(app) ||
            !setup_capture(app)) {
            return;
        }

        TbProfile_t snapshot = *app->session_profile;
        if (!profile_sources(app, &snapshot, true))
            return;

        if (!app->setup_review || !app->setup_review_connection ||
            !tb_setup_equal(app->setup_review, tb_setup_capture_current(app->setup)) ||
            tb_profile_differences(&snapshot, app->setup_review_connection)) {
            if (app->setup_review && app->setup_review_connection) {
                *app->setup_review            = *tb_setup_capture_current(app->setup);
                *app->setup_review_connection = snapshot;
            }

            app->setup_offset = 0;
            status(app, "Definitions changed. Review the updated setup before saving.");
            return;
        }

        (void)snprintf(snapshot.name, sizeof(snapshot.name), "%s", app->setup_profile);
        if (!tb_profiles_save_setup(app->profiles, app->setup_profile, tb_setup_capture_current(app->setup),
                                    &snapshot, app->launch_directory)) {
            status(app, tb_profiles_error(app->profiles));
            return;
        }

        (void)tb_setup_capture_saved(app->setup);
        app->setup_skipped = false;
        page(app, SETUP_MENU);
        status(app, *tb_profiles_error(app->profiles) ? tb_profiles_error(app->profiles)
            : "Setup saved. Connection profile unchanged.");
    }
}


static size_t profile_item_count(const App_t *app)
{
    return app->profile_group == 0 ? app->profile->directory_count
        : app->profile_group == 1 ? app->profile->rule_count
        : app->profile_group == 2 ? app->profile->scripts.count
        : app->profile_group == 3 ? app->profile->search.count
        : 0;
}


static const char *profile_item_text(const App_t *app, size_t index)
{
    return app->profile_group == 0 ? app->profile->directories[index]
        : app->profile_group == 1 ? app->profile->rules[index].from
        : app->profile_group == 2 ? app->profile->scripts.values[index]
        : app->profile_group == 3 ? app->profile->search.values[index]
        : "";
}


static const TbProfile_t *profile_list_at(const App_t *app, size_t index)
{
    size_t at = 0;
    for (size_t i = 0; i < TB_PROFILE_RECENT; ++i) {
        const char *name = tb_profiles_recent(app->profiles, i);
        if (!name)
            break;

        if (at++ == index)
            return tb_profiles_find(app->profiles, name);
    }

    for (size_t i = 0; i < tb_profiles_count(app->profiles); ++i) {
        const TbProfile_t *p      = tb_profiles_at(app->profiles, i);
        bool               recent = false;

        for (size_t j = 0; j < TB_PROFILE_RECENT; ++j) {
            const char *name = tb_profiles_recent(app->profiles, j);
            if (!name)
                break;

            recent = recent || strcmp(p->name, name) == 0;
        }

        if (!recent && at++ == index)
            return p;
    }

    return NULL;
}


static void profile_edit(App_t *app, int operation, const char *initial)
{
    if (operation == 0) {
        (void)snprintf(app->profile_original_name, sizeof(app->profile_original_name), "%s",
                       app->profile->name);
    }

    app->profile_text = operation;

    size_t n = mbstowcs(app->input, initial, FIELD_SIZE);
    if (n == (size_t)-1 || n >= FIELD_SIZE) {
        status(app, "Saved text exceeds this input field; no change made.");
        return;
    }

    app->input[n] = 0;
    page(app, PROFILE_TEXT);
    app->cursor = n;
}


static void draw_profiles(App_t *app)
{
    static const char *const groups[] = {
        "Source directories",
        "Source mappings",
        "Ordered OpenOCD scripts",
        "OpenOCD search directories"
    };
    bool   wrap_actions   = app->page == PROFILE_LIST && COLS < 78;
    size_t count =
        app->page == PROFILE_LIST ? tb_profiles_count(app->profiles) : profile_item_count(app);
    int    options_height = app->profile->kind == 1 ? 16 : app->profile->kind ? 14 : 11;
    TbRect_t card = menu_card(app, 96, app->page == PROFILE_CONFIRM ? 9
        : app->page == PROFILE_OPTIONS
        ? options_height
        : 10 + (wrap_actions ? 1 : 0) + (int)(count > 8 ? 8 : count));
    int  left            = card.x + 2;
    int  top             = card.y;
    int  width           = card.w - 4;
    bool compact_options = app->page == PROFILE_OPTIONS && card.h < options_height;
    const char *title =
        app->page == PROFILE_LIST
            ? (tb_profiles_read_only(app->profiles) ? "READ ONLY: profiles (repair and Reload)" : "Profiles")
            : app->page == PROFILE_OPTIONS ? (app->profile->kind == 0 ? "Profile options | Linux application"
                : app->profile->kind == 1 ? "Profile options | Embedded target"
                : "Profile options | GDB server")
            : app->page == PROFILE_CONFIRM ? "Confirm profile change"
            : app->profile_group >= 0 && app->profile_group < 4 ? groups[app->profile_group]
            : "Profile entries";

    tb_text(top + (compact_options ? 0 : 1), left, width, TB_PINK, A_BOLD, title);
    int subtitle = top + (compact_options ? 1 : 2);
    if (app->page == PROFILE_LIST || app->page == PROFILE_CONFIRM) {
        tb_text(subtitle, left, width, TB_MUTED, 0,
                app->page == PROFILE_LIST ? "Saved profiles / recent sessions" : "Review before confirming");
    } else {
        tb_text(subtitle, left, width, TB_MUTED, 0, "Unsaved until ");
        tb_text(subtitle, left + 14, width - 14, TB_CYAN, A_BOLD, "Save profile");
    }
    draw_footer(footer_message(app), "Tab / arrows / Enter | Esc back | Ctrl+Q quit app", TB_STATUS_TEXT,
                TB_HINT_TEXT);
    if (app->page == PROFILE_CONFIRM) {
        char text[160];
        (void)snprintf(text, sizeof(text), "%s profile: %s?", app->profile_replacing ? "Replace" : "Delete",
                       app->profile->name);
        tb_text(top + 4, left, width, TB_ORANGE, A_BOLD, text);
        if (tb_profiles_has_setup(app->profiles, app->profile->name)) {
            tb_text(top + 5, left, width, TB_MUTED, 0,
                    app->profile_replacing ? "The saved setup is retained for compatibility review."
                        : "The associated saved setup will also be deleted.");
        }

        button(app, top + 7, left, 16, "[ Confirm ]", PROFILE_ACTION, 30, 0);
        button(app, top + 7, left + 18, 14, "[ Cancel ]", BACK, 0, 0);
        return;
    }

    if (app->page == PROFILE_OPTIONS) {
        int row = compact_options ? 3 : 4;
        for (int i = 0; i < 4; ++i) {
            if ((i == 2 || i == 3) && app->profile->kind != 1)
                continue;

            button(app, top + row++, left, width, groups[i], PROFILE_ACTION, 10 + i, 0);
        }

        if (app->profile->kind) {
            char protocol[80];
            (void)snprintf(protocol, sizeof(protocol), "Remote protocol: %s", app->profile->protocol);
            if (!compact_options)
                ++row;

            button(app, top + row++, left, width, protocol, PROFILE_ACTION, 23, 0);
        }

        if (!compact_options) {
            tb_text(
                top + row + 1, left, width, TB_MUTED, 0,
                app->profile->kind == 1
                    ? "Ordered scripts override board/adapter fields; search paths retain order. Review "
                    "before starting tools."
                    : "PID, environment overrides and runtime/workspace contents are not saved.");
        }

        button(app, top + card.h - 2, left, 14, "[ Back ]", BACK, 0, 0);
        if (tb_profiles_find(app->profiles, app->profile->name))
            button(app, top + card.h - 2, left + 16, 18, "[ Duplicate ]", PROFILE_ACTION, 24, 0);

        return;
    }

    int visible = card.h - 10 - (wrap_actions ? 1 : 0);
    if (visible > 8)
        visible = 8;

    if (visible < 1)
        visible = 1;

    if (app->profile_offset < 0 || (size_t)app->profile_offset >= count)
        app->profile_offset = 0;

    for (int i = 0; i < visible && (size_t)i + (size_t)app->profile_offset < count; ++i) {
        int  item = i + app->profile_offset;
        char label[1200];

        if (app->page == SCRIPT_LIST) {
            page(app, CONFIGURE);
            break;
        }

        if (app->page == SCRIPT_FILTER) {
            page(app, SCRIPT_LIST);
            break;
        }

        if (app->page == PROFILE_LIST) {
            const TbProfile_t *p = profile_list_at(app, (size_t)item);
            if (!p)
                continue;

            bool recent = false;
            for (size_t j = 0; j < TB_PROFILE_RECENT; ++j) {
                const char *name = tb_profiles_recent(app->profiles, j);
                recent = recent || (name && strcmp(name, p->name) == 0);
            }

            (void)snprintf(label, sizeof(label), "%s%s | %s%s", recent ? "Recent: " : "", p->name,
                           session_names[p->kind], "");
        } else {
            (void)snprintf(label, sizeof(label), "%s%d: %.1023s", item == app->profile_selected ? "> " : "",
                           item + 1, profile_item_text(app, (size_t)item));
        }

        button(app, top + 4 + i, left, width, label, app->page == PROFILE_LIST ? PROFILE_PICK : PROFILE_ITEM,
               item, 0);
    }

    if (!count)
        tb_text(top + 3, left, width, TB_MUTED, 0, "No entries yet.");

    button(app, top + card.h - 5, left, 12, "Previous", PROFILE_ACTION, 1, -visible);
    button(app, top + card.h - 5, left + 14, 10, "Next", PROFILE_ACTION, 1, visible);
    if (app->page == PROFILE_LIST) {
        int bottom = top + card.h - 2;
        button(app, bottom - (wrap_actions ? 1 : 0), left, 12, " New native ", CHOOSE_SESSION, 0, 0);
        button(app, bottom - (wrap_actions ? 1 : 0), left + 14, 13, " New OpenOCD ", CHOOSE_SESSION, 1, 0);
        button(app, bottom, left + (wrap_actions ? 0 : 29), 12, " New remote ", CHOOSE_SESSION, 2, 0);
        button(app, bottom, left + (wrap_actions ? 14 : 43), 13, " Reload file ", PROFILE_ACTION, 0, 0);
    } else if (app->profile_group != 4) {
        button(app, top + card.h - 3, left, 10, "Add entry", PROFILE_ACTION, 20, 0);
        button(app, top + card.h - 3, left + 12, 12, "Edit entry", PROFILE_ACTION, 21, 0);
        button(app, top + card.h - 3, left + 26, 14, "Remove entry", PROFILE_ACTION, 22, 0);
    }

    button(app, top + card.h - 2, card.x + card.w - 14, 12, "[ Back ]", BACK, 0, 0);
}


static void profile_finish(App_t *app, bool ok)
{
    status(app, !ok || *tb_profiles_error(app->profiles) ? tb_profiles_error(app->profiles)
        : "Profile file saved atomically.");
    if (ok && app->live) {
        if (*app->profile->name && tb_profiles_find(app->profiles, app->profile->name)) {
            if (strcmp(app->setup_profile, app->profile->name) != 0) {
                app->setup_skipped = tb_profiles_has_setup(app->profiles, app->profile->name);

                TbSetup_t *saved = tb_profiles_setup(app->profiles, app->profile->name);
                if (saved)
                    (void)tb_setup_capture_baseline(app->setup, saved);

                free(saved);
            }

            (void)snprintf(app->setup_profile, sizeof(app->setup_profile), "%s", app->profile->name);
        } else {
            app->setup_profile[0] = 0;
        }
    }

    if (ok)
        page_result(app, app->profile_return);
}


static void profile_activate(App_t *app, Control_t control)
{
    if (control.kind == PROFILE_OPEN) {
        if (control.value == 0) {
            app->profile_offset = 0;
            page(app, PROFILE_LIST);
            return;
        }

        app->profile_return =
            app->live ? (app->page == SETUP_MENU || app->page == SETUP_SAVE ? SETUP_MENU : WORKSPACE)
                : app->page == REVIEW ? REVIEW
                : CONFIGURE;
        if (!profile_capture(app))
            return;

        if (control.value == 1) {
            page(app, PROFILE_OPTIONS);
        } else if (control.value == 3) {
            if (!tb_profiles_find(app->profiles, app->profile->name)) {
                status(app, "Load a saved profile before deleting it.");
                return;
            }

            app->profile_replacing = false;
            page(app, PROFILE_CONFIRM);
        } else {
            profile_edit(app, 0, app->profile->name);
        }
    } else if (control.kind == PROFILE_PICK) {
        const TbProfile_t *p = control.value < 0
            ? tb_profiles_find(app->profiles, tb_profiles_recent(app->profiles, 0))
            : profile_list_at(app, (size_t)control.value);

        (void)profile_load(app, p);
    } else if (control.kind == PROFILE_ITEM) {
        app->profile_selected = control.value;
    } else {
        int action = control.value;
        if (action == 0) {
            bool loaded = tb_profiles_load(app->profiles);
            status(app, loaded && !tb_profiles_read_only(app->profiles) ? "Profile file reloaded."
                : tb_profiles_error(app->profiles));
        } else if (action == 1) {
            app->profile_offset += control.pane;
        } else if (action >= 10 && action <= 13) {
            app->profile_group    = action - 10;
            app->profile_selected = app->profile_offset = 0;

            page(app, PROFILE_ITEMS);
        } else if (action == 23) {
            (void)snprintf(app->profile->protocol, sizeof(app->profile->protocol), "%s",
                           strcmp(app->profile->protocol, "remote") == 0 ? "extended-remote" : "remote");
        } else if (action == 24) {
            profile_edit(app, 6, "");
        } else if (action == 30) {
            bool ok = app->profile_replacing ? tb_profiles_put(app->profiles, app->profile, true)
                : tb_profiles_remove(app->profiles, app->profile->name);

            if (ok && !app->profile_replacing)
                app->profile->name[0] = 0;

            profile_finish(app, ok);
        } else if (action >= 20 && action <= 22) {
            size_t count    = profile_item_count(app);
            int    group    = app->profile_group;
            size_t selected = action == 20 ? count : (size_t)app->profile_selected;

            if ((action != 20 && selected >= count) ||
                (action == 20 && count >= (group < 2 ? TB_PROFILE_SOURCES : TB_PROFILE_WORDS))) {
                status(app, "Select an entry or remove one before adding beyond the limit.");
                return;
            }

            app->profile_selected = (int)selected;
            if (action == 22) {
                if (group == 0) {
                    memmove(app->profile->directories[selected], app->profile->directories[selected + 1],
                            (count - selected - 1) * TB_PROFILE_PATH);
                    --app->profile->directory_count;
                } else if (group == 1) {
                    memmove(&app->profile->rules[selected], &app->profile->rules[selected + 1],
                            (count - selected - 1) * sizeof(app->profile->rules[0]));
                    --app->profile->rule_count;
                } else {
                    TbProfileWords_t *words = group == 2 ? &app->profile->scripts : &app->profile->search;
                    memmove(words->values[selected], words->values[selected + 1],
                            (count - selected - 1) * TB_PROFILE_WORD);
                    --words->count;
                }
            } else {
                profile_edit(app,
                             group == 0 ? 1
                                 : group == 1 ? 2
                                 : group == 2 ? 4
                                 : 5,
                             action == 20 ? "" : profile_item_text(app, selected));
            }
        }
    }
}


static void profile_text_submit(App_t *app, const char *input)
{
    TbProfile_t *p     = app->profile;
    size_t       index = (size_t)app->profile_selected;

    if (app->profile_text == 6) {
        if (!tb_profiles_duplicate(app->profiles, p->name, input)) {
            status(app, tb_profiles_error(app->profiles));
            return;
        }

        page(app, PROFILE_OPTIONS);
        status(app, "Saved profile and setup duplicated. Unsaved draft unchanged.");
        return;
    }

    if (app->profile_text == 0) {
        if (!*input || strlen(input) >= sizeof(p->name)) {
            status(app, "Use a nonempty profile name shorter than 64 bytes.");
            return;
        }

        (void)snprintf(p->name, sizeof(p->name), "%s", input);
        if (!tb_profile_valid(p)) {
            status(app, "Invalid profile fields or duplicate source prefixes.");
            return;
        }

        if (tb_profiles_find(app->profiles, p->name)) {
            app->profile_replacing = true;
            page(app, PROFILE_CONFIRM);
        } else {
            profile_finish(app, tb_profiles_put(app->profiles, p, false));
        }

        return;
    }

    {
        size_t limit = app->profile_text >= 4 ? TB_PROFILE_WORD : TB_PROFILE_PATH;
        if (!*input || strlen(input) >= limit) {
            status(app, "Entry is empty or exceeds its field limit.");
            return;
        }

        if (app->profile_text == 2) {
            (void)snprintf(app->profile_from, sizeof(app->profile_from), "%s", input);
            profile_edit(app, 3, index < p->rule_count ? p->rules[index].to : "");
            return;
        }

        if (app->profile_text == 1) {
            (void)snprintf(p->directories[index], TB_PROFILE_PATH, "%s", input);
            if (index == p->directory_count)
                ++p->directory_count;
        } else if (app->profile_text == 3) {
            (void)snprintf(p->rules[index].from, TB_PROFILE_PATH, "%s", app->profile_from);
            (void)snprintf(p->rules[index].to, TB_PROFILE_PATH, "%s", input);
            if (index == p->rule_count)
                ++p->rule_count;
        } else {
            TbProfileWords_t *words = app->profile_text == 4 ? &p->scripts : &p->search;
            memcpy(words->values[index], input, strlen(input) + 1);
            if (index == words->count)
                ++words->count;
        }
    }
    page(app, PROFILE_ITEMS);
    status(app, "Draft updated. Return to configuration and Save profile to persist.");
}


static bool prepare_paths(App_t *app)
{
    app->review_ready = false;
    if (!profile_capture(app))
        return false;

    if (!app->review_paths)
        app->review_paths = malloc(sizeof(*app->review_paths));

    char error[160];
    if (!app->review_paths || !getcwd(app->review_directory, sizeof(app->review_directory))) {
        status(app, "Cannot record effective connection paths.");
        return false;
    }

    if (!tb_profile_paths(app->profile, app->review_paths, error, sizeof(error))) {
        status(app, error);
        return false;
    }

    tb_profile_image_stamp(app->review_paths, app->review_directory, app->review_stamp);
    app->review_ready = true;

    return true;
}


static bool prepare_server(App_t *app)
{
    if (!profile_capture(app))
        return false;

    if (!app->server_plan)
        app->server_plan = malloc(sizeof(*app->server_plan));

    if (!app->server_plan) {
        status(app, "Cannot allocate server configuration.");
        return false;
    }

    char error[192];
    if (!tb_openocd_plan(app->profile, app->server_plan, error, sizeof(error))) {
        status(app, error);
        return false;
    }

    return true;
}


static void draw_server_review(App_t *app)
{
    TbRect_t card  = menu_card(app, 100, 24);
    int      left  = card.x + 2;
    int      top   = card.y;
    int      width = card.w - 4;

    draw_header(app, "Review OpenOCD session");

    TbOpenOcdPlan_t *p = app->server_plan;
    if (!p) {
        tb_text(top + 1, left, width, TB_ORANGE, 0, "Return to configuration and review the setup.");
        button(app, top + 5, left, 12, "[ Back ]", BACK, 0, 0);
        return;
    }

    char summary[1600];
    (void)snprintf(summary, sizeof(summary), "Endpoint: %s | %s", p->endpoint,
                   p->start_server ? "Start owned OpenOCD" : "Connect to existing server (never owned)");
    tb_text(top, left, width, TB_CYAN, A_BOLD, summary);
    (void)snprintf(summary, sizeof(summary), "GDB: %s", app->review_paths->gdb);
    tb_text(top + 1, left, width, TB_MUTED, 0, summary);
    (void)snprintf(summary, sizeof(summary), "Symbols: %s", *app->review_paths->executable
        ? app->review_paths->executable : "none (source stepping unavailable)");
    tb_text(top + 2, left, width, TB_MUTED, 0, summary);
    tb_text(top + 3, left, width, TB_PANEL, A_BOLD,
            "Literal argument vector (each indexed item is one argument)");

    const char *warning = "No frontend flash/reset/resume commands are added. "
                          "OpenOCD initialization and selected scripts can affect the target; "
                          "review the actual configuration.";
    int warning_rows   = paragraph_rows(warning, width);
    int action_y       = top + card.h - 1;
    int paging_y       = action_y - 2;
    int warning_y      = paging_y - 1 - warning_rows;
    int argument_y     = warning_y - (top + 5) >= 1 ? top + 5 : top + 4;
    int argument_width = width;
    int visible        = warning_y - argument_y;
    int logical        = 0;

    if (visible < 1)
        visible = 1;

    for (size_t i = 0; i < p->count; ++i) {
        (void)snprintf(summary, sizeof(summary), "argv[%zu]: %s", i, p->argv[i]);

        size_t n = strlen(summary);
        for (size_t at = 0; at < n; at += (size_t)argument_width, ++logical) {
            if (logical >= app->review_offset && logical < app->review_offset + visible)
                tb_text(argument_y + logical - app->review_offset, left, width, TB_PANEL, 0, summary + at);
        }
    }

    menu_paragraph(card, warning_y - top, warning_rows, warning, TB_ORANGE);
    button(app, action_y, left, 18, p->start_server ? "[ Start session ]" : "[ Connect ]", PREVIEW, 0, 0);
    button(app, action_y, left + 20, 12, "[ Back ]", BACK, 0, 0);

    if (app->review_offset > 0)
        button(app, paging_y, left, 14, "Previous argv", REVIEW_PAGE, -visible, 0);
    if (app->review_offset + visible < logical)
        button(app, paging_y, left + 17, 14, "Next argv", REVIEW_PAGE, visible, 0);
}


static bool script_matches(const App_t *app, const TbOpenOcdScript_t *script)
{
    return script->kind == app->script_kind &&
           (!*app->script_filter || strstr(script->path, app->script_filter));
}


static int script_count(const App_t *app)
{
    int count = 0;
    for (size_t i = 0; app->catalog && i < app->catalog->count; ++i) {
        if (script_matches(app, &app->catalog->scripts[i]))
            ++count;
    }

    return count;
}


static int script_visible(void)
{
    int height = selection_menu_height();
    if (height > LINES - 7)
        height = LINES - 7;

    int visible = height - 5;

    return visible > 0 ? visible : 1;
}


static void script_scroll(App_t *app, int offset)
{
    TbScroll_t bar = axis_scroll(script_count(app), script_visible(), offset);
    app->script_offset = bar.offset;
}


static void script_move(App_t *app, int delta)
{
    int count = script_count(app);
    if (!count)
        return;

    int selected = app->script_selected + delta;
    if (selected < 0)
        selected = 0;

    if (selected >= count)
        selected = count - 1;

    app->script_selected = selected;

    int visible = script_visible();
    if (selected < app->script_offset)
        app->script_offset = selected;

    if (selected >= app->script_offset + visible)
        app->script_offset = selected - visible + 1;

    app->script_refocus = true;
}


static void draw_scripts(App_t *app)
{
    script_scroll(app, app->script_offset);
    if (app->viewport_refocus && app->viewport_focus.kind == SCRIPT_PICK) {
        int ordinal = 0;
        for (size_t i = 0; app->catalog && i < app->catalog->count; ++i) {
            if (!script_matches(app, &app->catalog->scripts[i]))
                continue;
            if ((int)i == app->viewport_focus.value)
                app->script_selected = ordinal;
            ++ordinal;
        }
    }

    if (app->script_refocus)
        app->focus = app->script_selected - app->script_offset;

    app->script_refocus = false;

    TbRect_t card  = menu_card(app, 96, selection_menu_height());
    int      left  = card.x + 2;
    int      top   = card.y;
    int      width = card.w - 5;

    draw_header(app, "Installed OpenOCD scripts");

    char summary[384];
    (void)snprintf(
        summary, sizeof(summary), "Filter: %s%s", *app->script_filter ? app->script_filter : "(all)",
        app->catalog && app->catalog->truncated ? " | bounded catalog; manual paths remain available" : "");
    tb_text(top, left, width, TB_CYAN, 0, summary);

    int visible = card.h - 5;
    if (visible < 1)
        visible = 1;

    int found = 0;
    for (size_t i = 0; app->catalog && i < app->catalog->count; ++i) {
        const TbOpenOcdScript_t *script = &app->catalog->scripts[i];
        if (!script_matches(app, script))
            continue;

        if (found >= app->script_offset && found < app->script_offset + visible) {
            char   label[TB_PROFILE_PATH];
            size_t length = strlen(script->path);

            if (length > (size_t)width && width > 3) {
                (void)snprintf(label, sizeof(label), "...%s", script->path + length - (size_t)(width - 3));
            } else {
                (void)snprintf(label, sizeof(label), "%s", script->path);
            }

            button(app, top + 2 + found - app->script_offset, left, width, label, SCRIPT_PICK, (int)i, 0);
        }

        ++found;
    }

    if (!found) {
        tb_text(top + 2, left, width, TB_ORANGE, 0,
                "No matching installed scripts. Add search paths in Profile options or type a custom path.");
    }

    TbScroll_t bar = axis_scroll(found, visible, app->script_offset);
    if (bar.maximum > 0) {
        TbRect_t frame = card;
        ++frame.y;
        --frame.h;
        TbRect_t track = tb_scrollbar_track(frame, false);
        tb_render_scrollbar(track, bar, false);
        (void)add_control(app, track, SCRIPT_SCROLLBAR, 0, 0);
    }

    button(app, top + card.h - 2, left, 12, "[ Filter ]", SCRIPT_ACTION, 0, 0);
    button(app, top + card.h - 2, left + 14, 12, "[ Back ]", BACK, 0, 0);
}


static bool start_session(App_t *app)
{
    if (!profile_capture(app) || !getcwd(app->launch_directory, sizeof(app->launch_directory))) {
        if (!*app->status)
            status(app, "Cannot record the session launch directory.");

        return false;
    }

    TbProfile_t effective;
    char        path_error[160];
    char        stamp[256];
    if (!tb_profile_paths(app->profile, &effective, path_error, sizeof(path_error))) {
        status(app, path_error);
        return false;
    }

    tb_profile_image_stamp(&effective, app->launch_directory, stamp);
    if (!app->review_ready || tb_profile_differences(&effective, app->review_paths) ||
        strcmp(app->launch_directory, app->review_directory) != 0 ||
        strcmp(stamp, app->review_stamp) != 0) {
        if (prepare_paths(app)) {
            if (app->session == 1 && !prepare_server(app))
                return false;
            page(app, REVIEW);
            status(app, "Connection paths or ELF changed. Review again before starting.");
        }
        return false;
    }

    char values[FORM_FIELDS][FIELD_SIZE * 4];
    for (int i = 0; i < FORM_FIELDS; ++i) {
        if (!field_utf8(app->forms[app->session].values[i], values[i], sizeof(values[i]))) {
            status(app, "Field encoding/length is invalid.");
            return false;
        }
    }

    TbSessionWords_t arguments   = {0};
    TbSessionWords_t environment = {0};
    char             error[160];

    if (app->session == 0 && !app->forms[0].alternate &&
        (!tb_session_words(values[2], &arguments, error, sizeof(error)) ||
         !tb_session_words(values[7], &environment, error, sizeof(error)))) {
        status(app, error);
        return false;
    }

    pid_t pid = 0;
    if (app->session == 0 && app->forms[0].alternate) {
        unsigned long number = 0;
        for (size_t i = 0; values[6][i]; ++i) {
            unsigned char c = (unsigned char)values[6][i];
            if (c < '0' || c > '9' || number > ((unsigned long)INT_MAX - (c - '0')) / 10) {
                status(app, "PID must contain decimal digits.");
                return false;
            }

            number = number * 10 + c - '0';
        }

        pid = (pid_t)number;
    }

    TbSessionConfig_t config = {
        .attach      = app->forms[0].alternate,
        .pid         = pid,
        .gdb         = effective.gdb,
        .executable  = effective.executable,
        .directory   = app->forms[0].alternate ? "" : effective.directory,
        .arguments   = &arguments,
        .environment = &environment
    };

    if (app->session == 2) {
        config = (TbSessionConfig_t) {
            .kind       = strcmp(app->profile->protocol, "extended-remote") == 0
                ? TB_SESSION_EXTENDED_REMOTE
                : TB_SESSION_REMOTE,
            .endpoint   = values[0],
            .executable = effective.executable,
            .gdb        = effective.gdb
        };
    }

    if (app->session == 1) {
        if (!prepare_server(app))
            return false;

        config = (TbSessionConfig_t) {
            .kind       = strcmp(app->profile->protocol, "extended-remote") == 0
                ? TB_SESSION_EXTENDED_REMOTE
                : TB_SESSION_REMOTE,
            .endpoint   = app->server_plan->endpoint,
            .executable = effective.executable,
            .gdb        = effective.gdb,
            .openocd    = app->server_plan
        };
    }

    if (!tb_session_start(app->debugger, &config)) {
        status(app, tb_session_message(app->debugger));
        return false;
    }
    if (app->symbols.browser && tb_symbol_browser_native_profiles(app->symbols.browser)) {
        tb_symbol_native_profiles_clear(tb_symbol_browser_native_profiles(app->symbols.browser));
        tb_variables_native_adapter(tb_session_variables(app->debugger),
            tb_symbol_native_watch_adapter(app->symbols.browser));
        tb_memory_native_adapter(tb_session_memory(app->debugger),
            tb_symbol_native_memory_adapter(app->symbols.browser));
        (void)tb_code_native_adapter(tb_session_code(app->debugger),
            tb_symbol_native_code_adapter(app->symbols.browser));
        tb_break_native_adapter(tb_session_breakpoints(app->debugger),
            tb_symbol_native_break_adapter(app->symbols.browser));
    }

    *app->session_profile = effective;
    if (!*app->session_profile->gdb)
        (void)snprintf(app->session_profile->gdb, sizeof(app->session_profile->gdb), "gdb");

    (void)snprintf(app->setup_profile, sizeof(app->setup_profile), "%s",
                   tb_profiles_find(app->profiles, app->profile->name) ? app->profile->name : "");

    TbSetup_t *saved = tb_profiles_setup(app->profiles, app->setup_profile);
    setup_native_cancel(app);
    tb_setup_capture_destroy(app->setup);
    app->setup         = tb_setup_capture_create(saved);
    app->setup_skipped = saved != NULL;

    free(saved);

    const char     *directories[TB_PROFILE_SOURCES];
    TbSourceRule_t  rules[TB_PROFILE_SOURCES];

    for (size_t i = 0; i < app->profile->directory_count; ++i)
        directories[i] = app->profile->directories[i];

    for (size_t i = 0; i < app->profile->rule_count; ++i) {
        (void)snprintf(rules[i].from, sizeof(rules[i].from), "%s", app->profile->rules[i].from);
        (void)snprintf(rules[i].to, sizeof(rules[i].to), "%s", app->profile->rules[i].to);
    }

    (void)tb_code_restore_settings(tb_session_code(app->debugger), directories, app->profile->directory_count,
                                   rules, app->profile->rule_count);
    app->recent_pending = *app->profile->name && tb_profiles_find(app->profiles, app->profile->name);
    memset(app->memory_input, 0, sizeof(app->memory_input));
    memset(app->memory_cursor, 0, sizeof(app->memory_cursor));
    memset(app->command_input, 0, sizeof(app->command_input));
    memset(app->command_cursor, 0, sizeof(app->command_cursor));
    memset(app->source_tabs, 0, sizeof(app->source_tabs));
    memset(app->source_revision, 0, sizeof(app->source_revision));
    tb_setup_restore_destroy(app->restoration);
    app->restoration = tb_setup_restore_create();
    app->symbols.offline = false;
    app->live        = true;
    app->previewed   = true;
    if (app->restore_confirmed && app->restore_selected && (!app->restore_definition || !app->restoration)) {
        tb_session_close(app->debugger);
        status(app, "Cannot allocate restoration progress; closing session. Saved setup preserved.");
        return false;
    }

    if (app->restore_confirmed && app->restore_selected && app->restore_definition && app->restoration) {
        if (tb_setup_capture_restore(app->setup, app->restore_definition, &app->layout, &app->demo,
                                     tb_session_code(app->debugger), tb_session_memory(app->debugger),
                                     tb_session_variables(app->debugger))) {
            for (int i = 0; i < TB_MAX_PANES; ++i) {
                if (app->restore_definition->panes[i].used) {
                    (void)mbstowcs(app->memory_input[i], app->restore_definition->panes[i].memory_expression,
                                   FIELD_SIZE);
                    app->memory_cursor[i] = wcslen(app->memory_input[i]);
                }
            }

            app->setup_skipped = false;
            tb_setup_restore_begin(app->restoration);
            tb_session_setup_interlock(app->debugger, true, false);
        } else {
            tb_session_close(app->debugger);
            status(app, "Cannot restore local definitions; closing session. Saved setup preserved.");
            return false;
        }
    }

    app->restore_confirmed = false;
    app->fullscreen_source = -1;

    reset_lower(app);
    memset(app->frame_details, 0, sizeof(app->frame_details));
    app->execution_pane   = app->demo.pane;
    app->instruction_mode = false;

    code_focus(app, app->demo.pane);
    (void)setup_capture(app);
    for (int i = 0; i < TB_MAX_PANES; ++i)
        app->follow_log[i] = true;

    status(app, tb_session_message(app->debugger));

    return true;
}


static void request_leave(App_t *app, bool quit)
{
    if (app->live && (app->leave_session || tb_session_state(app->debugger) == TB_SESSION_CLOSING)) {
        app->exit_after_close = app->exit_after_close || quit;
        app->leave_session    = true;
        return;
    }

    if (app->page == KEYBINDS && keybind_dirty(app)) {
        app->key_capture = -1;
        app->key_confirm = quit ? 3 : 1;
        app->count       = 0;
        app->focus       = 0;
        return;
    }

    if (app->live && tb_session_active(app->debugger)) {
        app->exit_after_close = quit;
        app->close_resume     = false;

        page(app, CLOSE_CONFIRM);
    } else if (quit) {
        app->quit = true;
    } else {
        if (app->live)
            app->previewed = false;

        app->live = false;
        page(app, LAUNCHER);
    }
}


// input operation and initial numeric value have different roles.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static void stack_input(App_t *app, int operation, uint64_t initial)
{
    app->stack_input = operation;
    page(app, STACK_INPUT);
    if (operation == 2) {
        (void)swprintf(app->input, FIELD_SIZE, L"%llu", (unsigned long long)initial);
    } else {
        (void)swprintf(app->input, FIELD_SIZE, L"0x%llx", (unsigned long long)initial);
    }

    app->cursor = wcslen(app->input);
}


static void stack_activate(App_t *app, Control_t control)
{
    if (!app->live)
        return;

    TbStack_t *stack = tb_session_stack(app->debugger);
    if (app->page == WORKSPACE)
        app->stack_pane = control.pane;

    int                  id = app->stack_pane;
    const TbStackView_t *v  = tb_stack_view(stack, id);

    if (!v)
        return;

    bool          okay   = true;
    StackAction_e action = (StackAction_e)control.value;

    switch (action) {
    case ST_OPEN:
        app->stack_page = 0;
        page(app, STACK_MENU);
        return;
    case ST_READ:
        okay = tb_stack_read(stack, id);
        break;
    case ST_FOLLOW:
        okay = tb_stack_follow(stack, id);
        app->demo.panes[id].scroll[TB_STACK] = app->demo.panes[id].row[TB_STACK] = 0;
        break;
    case ST_NAVIGATE:
        stack_input(app, 1, v->start);
        return;
    case ST_GROUP:
        okay = tb_stack_group(stack, id, v->grouping == 8 ? 1 : v->grouping * 2);
        break;
    case ST_SIZE:
        stack_input(app, 2, v->size);
        return;
    case ST_DETAILS:
        app->stack_offset = 0;
        page(app, STACK_DETAILS);
        return;
    case ST_FRAME:
        okay = tb_stack_frame_point(stack, id);
        break;
    case ST_NAMES:
        okay = tb_stack_names(stack, id);
        if (okay) {
            app->stack_page = 0;
            page(app, STACK_NAMES_PAGE);
            return;
        }

        break;
    case ST_NAME_PICK:
        okay = tb_stack_variable_point(stack, id, (size_t)control.pane);
        if (okay) {
            app->stack_page = 0;
            page(app, STACK_MENU);
            return;
        }

        break;
    case ST_BOUNDS: {
        const TbStackDeclaration_t *d = tb_stack_declaration(stack, id);
        app->stack_low                  = d ? d->low : 0;
        app->stack_high                 = d ? d->high : 0;
        app->stack_upward               = d && d->upward;
        app->stack_declaration_lifetime = v->lifetime;

        page(app, STACK_BOUNDS);
        return;
    }
    case ST_LOW:
        stack_input(app, 3, app->stack_low);
        return;
    case ST_HIGH:
        stack_input(app, 4, app->stack_high);
        return;
    case ST_DIRECTION:
        app->stack_upward = !app->stack_upward;
        return;
    case ST_DECLARE:
        okay = app->stack_declaration_lifetime == v->lifetime &&
               tb_stack_declare(stack, id, app->stack_low, app->stack_high, app->stack_upward);
        if (okay) {
            app->stack_offset = 0;
            page(app, STACK_DETAILS);
        }

        break;
    case ST_UNDECLARE:
        tb_stack_undeclare(stack, id);
        break;
    case ST_CACHE_PREV:
    case ST_CACHE_NEXT:
        okay = tb_stack_cached(stack, id, action == ST_CACHE_PREV ? -1 : 1);
        break;
    case ST_CANCEL:
        tb_stack_cancel(stack, id);
        break;
    case ST_POINTS:
        app->stack_page = 0;
        page(app, STACK_POINTS_PAGE);
        return;
    case ST_POINT_REMOVE:
        okay = tb_stack_remove_point(stack, id, (size_t)control.pane);
        break;
    case ST_PERMISSIONS:
        app->memory_return_workspace = app->page == WORKSPACE || app->page == ROW_MENU;
        app->memory_pane = tb_memory_stack_client(id);
        app->memory_range_page = 0;
        page(app, MEMORY_RANGES);
        return;
    case ST_PREV_WINDOW:
    case ST_NEXT_WINDOW:
        okay = tb_stack_page(stack, id, action == ST_PREV_WINDOW ? -1 : 1);
        break;
    case ST_GUARD:
        app->stack_offset = 0;
        page(app, STACK_GUARD_PAGE);
        return;
    case ST_GUARD_CONFIRM:
        okay = tb_stack_disable_calls(stack, id);
        page(app, STACK_MENU);
        break;
    case ST_PREVIOUS_PAGE:
    case ST_NEXT_PAGE:
        if (app->page == STACK_DETAILS || app->page == STACK_GUARD_PAGE) {
            app->stack_offset += (action == ST_NEXT_PAGE ? 1 : -1) * (menu_card(app, 100, 24).h - 6);
            if (app->stack_offset < 0)
                app->stack_offset = 0;
        } else {
            app->stack_page += action == ST_NEXT_PAGE ? 1 : -1;
            if (app->stack_page < 0)
                app->stack_page = 0;
        }
        return;
    }

    status(app, okay ? *v->message ? v->message : "Stack request queued; no automatic repeat."
        : *v->annotation_error ? v->annotation_error
        : *v->message
        ? v->message
        : "Stack action unavailable; use fresh stopped context and literal bounds/settings.");
}


static void activate(App_t *app, Control_t control)
{
    if (control.kind != STACK_ACTION)
        app->popup.stack_feedback = false;

    /* Only pane-local controls interpret pane as a workspace array index.
     * Other controls reuse it for action indices and must retain that meaning. */
    if (app->page == WORKSPACE && app->menu < 0) {
        app->popup.trigger = control;
        app->popup.content = app->content_pane;
    }

    switch (control.kind) {
    case TAB:
    case MENU:
    case BODY:
    case SHOW_VIEW:
    case SCROLLBAR:
    case HSCROLLBAR:
    case PANE_ACTION:
    case MEMORY_FIELD:
    case COMMAND_FIELD:
    case COMMAND_SEND:
    case VARIABLE_OPEN:
    case VARIABLE_ACTION:
    case REGISTER_EDIT_ACTION:
    case MEMORY_ACTION:
    case STACK_ACTION:
    case FRAME_DETAILS:
    case CONTEXT_PAGE:
    case BREAK_OPEN:
    case BREAK_ACTION:
    case CODE_ACTIONS:
    case CODE_ACTION:
    case CODE_PAGE:
    case CODE_FILE_PICK:
    case CODE_SOURCE_TAB:
    case CODE_SOURCE_CYCLE:
    case CODE_SOURCE_CLOSE:
        if (control.pane < 0 || control.pane >= TB_MAX_PANES)
            return;
        break;
    default:
        break;
    }

    if (app->frame_display.active && control.kind != TOOL && control.pane >= 0 &&
        control.pane < TB_MAX_PANES && app->frame_display.panes[control.pane] &&
        tb_rect_contains(app->frame_display.rectangles[control.pane], control.rect.x, control.rect.y)) {
        return;
    }

    if (app->frame_display.active && control.kind == TOOL && control.value == 5)
        return;

    const char *unavailable = action_unavailable(app, control);
    if (unavailable) {
        status(app, unavailable);
        return;
    }

    switch (control.kind) {
    case INTERACTION:
        interaction(app, control);
        break;
    case TRANSFER_ACTION:
        transfer_action(app, control);
        break;
    case MENU_NOTE:
        break;
    case DETAILS_ACTION:
        if (!control.value) {
            row_details(app, control.pane);
        } else {
            app->details.offset += control.value * (menu_card(app, 100, LINES - 4).h - 5);
            if (app->details.offset < 0)
                app->details.offset = 0;
        }
        break;
    case RAM_ACTION:
        if (control.value == 0) {
            if (!tb_session_ram_review(app->debugger, &app->ram_review)) {
                status(app,
                       "Stop a ready little-endian 32-bit ARM remote target before reviewing SRAM evidence.");
                break;
            }

            app->ram_offset = 0;
            page(app, RAM_REVIEW);
        } else if (control.value == 3) {
            tb_session_ram_revoke(app->debugger);
            page(app, SETUP_MENU);
            status(app, "RAM evidence and dependent permissions revoked; write quarantine unchanged.");
        } else if (control.value == 2) {
            bool okay = tb_session_ram_confirm(app->debugger, &app->ram_review);
            page(app, SETUP_MENU);
            status(app, okay ? "SRAM eligibility USER-CONFIRMED; each edit still requires Review/Apply."
                : "Connection or evidence changed; open a new review. No target access.");
        } else {
            app->ram_offset += control.value * (menu_card(app, 100, 21).h - 6);
            if (app->ram_offset < 0)
                app->ram_offset = 0;
        }
        break;
    case SETUP_ACTION:
        if (!control.value)
            (void)restore_peek(app);
        setup_activate(app, control.value, control.pane);
        break;
    case CONFIG_OPEN:
        page(app, CONFIG_MENU);
        break;
    case KEY_ACTION:
        if (control.value == 0) {
            app->vim_draft = app->preferences.vim;
            memcpy(app->key_draft, app->preferences.keys, sizeof(app->key_draft));
            app->key_selected = app->key_scroll = app->key_confirm = app->key_history_count = 0;
            app->key_capture  = -1;

            status(app, "");
            page(app, KEYBINDS);
        } else if (control.value == 1) {
            app->key_selected = app->key_capture = control.pane;
            status(app, "Press a key. Esc cancels capture; Delete clears the binding.");
        } else if (control.value == 2 && app->key_history_count > 0) {
            app->key_capture = -1;
            memcpy(app->key_draft, app->key_history[--app->key_history_count], sizeof(app->key_draft));
            app->vim_draft = app->vim_history[app->key_history_count];
            status(app, "Last change undone. Only Save persists.");
        } else if (control.value == 3 && !keybind_factory(app)) {
            app->key_capture = -1;
            app->key_confirm = 2;
            app->count       = 0;
            app->focus       = 0;
        } else if (control.value == 4 && keybind_dirty(app)) {
            app->key_capture = -1;
            if (tb_preferences_save_input(&app->preferences, app->key_draft, app->vim_draft)) {
                status(app, *app->preferences.error ? app->preferences.error : "Keybinds saved.");
                page_result(app, CONFIG_MENU);
            } else {
                status(app, app->preferences.error);
            }
        } else if (control.value == 5) {
            app->key_confirm = 0;
            keybind_select(app, app->key_selected);
        } else if (control.value == 6 && app->key_confirm) {
            int confirm = app->key_confirm;
            app->key_confirm = 0;
            if (confirm == 2) {
                keybind_remember(app);
                tb_keybind_defaults(app->key_draft);
                app->vim_draft = false;
                status(app, "Defaults restored in draft. Only Save persists.");
                keybind_select(app, app->key_selected);
            } else if (confirm == 3) {
                app->quit = true;
            } else {
                page(app, CONFIG_MENU);
            }
        } else if (control.value == 8) {
            int keys[TB_BIND_COUNT];
            memcpy(keys, app->key_draft, sizeof(keys));
            if (tb_keybind_vim(keys, !app->vim_draft)) {
                keybind_remember(app);
                memcpy(app->key_draft, keys, sizeof(keys));
                app->vim_draft = !app->vim_draft;
                status(app, "Vim-like input changed in draft. Only Save persists.");
            } else {
                status(app, "Vim aliases conflict with custom keys. Clear conflicting assignments first.");
            }
        } else if (control.value == 7) {
            app->key_capture = -1;
            if (keybind_dirty(app)) {
                app->key_confirm = 1;
                app->count       = 0;
                app->focus       = 0;
            } else {
                page(app, CONFIG_MENU);
            }
        }
        break;
    case THEME_ACTION:
        if (control.value == 0) {
            app->theme_draft = app->preferences.palette;
            page(app, THEMES);
        } else if (control.value == 1 || control.value == 2) {
            theme_list_open(app, control.value);
        } else if (control.value == 3) {
            apply_theme(app, app->theme_draft);
            page(app, THEME_PREVIEW);
        } else if (control.value == 4) {
            if (tb_preferences_save(&app->preferences, app->theme_draft)) {
                apply_theme(app, app->preferences.palette);
                status(app, *app->preferences.error ? app->preferences.error : "Theme saved.");
                page_result(app, CONFIG_MENU);
            } else {
                status(app, app->preferences.error);
            }
        }
        break;
    case REVIEW_PAGE:
        app->review_offset += control.value;
        if (app->review_offset < 0)
            app->review_offset = 0;

        break;
    case SCRIPT_OPEN:
        if (!app->catalog)
            app->catalog = malloc(sizeof(*app->catalog));
        if (!app->catalog || !profile_capture(app)) {
            status(app, "Cannot prepare script catalog.");
            break;
        }

        TbProfileWords_t search = app->profile->search;
        char             error[160];
        bool             valid = true;
        for (size_t i = 0; i < search.count && valid; ++i) {
            valid = tb_path_expand(search.values[i], sizeof(search.values[i]),
                                   app->profile->search.values[i], error, sizeof(error));
        }
        if (!valid) {
            status(app, error);
            break;
        }

        tb_openocd_catalog(app->catalog, &search);
        app->script_kind    = control.value;
        app->script_offset  = app->script_selected = 0;
        app->script_refocus = true;

        page(app, SCRIPT_LIST);
        break;
    case SCRIPT_PICK:
        if (app->catalog && control.value >= 0 && (size_t)control.value < app->catalog->count) {
            int selected = 0;
            for (size_t i = 0; i < (size_t)control.value; ++i) {
                if (script_matches(app, &app->catalog->scripts[i]))
                    ++selected;
            }

            app->script_selected = selected;
            if (form_string(&app->forms[1],
                            app->script_kind == 0 ? 1
                                : app->script_kind == 1 ? 2
                                : 3,
                            app->catalog->scripts[control.value].path)) {
                page(app, CONFIGURE);
            } else {
                status(app, "Path exceeds the configuration field limit; use ordered profile scripts.");
            }
        }
        break;
    case SCRIPT_ACTION:
        if (!control.value) {
            (void)mbstowcs(app->input, app->script_filter, FIELD_SIZE);
            page(app, SCRIPT_FILTER);
            app->cursor = wcslen(app->input);
        } else {
            script_move(app, control.value);
        }
        break;
    case PROFILE_OPEN:
    case PROFILE_PICK:
    case PROFILE_ACTION:
    case PROFILE_ITEM:
        profile_activate(app, control);
        break;
    case SYMBOL_ACTION:
        symbol_action(app, control);
        break;
    case CHOOSE_SESSION:
        if (control.value < 0 || control.value >= 3)
            break;
        tb_profile_defaults(app->profile, control.value);
        app->session = control.value;
        page(app, CONFIGURE);
        break;
    case QUIT:
        request_leave(app, true);
        break;
    case SESSION_MENU:
        request_leave(app, false);
        break;
    case SUBMIT:
        if (!app->demo_mode && !prepare_paths(app))
            break;
        if (!app->demo_mode && app->session == 1 && !prepare_server(app))
            break;
        app->review_offset = 0;
        page(app, REVIEW);
        break;
    case PREVIEW:
        app->symbols.offline = false;
        if (!app->demo_mode) {
            app->restore_confirmed = false;
            if (tb_profiles_has_setup(app->profiles, app->profile->name)) {
                if (setup_prepare_restore(app))
                    page(app, SETUP_RESTORE_REVIEW);
            } else if (start_session(app)) {
                page_result(app, WORKSPACE);
            }

            break;
        }
        app->live = false;
        reset_lower(app);
        app->previewed = true;
        status(app, "Preview selected. All values are simulated.");
        page_result(app, WORKSPACE);
        break;
    case BACK:
        if (app->page == CONSOLE_REVIEW || app->page == NATIVE_SOURCE_REVIEW ||
            app->page == NATIVE_BREAK_MENU) {
            page(app, WORKSPACE);
            break;
        }
        if (app->page == SYMBOL_MENU || app->page == SYMBOL_ARTIFACTS || app->page == SYMBOL_DETAILS ||
            app->page == SYMBOL_INPUT) {
            page(app, WORKSPACE);
            break;
        }
        if (app->page == ROW_MENU || app->page == HELP_MENU || app->page == TRANSFER_REVIEW ||
            app->page == ROW_DETAILS) {
            page(app, WORKSPACE);
            break;
        }

        if (app->page == RESET_CONFIRM || app->page == CLOSE_CONFIRM) {
            page(app, WORKSPACE);
            break;
        }

        if (app->page == SCRIPT_LIST || app->page == SCRIPT_FILTER) {
            page(app, app->page == SCRIPT_FILTER ? SCRIPT_LIST : CONFIGURE);
            break;
        }
        if (app->page == STACK_MENU) {
            page(app, WORKSPACE);
            break;
        }

        if (app->page >= STACK_INPUT && app->page <= STACK_GUARD_PAGE) {
            page(app, app->page == STACK_INPUT && app->stack_input >= 3 ? STACK_BOUNDS : STACK_MENU);
            break;
        }

        if (app->page == SETUP_RESTORE_REVIEW) {
            app->restore_confirmed = false;
            page(app, REVIEW);
            break;
        }

        if (app->page == RAM_REVIEW) {
            page(app, SETUP_MENU);
            break;
        }

        if (app->page == SETUP_MENU) {
            page(app, WORKSPACE);
            break;
        }

        if (app->page == SETUP_SAVE || app->page == SETUP_INFO) {
            page(app, SETUP_MENU);
            break;
        }

        if (app->page == IMAGE_REVIEW) {
            page(app, CODE_MENU);
            break;
        }

        if (app->page == MEMORY_RANGES) {
            page(app, app->memory_return_workspace ? WORKSPACE
                : app->memory_pane >= TB_MEMORY_VIEWS ? STACK_MENU : MEMORY_MENU);
            break;
        }

        if (app->page == MEMORY_RANGE) {
            page(app, MEMORY_RANGES);
            break;
        }

        if (app->page == MEMORY_CONSENT || app->page == MEMORY_RANGE_INPUT || app->page == MMIO_SETUP) {
            page(app, MEMORY_RANGE);
            break;
        }

        if (app->page == KEYBINDS) {
            activate(app, (Control_t) {
                .kind  = KEY_ACTION,
                .value = app->key_confirm ? 5 : 7
            });
            break;
        }

        if (app->page == THEME_PREVIEW) {
            apply_theme(app, app->preferences.palette);
            page(app, THEMES);
            break;
        }

        if (app->page == THEMES) {
            apply_theme(app, app->preferences.palette);
            page(app, CONFIG_MENU);
            break;
        }

        if (app->page == CONFIG_MENU) {
            page(app, LAUNCHER);
            break;
        }

        if (app->page == PROFILE_LIST) {
            page(app, CONFIG_MENU);
            break;
        }

        if (app->page == PROFILE_OPTIONS || app->page == PROFILE_CONFIRM) {
            if (app->page == PROFILE_CONFIRM && app->profile_replacing)
                memcpy(app->profile->name, app->profile_original_name, sizeof(app->profile->name));

            page(app, app->profile_return);
            break;
        }

        if (app->page == PROFILE_ITEMS) {
            page(app, PROFILE_OPTIONS);
            break;
        }

        if (app->page == PROFILE_TEXT) {
            if (app->profile_text == 6) {
                page(app, PROFILE_OPTIONS);
                break;
            }

            if (app->profile_text == 0)
                memcpy(app->profile->name, app->profile_original_name, sizeof(app->profile->name));

            page(app, app->profile_text == 0 ? app->profile_return : PROFILE_ITEMS);
            break;
        }

        if (app->page == REGISTER_EDIT) {
            tb_registers_edit_cancel(tb_session_registers(app->debugger));
            page(app, WORKSPACE);
            break;
        }

        if (app->page == VARIABLE_EDIT) {
            tb_variables_edit_cancel(tb_session_variables(app->debugger));
            page(app, WORKSPACE);
            break;
        }

        if (app->page == MEMORY_INPUT && app->memory_edit_input) {
            tb_memory_edit_cancel(tb_session_memory(app->debugger));
            app->memory_edit_input = app->memory_edit_confirm = false;
            page(app, MEMORY_MENU);
            break;
        }

        if (app->page == CODE_MENU || app->page == SOURCE_SETTINGS || app->page == BREAK_MENU ||
            app->page == MEMORY_MENU || app->page == VARIABLE_MENU) {
            page(app, WORKSPACE);
            break;
        }

        if (editing_page(app)) {
            page(app, WORKSPACE);
            break;
        }

        page(app, app->page == REVIEW ? CONFIGURE : app->page == LAUNCHER ? WORKSPACE : LAUNCHER);
        break;
    case FIELD: {
        if (editing_page(app))
            break;

        Form_t *form   = &app->forms[app->session];
        bool toggle =
            (app->session < 2 && control.value == 0) || (app->session == 1 && control.value == 8);

        if (toggle) {
            if (control.value == 8) {
                form->start_server = !form->start_server;
            } else {
                form->alternate = !form->alternate;
            }
        } else {
            app->focus  = (app->focus + 1) % app->count;
            app->cursor = 0;
        }

        break;
    }
    case TOOL:
        if (app->symbols.offline) {
            status(app, "Offline metadata has no live execution or breakpoint actions.");
            break;
        }
        if (app->live) {
            if (control.value != TB_PAUSE && tb_setup_restore_active(app->restoration)) {
                status(app, "Wait for active setup restoration; Pause and close remain available.");
                break;
            }

            if (control.value == TB_RESET && tb_session_capabilities(app->debugger)->openocd) {
                page(app, RESET_CONFIRM);
                break;
            }

            if (control.value == TB_BREAKPOINT) {
                if (app->page == ROW_MENU && control.pane >= 0)
                    select_pane(app, control.pane);
                (void)toggle_breakpoint(app);
                break;
            }

            bool okay = control.value == TB_CONTINUE ? tb_session_continue(app->debugger)
                : control.value == TB_PAUSE ? (tb_session_capabilities(app->debugger)->openocd
                            ? tb_session_halt(app->debugger)
                            : tb_session_pause(app->debugger))
                : control.value >= TB_NEXT && control.value <= TB_FINISH
                ? tb_session_step(app->debugger,
                                              control.value == TB_NEXT ? TB_STEP_OVER
                                                  : control.value == TB_STEP ? TB_STEP_INTO
                                                  : TB_STEP_OUT,
                                              app->instruction_mode)
                : false;

            status(app, okay ? "GDB operation queued."
                : control.value >= TB_NEXT
                ? control.value <= TB_FINISH ? tb_session_message(app->debugger)
                                : "Reset remains unavailable in this milestone."
                : "GDB operation pending or unavailable in the current state.");
            break;
        }
        if (control.value == TB_RESET) {
            page(app, RESET_CONFIRM);
        } else {
            tb_demo_action(&app->demo, (TbDemoAction_e)control.value);
            status(app, app->demo.logs[app->demo.log_count - 1]);
        }

        break;
    case TAB:
        select_pane(app, control.pane);
        app->demo.panes[control.pane].active = control.value;
        code_focus(app, control.pane);
        app->menu = -1;
        /* Keep the activated tab's identity while rendering promotes it. */
        for (int i = 0; i < app->count; ++i) {
            if (app->controls[i].kind == TAB && app->controls[i].pane == control.pane &&
                app->controls[i].value == control.value) {
                app->focus = i;
                break;
            }
        }

        break;
    case MENU:
        app->popup.base = WORKSPACE;
        app->popup.list = false;
        select_pane(app, control.pane);
        app->menu         = app->menu == control.pane ? -1 : control.pane;
        app->menu_focus   = app->menu >= 0;
        app->menu_actions = false;
        break;
    case BODY:
        if (app->live &&
            app->demo.panes[control.pane].tabs[app->demo.panes[control.pane].active] == TB_STACK) {
            tb_stack_manual(tb_session_stack(app->debugger), control.pane);
        }
        app->demo.pane = control.pane;
        code_focus(app, control.pane);
        select_context_row(app, control.pane);
        break;
    case KEY_SCROLLBAR:
    case SCRIPT_SCROLLBAR:
    case THEME_PICK:
    case THEME_SCROLLBAR:
    case POPUP_SCROLLBAR:
        break;
    case SCROLLBAR:
    case HSCROLLBAR:
        app->demo.pane = control.pane;
        break;
    case SHOW_VIEW:
        app->demo.pane = control.pane;
        if (!tb_demo_toggle_view(&app->demo, (TbView_e)control.value)) {
            status(app, "Each pane needs at least one tab.");
            break;
        }

        status(app, tb_demo_has_view(&app->demo.panes[control.pane], (TbView_e)control.value)
            ? "View added to this pane."
            : "View removed from this pane.");
        code_focus(app, control.pane);
        app->menu  = -1;
        app->focus = 0;
        break;
    case FOCUS_PANE:
        select_pane(app, control.value);
        if (tb_layout_root(&app->layout, control.value) >= 3)
            app->content_pane = control.value;

        app->menu = -1;
        break;
    case LOWER_TOGGLE:
        toggle_lower(app, control.value);
        break;
    case NEXT_PANE:
        cycle_pane(app, 1);
        break;
    case PREVIOUS_PANE:
        cycle_pane(app, -1);
        break;
    case MENU_SECTION:
        app->menu_actions = !app->menu_actions;
        app->menu_focus = true;
        break;
    case PANE_ACTION:
        pane_action(app, control.value, control.pane);
        break;
    case MEMORY_FIELD:
    case COMMAND_FIELD:
        break;
    case VARIABLE_OPEN:
        app->variable_pane = control.pane;
        page(app, VARIABLE_MENU);
        break;
    case DATA_WATCH_OPTION:
        if (control.value == 0) {
            app->watch_mode = (TbWatchMode_e)((app->watch_mode + 1) % TB_WATCH_MODES);
        } else if (app->watch_address) {
            app->watch_width = app->watch_width == 8 ? 1 : app->watch_width * 2;
        }
        break;
    case VARIABLE_ACTION: {
        if (app->page != VARIABLE_EDIT)
            app->variable_pane = control.pane;
        if (app->page == VARIABLE_EDIT) {
            TbVariables_t *v = tb_session_variables(app->debugger);
            if (control.value == 9) {
                tb_variables_edit_cancel(v);
                page(app, WORKSPACE);
            } else if (control.value == 8) {
                char input[FIELD_SIZE * 4];
                if (!field_utf8(app->input, input, sizeof(input))) {
                    status(app, "Invalid text encoding.");
                } else if (!app->variable_edit_confirm &&
                           tb_variables_edit_state(v) == TB_VARIABLE_EDIT_READY) {
                    app->variable_edit_confirm = true;
                } else if (!app->variable_edit_confirm) {
                    status(app, *tb_variables_edit_error(v)
                        ? tb_variables_edit_error(v)
                        : "Edit proof is still pending; review remains unavailable.");
                } else if (tb_variables_edit_apply(v, input)) {
                    status(app,
                           "Variable write requested; Verify explicitly to establish the current value.");
                    page_result(app, WORKSPACE);
                } else {
                    status(app, tb_variables_edit_error(v));
                }
            }

            break;
        }

        TbDemoPane_t     *pane = &app->demo.panes[control.pane];
        TbView_e          view = pane->tabs[pane->active];
        TbVariableView_e  kind = view == TB_LOCALS ? TB_VARIABLE_LOCALS : TB_VARIABLE_WATCHES;
        TbVariables_t    *v    = tb_session_variables(app->debugger);
        size_t            row  = (size_t)pane->row[view];

        if (control.value == 11) {
            bool reconciled = tb_variables_edit_reconcile(v);
            status(
                app,
                reconciled
                    ? "Write reconciled; review a new edit."
                    : "Read the original value in its original stopped thread/frame first; otherwise "
                    "reconnect.");
            break;
        }

        if (control.value == 10) {
            const TbVariable_t *selected = tb_variables_row(v, kind, row);
            if (!selected || !tb_variables_edit_begin(v, kind, row)) {
                status(app, tb_variables_edit_error(v));
            } else {
                size_t length = mbstowcs(app->input,
                    selected->native ? "" : tb_variables_edit_old_value(v), FIELD_SIZE - 1);
                if (length == (size_t)-1)
                    length = 0;

                app->input[length]         = L'\0';
                app->cursor                = length;
                app->variable_edit_confirm = false;

                page(app, VARIABLE_EDIT);
            }

            break;
        }

        if (control.value == 7) {
            const TbVariable_t *selected = tb_variables_row(v, kind, row);
            /* Backend child display names are not trustworthy C paths. */
            data_watch_open(app, selected && !selected->depth ? selected->name : "", false, 1);
            break;
        }

        if (control.value == 5) {
            app->input[0] = 0;
            page(app, WATCH_INPUT);
            break;
        }

        bool okay = control.value == 0 ? tb_variables_read(v, kind, row)
            : control.value == 1 ? tb_variables_toggle(v, kind, row)
            : control.value == 2 ? tb_variables_format(v, kind, row)
            : control.value == 3 || control.value == 4
            ? tb_variables_page(v, kind, row, control.value == 3 ? -1 : 1)
            : view == TB_LOCALS ? tb_variables_names(v)
            : tb_variables_remove(v, row);

        status(
            app,
            okay
                ? "Explicit variable operation requested; unknown storage is not automatically refreshed."
                : "Select a fresh stopped row, or wait for the current request. Read before "
                "expanding/formatting; paging needs children.");
        if (okay)
            page_result(app, WORKSPACE);

        break;
    }
    case MEMORY_ACTION: {
        TbMemory_t           *m    = tb_session_memory(app->debugger);
        int                   id   = control.pane;
        const TbMemoryView_t *v    = tb_memory_view(m, id);
        bool                  okay = true;

        app->memory_pane = id;
        if (control.value == 11) {
            bool reconciled = tb_memory_edit_reconcile(m);
            status(app, reconciled ? "Write reconciled; review a new edit." : tb_memory_edit_error(m));
            break;
        }

        if (control.value == 9) {
            size_t row = (size_t)app->demo.panes[id].row[TB_MEMORY];
            if (v->mmio || !v->ready || tb_memory_stale(m, id) ||
                row >= (v->data_size + TB_MEMORY_ROW - 1) / TB_MEMORY_ROW ||
                row > (UINT64_MAX - v->address) / TB_MEMORY_ROW) {
                status(
                    app,
                    "Select a fresh stopped ordinary-RAM row first; MMIO and unavailable bytes cannot be "
                    "edited.");
                break;
            }

            unsigned bytes = (unsigned)(v->data_size - row * TB_MEMORY_ROW);
            if (bytes > TB_MEMORY_ROW)
                bytes = TB_MEMORY_ROW;

            uint64_t address = v->address + (uint64_t)row * TB_MEMORY_ROW;
            if (!tb_memory_edit_begin(m, id, address, bytes)) {
                status(app, tb_memory_edit_error(m));
                break;
            }

            size_t length = mbstowcs(app->input, tb_memory_edit_old(m), FIELD_SIZE - 1);
            if (length == (size_t)-1)
                length = 0;

            app->input[length]         = L'\0';
            app->cursor                = length;
            app->memory_edit_input     = true;
            app->memory_edit_confirm   = false;
            app->memory_input_error[0] = 0;

            page(app, MEMORY_INPUT);
            break;
        }

        if (control.value == 8) {
            app->memory_return_workspace = app->page == WORKSPACE || app->page == ROW_MENU;
            app->memory_range_page = 0;
            page(app, MEMORY_RANGES);
            break;
        }

        if (control.value == 7) {
            size_t row = (size_t)app->demo.panes[id].row[TB_MEMORY];
            if (v->mmio) {
                uint64_t unit;
                if (!tb_memory_unit_address(m, id, row, &unit)) {
                    status(app, "Select a declared MMIO unit first.");
                    break;
                }

                char address[32];
                (void)snprintf(address, sizeof(address), "0x%llx", (unsigned long long)unit);
                data_watch_open(app, address, true, v->unit_width / 8);
                break;
            }

            if (!v->ready || tb_memory_stale(m, id) || row >= (v->data_size + 15) / 16 ||
                row > (UINT64_MAX - v->address) / 16) {
                status(app, "Read a current Memory range and select a row first.");
                break;
            }

            char address[32];
            (void)snprintf(address, sizeof(address), "0x%llx",
                           (unsigned long long)v->address + (unsigned long long)row * 16ULL);
            data_watch_open(app, address, true, v->grouping);
            break;
        }

        if (control.value == 0) {
            if (app->page == MEMORY_MENU) {
                page(app, WORKSPACE);
                status(app, "Edit the inline Address field, then Enter or Go.");
                break;
            }

            char expression[FIELD_SIZE * 4];
            TbMemoryDraft_t draft;
            bool native = !app->memory_input[id][0] && tb_memory_draft(m, id, &draft) &&
                          draft.kind == TB_MEMORY_DRAFT_NATIVE;
            okay = native ? tb_memory_go(m, id)
                : field_utf8(app->memory_input[id], expression, sizeof(expression)) &&
                  tb_memory_address(m, id, expression);
            if (okay)
                app->demo.panes[id].scroll[TB_MEMORY] = app->demo.panes[id].row[TB_MEMORY] = 0;

            status(app,
                   okay ? v->mmio
                       ? "MMIO address selected; no hardware access. Read unit explicitly to "
                                   "sample."
                       : "Memory read requested."
                       : v->mmio ? v->register_error
                       : v->error);
            break;
        }

        if (control.value == 6) {
            page(app, MEMORY_MENU);
            break;
        }

        if (v->mmio && (control.value == 1 || control.value == 10)) {
            uint64_t           address;
            TbMemoryRegister_t sample;
            size_t             row = (size_t)app->demo.panes[id].row[TB_MEMORY];

            if (!tb_memory_unit_address(m, id, row, &address)) {
                status(app, "Select a declared MMIO unit first.");
                break;
            }

            if (control.value == 1 && !tb_memory_register_sample(m, id, address, v->unit_width, &sample)) {
                status(app,
                       "This unit has no cached sample. Use Read unit for its first explicit hardware read.");
                break;
            }

            okay = tb_memory_read_register(m, id, address, v->unit_width);
            if (okay)
                page(app, WORKSPACE);

            status(
                app,
                okay ? "One explicit-width unit read requested; backend-internal physical attempts may vary."
                    : v->register_error);
            break;
        }

        if (v->mmio && control.value == 2) {
            tb_memory_bytes(m, id);

            size_t n = mbstowcs(app->memory_input[id], v->expression, FIELD_SIZE - 1);
            if (n == (size_t)-1)
                n = 0;

            app->memory_input[id][n]              = 0;
            app->memory_cursor[id]                = n;
            app->demo.panes[id].scroll[TB_MEMORY] = app->demo.panes[id].row[TB_MEMORY] = 0;

            page(app, WORKSPACE);
            status(app, "Byte-memory presentation restored; no read performed.");
            break;
        }

        if (control.value == 1) {
            okay = tb_memory_refresh(m, id);
        } else if (control.value == 2) {
            okay = tb_memory_group(m, id, v->grouping == 8 ? 1 : v->grouping * 2);
        } else if (control.value == 3) {
            app->memory_length_input   = true;
            app->memory_input_error[0] = 0;

            (void)swprintf(app->input, FIELD_SIZE, L"%u", v->length);
            page(app, MEMORY_INPUT);
            app->cursor = wcslen(app->input);
            break;
        } else {
            okay = tb_memory_page(m, id, control.value == 4 ? -1 : 1);
        }

        if (okay && control.value != 3) {
            if (control.value != 1 && control.value != 2)
                app->demo.panes[id].scroll[TB_MEMORY] = app->demo.panes[id].row[TB_MEMORY] = 0;

            page(app, WORKSPACE);
        }

        status(app, okay ? (v->mmio ? "MMIO units navigated; no hardware access."
            : control.value == 2 ? "Memory grouping changed; no target read."
            : control.value == 3 ? "Range changed; use Read or Refresh to fetch bytes."
            : "Memory read requested.")
            : *v->error ? v->error
            : "Choose an address and stop the target before reading.");
        break;
    }
    case MEMORY_RANGE_PICK:
        app->memory_range = (unsigned)control.value;
        page(app, MEMORY_RANGE);
        break;
    case MEMORY_RANGE_ACTION: {
        TbMemory_t    *m      = tb_session_memory(app->debugger);
        int            id     = app->memory_pane;
        RangeAction_e  action = (RangeAction_e)control.value;

        if (action == RANGE_PREVIOUS || action == RANGE_NEXT) {
            app->memory_range_page += action == RANGE_NEXT ? 1 : -1;
            break;
        }

        if (action == RANGE_ADD) {
            unsigned slot = 0;
            while (slot < TB_MEMORY_RANGES && tb_memory_range(m, id, slot)->used)
                ++slot;

            if (slot == TB_MEMORY_RANGES) {
                status(app, "All 16 range slots are used; inspect and edit an existing range.");
                break;
            }

            const TbMemoryView_t *v     = tb_memory_view(m, id);
            uint64_t              begin = v->data_size && v->address < UINT64_MAX ? v->address : 0;
            uint64_t              end   = begin < UINT64_MAX - v->length ? begin + v->length : UINT64_MAX;

            if (!tb_memory_range_set(m, id, slot, begin, end, TB_MEMORY_ORDINARY, 0, "")) {
                status(app, "Range bounds are unavailable for this target.");
                break;
            }

            app->memory_range = slot;
            page(app, MEMORY_RANGE);
            status(app, "Draft added without permission or target reads. Review its bounds and policy.");
            break;
        }

        const TbMemoryRange_t *r = tb_memory_range(m, id, app->memory_range);
        if (!r || !r->used)
            break;

        if (action == RANGE_SETUP) {
            if (!tb_session_mmio_review(app->debugger, &app->mmio_review)) {
                status(app, "Stop a ready 32-bit octet-addressed remote target before reviewing MMIO setup.");
                break;
            }

            app->memory_range_review = 0;
            page(app, MMIO_SETUP);
            break;
        }

        if (action == RANGE_SETUP_CONFIRM) {
            bool okay = tb_session_mmio_confirm(app->debugger, &app->mmio_review);
            page(app, MEMORY_RANGE);
            status(
                app,
                okay
                    ? "Setup USER-CONFIRMED; no hardware read. Review and authorize this view's range "
                    "separately."
                    : "Setup changed or session unavailable. Review it again; no read was performed.");
            break;
        }

        if (id >= TB_MEMORY_VIEWS &&
            (action == RANGE_BROWSE || action == RANGE_SETUP || action == RANGE_SETUP_CONFIRM)) {
            status(app, "Stack byte reads cannot sample MMIO; declared MMIO blocks its byte transport.");
            break;
        }

        if (action == RANGE_BROWSE && r->policy == TB_MEMORY_MMIO) {
            uint64_t address = r->begin;
            uint64_t bytes   = r->width / 8;
            uint64_t padding = (bytes - address % bytes) % bytes;

            if (address > UINT64_MAX - padding || address + padding >= r->end ||
                bytes > r->end - (address + padding) ||
                !tb_memory_units(m, id, address + padding, r->width)) {
                status(app, "No aligned width-sized unit fits this declared range.");
                break;
            }

            address += padding;
            (void)swprintf(app->memory_input[id], FIELD_SIZE, L"0x%llx", (unsigned long long)address);
            app->memory_cursor[id]                = wcslen(app->memory_input[id]);
            app->demo.panes[id].scroll[TB_MEMORY] = app->demo.panes[id].row[TB_MEMORY] = 0;

            page(app, WORKSPACE);
            status(
                app,
                "MMIO navigation only. Rows are declared address/width units, not verified hardware "
                "registers.");
            break;
        }

        if (action == RANGE_AUTHORIZE) {
            app->memory_range_review = 0;
            page(app, MEMORY_CONSENT);
            break;
        }

        if (action == RANGE_REVIEW_PREVIOUS || action == RANGE_REVIEW_NEXT) {
            int step = menu_card(app, 100, 17).h - 4;
            app->memory_range_review += action == RANGE_REVIEW_NEXT ? step : -step;
            if (app->memory_range_review < 0)
                app->memory_range_review = 0;

            break;
        }

        if (action == RANGE_CONFIRM || action == RANGE_REVOKE) {
            bool okay = action == RANGE_CONFIRM ? tb_memory_range_authorize(m, id, app->memory_range)
                : tb_memory_range_revoke(m, id, app->memory_range);

            page(app, MEMORY_RANGE);
            status(
                app,
                okay
                    ? action == RANGE_CONFIRM ? "Temporary consent recorded; no hardware read performed."
                        : "Permission revoked; no hardware read performed."
                    : "Permission unavailable: stop, wait for context, check bounds and conflicting grants.");
            break;
        }

        if (action == RANGE_POLICY || action == RANGE_WIDTH) {
            TbMemoryPolicy_e policy = action == RANGE_POLICY
                ? r->policy == TB_MEMORY_MMIO ? TB_MEMORY_ORDINARY : TB_MEMORY_MMIO
                : r->policy;
            unsigned width = policy == TB_MEMORY_ORDINARY ? 0
                : action == RANGE_POLICY ? 32
                : r->width == 8 ? 16
                : r->width == 16 ? 32
                : 8;

            if (action == RANGE_WIDTH && policy == TB_MEMORY_ORDINARY)
                break;

            if (tb_memory_range_set(m, id, app->memory_range, r->begin, r->end, policy, width, r->risks))
                status(app, "Range edited; permission revoked. No target read.");

            break;
        }

        app->memory_range_input = action;
        if (action == RANGE_RISKS) {
            size_t length = strlen(r->risks);
            for (size_t i = 0; i <= length; ++i)
                app->input[i] = (unsigned char)r->risks[i];
        } else {
            (void)swprintf(app->input, FIELD_SIZE, L"0x%llx",
                           (unsigned long long)(action == RANGE_BEGIN ? r->begin : r->end));
        }

        page(app, MEMORY_RANGE_INPUT);
        app->cursor = wcslen(app->input);
        break;
    }
    case STACK_ACTION:
        stack_activate(app, control);
        break;
    case REGISTER_EDIT_ACTION: {
        TbRegisters_t          *r    = tb_session_registers(app->debugger);
        const TbRegisterEdit_t *edit = tb_registers_edit(r);

        if (control.value == 0) {
            app->register_pane = control.pane;
            int row = app->demo.panes[control.pane].row[TB_REGISTERS];
            if (edit->state != TB_REGISTER_EDIT_UNCERTAIN && edit->state != TB_REGISTER_EDIT_PENDING &&
                !(edit->state == TB_REGISTER_EDIT_ACKNOWLEDGED && (!edit->verified || !edit->matches)) &&
                !tb_registers_edit_begin(r, (size_t)row)) {
                status(app, edit->message);
                break;
            }
            app->register_confirm = false;
            app->register_offset  = 0;
            app->input[0]         = L'\0';
            page(app, REGISTER_EDIT);
        } else if (control.value == 1) {
            bool okay;
            if (app->register_confirm) {
                okay = tb_registers_edit_apply(r, edit->new_value);
                if (okay) {
                    app->register_confirm = false;
                    app->register_offset  = 0;
                }
            } else {
                char input[FIELD_SIZE * 4];
                okay = field_utf8(app->input, input, sizeof(input)) && tb_registers_edit_value(r, input);
                if (okay) {
                    app->register_confirm = true;
                    app->register_offset  = 0;
                    app->focus            = 0;
                }
            }
            if (!okay)
                status(app, edit->message);
        } else if (control.value == 2) {
            if (!tb_registers_edit_verify(r)) {
                status(app, "Wait for cleanup, then select the original stopped thread/frame 0 to Verify.");
                break;
            }
            for (size_t i = 0; i < tb_registers_count(r); ++i) {
                const TbRegister_t *row = tb_registers_row(r, i);
                if (row->number == edit->number && strcmp(row->name, edit->name) == 0) {
                    app->demo.panes[app->register_pane].row[TB_REGISTERS]    = (int)i;
                    app->demo.panes[app->register_pane].scroll[TB_REGISTERS] = (int)i;
                    break;
                }
            }
            page(app, WORKSPACE);
            status(app, "Explicit register Refresh requested; compare the observed bits.");
        } else if (control.value == 3) {
            bool okay = tb_registers_edit_reconcile(r);
            status(app, okay ? edit->message
                : "Refresh the original register first; lost completion requires reconnect.");
            if (okay)
                page(app, WORKSPACE);
        } else {
            app->register_offset += control.value == 4 ? app->register_rows : -app->register_rows;
            if (app->register_offset < 0)
                app->register_offset = 0;
            app->focus = 0;
        }
        break;
    }
    case REGISTER_REFRESH:
        tb_registers_refresh(tb_session_registers(app->debugger));
        status(app, "Register refresh requested; reads wait until stopped.");
        break;
    case REGISTER_FORMAT: {
        TbRegisters_t *r = tb_session_registers(app->debugger);
        tb_registers_format(r, (TbRegisterFormat_e)((tb_registers_get_format(r) + 1) % TB_REG_FORMATS));
        status(app, "Register display format changed; target values are not written.");
        break;
    }
    case FRAME_DETAILS: {
        int id = control.pane;
        if (control.value < 0) {
            app->frame_details[id].open        = false;
            app->horizontal[id][TB_CALL_STACK] = app->frame_details[id].list_horizontal;
            break;
        }

        const TbContextSnapshot_t *c   = tb_context_snapshot(tb_session_context(app->debugger));
        int                        row = app->demo.panes[id].row[TB_CALL_STACK];

        if (row < 0 || (size_t)row >= c->frame_count) {
            status(app, "No cached frame metadata available.");
            break;
        }

        app->frame_details[id].frame           = c->frames[row];
        app->frame_details[id].generation      = c->generation;
        app->frame_details[id].stale           = c->stale || !c->ready;
        app->frame_details[id].list_horizontal = app->horizontal[id][TB_CALL_STACK];

        (void)snprintf(app->frame_details[id].thread, sizeof(app->frame_details[id].thread), "%s",
                       c->selected_thread);
        app->frame_details[id].offset      = 0;
        app->frame_details[id].open        = true;
        app->horizontal[id][TB_CALL_STACK] = 0;
        app->content_pane                  = id;

        status(app, "Cached frame details; no debugger selection or query.");
        break;
    }
    case CONTEXT_REFRESH:
        tb_context_refresh(tb_session_context(app->debugger));
        status(app, "Context refresh requested; reads wait until stopped.");
        break;
    case CONTEXT_ARGUMENTS:
        status(app, tb_context_read_arguments(tb_session_context(app->debugger))
            ? "Reading selected frame arguments on request."
            : "Select a fresh, stopped frame before reading arguments.");
        break;
    case CONTEXT_PAGE:
        status(app, tb_context_page(tb_session_context(app->debugger), control.value)
            ? "Loading stack page."
            : "No further stack page available; wait for stopped context.");
        if (control.value > 0 && tb_context_snapshot(tb_session_context(app->debugger))->first_frame >
                                     TB_CONTEXT_MAX_LEVEL - TB_CONTEXT_FRAMES) {
            status(app, "Stack display is limited to 4096 frames; use Console for deeper inspection.");
        }

        app->demo.panes[control.pane].scroll[TB_CALL_STACK] = 0;
        app->demo.panes[control.pane].row[TB_CALL_STACK]    = 0;
        break;
    case DIVIDER:
        app->resizing = true;
        app->resize_divider = control.value;
        app->resize_node    = app->layout.dividers[control.value].node;
        break;
    case CANCEL_RESET:
        page(app, WORKSPACE);
        break;
    case NATIVE_SOURCE_ACTION:
        if (!control.value) {
            page(app, WORKSPACE);
        } else if (native_source_action(app, app->native_source.pane, app->native_source.run_to,
                app->native_source.proposed)) {
            page_result(app, WORKSPACE);
        }
        break;
    case NATIVE_BREAK_ACTION: {
        TbBreakpoints_t *breaks = tb_session_breakpoints(app->debugger);
        TbNativeBreakView_t view;
        if (!control.value) {
            app->native_break_page = 0;
            page(app, NATIVE_BREAK_MENU);
        } else if (control.value == 1) {
            if (control.pane >= 0 && tb_break_native_view(breaks, (size_t)control.pane, &view)) {
                app->native_break_selected = view.identity;
                status(app, view.reason);
            }
        } else if (control.value == -1) {
            if (app->native_break_page >= 6)
                app->native_break_page -= 6;
        } else if (control.value == 5) {
            if (app->native_break_page + 6 < tb_break_native_count(breaks))
                app->native_break_page += 6;
        } else {
            bool okay = false;
            if (control.value == 4)
                okay = tb_break_native_reconcile(breaks);
            else {
                bool selected = false;
                for (size_t i = 0; i < tb_break_native_count(breaks); ++i) {
                    if (tb_break_native_view(breaks, i, &view) &&
                        view.identity == app->native_break_selected) {
                        selected = true;
                        break;
                    }
                }
                if (selected && control.value == 6) {
                    (void)snprintf(app->details.text, sizeof(app->details.text),
                        "Native set %llu; member %llu\nContext %llu; content %llu\n"
                        "Physical record kind %d; section %llu; unit offset %llu; record offset %llu\n"
                        "Runtime point 0x%llx; backend installation %s\n"
                        "Ignore count %u per location; %s; %s\nState %d: %s\n"
                        "Retirement preserves exact intent. Reopening a pathname never retargets it.",
                        (unsigned long long)view.set, (unsigned long long)view.identity,
                        (unsigned long long)view.context, (unsigned long long)view.record.content_id,
                        view.record.kind, (unsigned long long)view.record.section_index,
                        (unsigned long long)view.record.unit_offset,
                        (unsigned long long)view.record.record_offset,
                        (unsigned long long)view.address, *view.backend ? view.backend : "none",
                        view.ignore, view.hardware ? "hardware required" : "software",
                        view.run_to ? "run-to" : "persistent",
                        view.state, view.reason);
                    app->details.offset = 0;
                    page(app, ROW_DETAILS);
                    break;
                }
                if (selected)
                    okay = control.value == 2 ? tb_break_native_retire(breaks, view.set)
                        : tb_break_native_forget(breaks, view.set);
            }
            status(app, okay ? "Native intent updated; inspect per-member status."
                : "Native operation unavailable: stop explicitly or resolve ownership; no automatic retry.");
        }
        break;
    }
    case CONSOLE_REVIEW_ACTION: {
        TbGdbConsoleView_t review = tb_session_console_view(app->debugger);
        if (!control.value) {
            page(app, WORKSPACE);
        } else if (control.value == -1) {
            if (app->console_review_locations) {
                if (app->console_review_location)
                    --app->console_review_location;
            } else if (app->console_review_offset >= 32) {
                app->console_review_offset -= 32;
            }
        } else if (control.value == 1) {
            if (app->console_review_locations) {
                if (app->console_review_location + 1 < console_locations(app, 0, NULL))
                    ++app->console_review_location;
            } else if (review.command && app->console_review_offset + 32 < strlen(review.command)) {
                app->console_review_offset += 32;
            }
        } else if (control.value == 2) {
            if (tb_session_console_review(app->debugger, review.command))
                app->console_review_offset = 0;
        } else if (control.value == 4) {
            app->console_review_locations = !app->console_review_locations;
            app->console_review_location = 0;
        } else if (control.value == 3) {
            bool okay = tb_session_console_approve(app->debugger, review.identity);
            TbGdbConsoleView_t current = tb_session_console_view(app->debugger);
            if (okay && current.state == TB_GDB_CONSOLE_NONE) {
                int id = app->console_review_pane;
                app->command_input[id][0] = 0;
                app->command_cursor[id] = 0;
                page(app, WORKSPACE);
                status(app, "GDB command queued; guarded native DSO profile disabled for this process.");
            } else {
                app->console_review_pending = okay;
                status(app, okay ? "Retirement pending; command has not been transmitted."
                    : *current.reason ? current.reason : tb_session_message(app->debugger));
            }
        }
        break;
    }
    case COMMAND_SEND: {
        char command[FIELD_SIZE * 4];
        int  id = control.pane;

        if (!field_utf8(app->command_input[id], command, sizeof(command))) {
            status(app, "Invalid text encoding.");
            break;
        }

        TbGdbConsoleView_t review = tb_session_console_view(app->debugger);
        if (review.qualification != TB_GDB_GUARD_DISQUALIFIED) {
            if (tb_session_console_review(app->debugger, command)) {
                app->console_review_pane = id;
                app->console_review_insert = app->field_insert;
                for (int i = 0; i < app->count; ++i) {
                    if (app->controls[i].kind == COMMAND_FIELD && app->controls[i].pane == id) {
                        app->popup.trigger = app->controls[i];
                        break;
                    }
                }
                app->console_review_offset = 0;
                app->console_review_location = 0;
                app->console_review_locations = false;
                app->console_review_pending = false;
                page(app, CONSOLE_REVIEW);
            } else {
                status(app, tb_session_message(app->debugger));
            }
            break;
        }

        bool okay = tb_session_console(app->debugger, command);
        status(app, okay ? "GDB command queued." : tb_session_message(app->debugger));
        if (okay) {
            app->command_input[id][0] = 0;
            app->command_cursor[id]   = 0;
        }

        for (int i = 0; i < app->count; ++i) {
            if (app->controls[i].kind == COMMAND_FIELD && app->controls[i].pane == id) {
                app->focus = i;
                break;
            }
        }

        break;
    }
    case SAVE_OPEN:
        app->input[0] = L'\0';
        page(app, SAVE_INPUT);
        break;
    case BREAK_OPEN:
        app->break_pane = control.pane;
        page(app, BREAK_MENU);
        break;
    case BREAK_ACTION: {
        if (app->page == ROW_MENU || app->page == WORKSPACE)
            app->break_pane = control.pane;
        if (app->break_pane < 0 || app->break_pane >= TB_MAX_PANES)
            return;

        TbBreakpoints_t      *b    = tb_session_breakpoints(app->debugger);
        TbDemoPane_t         *pane = &app->demo.panes[app->break_pane];
        const TbBreakpoint_t *bp   = tb_break_row(b, (size_t)pane->row[TB_BREAKPOINTS]);

        app->break_action = control.value;
        if (control.value == 7) {
            data_watch_open(app, "", false, 1);
            break;
        }

        if (control.value == 5) {
            app->break_hardware = !app->break_hardware;
            page(app, WORKSPACE);
            break;
        }

        if (control.value == 6) {
            tb_break_refresh(b);
            page(app, WORKSPACE);
            break;
        }

        if (control.value != 0 && !bp) {
            status(app, "Select a breakpoint row first.");
            break;
        }

        if (bp)
            (void)snprintf(app->break_id, sizeof(app->break_id), "%s", bp->child ? bp->parent : bp->id);

        if (control.value == 1 || control.value == 2) {
            bool okay = control.value == 1 ? tb_break_enable(b, bp->id, !bp->enabled)
                : tb_break_remove(b, app->break_id);

            status(app, okay ? "Breakpoint change queued." : tb_break_message(b));
            if (okay)
                page_result(app, WORKSPACE);
        } else {
            app->input[0] = L'\0';
            page(app, BREAK_INPUT);
        }

        break;
    }
    case CODE_ACTIONS:
        app->code_pane = control.pane;
        code_focus(app, control.pane);
        page(app, CODE_MENU);
        break;
    case CODE_IMAGE_CONTROL:
        if (control.value) {
            app->image_review_row += control.value * (menu_card(app, 100, 20).h - 4);
            if (app->image_review_row < 0)
                app->image_review_row = 0;
        } else {
            bool okay = tb_code_image_confirm(tb_session_code(app->debugger), &app->image_review);
            status(app,
                   okay
                       ? "ELF/load addresses USER-CONFIRMED; no target read and no memory permission granted."
                       : "Image, target or file identity changed; open a new review. No target read.");
            if (okay)
                page(app, WORKSPACE);
        }
        break;
    case CODE_ACTION: {
        if (control.value == CODE_FULLSCREEN) {
            toggle_source_fullscreen(app, control.pane);
            break;
        }

        TbCode_t *code = tb_session_code(app->debugger);
        app->code_pane   = control.pane;
        app->code_action = (CodeAction_e)control.value;
        if (app->code_action == CODE_CHOOSE_FILE) {
            app->input[0]  = L'\0';
            app->file_page = 0;

            tb_code_request_files(code);
            page(app, CODE_FILES);
        } else if (app->code_action == CODE_SOURCE_SETTINGS) {
            app->file_page = 0;
            page(app, SOURCE_SETTINGS);
        } else if (app->code_action == CODE_STOPPED) {
            source_tab_save(app, control.pane);
            (void)tb_code_tab_select(code, control.pane, 0);
            source_tab_restore(app, control.pane);
            status(app, tb_code_stopped(code) ? "Returning to stopped context; execution unchanged."
                : tb_code_message(code));
            page_result(app, WORKSPACE);
        } else if (app->code_action == CODE_ASSEMBLY_STOP || app->code_action == CODE_FOLLOW_FRAME) {
            bool okay = app->code_action == CODE_ASSEMBLY_STOP ? tb_code_return_stop(code, control.pane)
                : tb_code_follow_frame(code, control.pane);

            status(app,
                   okay ? tb_code_message(code) : "Stop the target and wait for its instruction address.");
            page_result(app, WORKSPACE);
        } else if (app->code_action == CODE_RUN_TO) {
            char                  location[8192];
            const TbBreakpoint_t *existing = NULL;
            TbBreakLocation_t     where;
            bool okay = selected_location(app, location, sizeof(location), &existing, &where) &&
                        tb_session_run_at(app->debugger, where);

            status(app, okay ? "Run to Selected queued; an intervening stop cancels it."
                : "Run to Selected needs a selected code row and fresh stopped context.");
            page_result(app, WORKSPACE);
        } else if (app->code_action == CODE_RAW) {
            tb_code_raw(code, app->code_pane);
            page(app, WORKSPACE);
        } else if (app->code_action == CODE_MIXED) {
            tb_code_mixed(code, control.pane, !tb_code_view(code, control.pane)->mixed);
            page(app, WORKSPACE);
        } else if (app->code_action == CODE_SETTINGS_CLEAR) {
            status(app, tb_code_clear_settings(code) ? "Clearing current GDB source overrides."
                : "Wait for the current source operation.");
        } else {
            app->input[0] = L'\0';
            if (app->code_action == CODE_IMAGE_MAP)
                (void)swprintf(app->input, FIELD_SIZE, L"0x0");

            page(app, CODE_INPUT);
            app->cursor = wcslen(app->input);
        }

        break;
    }
    case CODE_PAGE:
        status(app, tb_code_assembly_page(tb_session_code(app->debugger), control.pane, control.value)
            ? "Loading instruction window; execution unchanged."
            : "No previous window, or wait for stopped code data.");
        app->demo.panes[control.pane].scroll[TB_DISASSEMBLY] = 0;
        break;
    case CODE_FILE_PAGE: {
        size_t total = tb_code_directory_count(tb_session_code(app->debugger)) +
                       tb_code_rule_count(tb_session_code(app->debugger));

        if (app->page == CODE_FILES) {
            char filter[FIELD_SIZE * 4] = {0};
            (void)field_utf8(app->input, filter, sizeof(filter));
            total = 0;
            for (size_t i = 0; i < tb_code_file_count(tb_session_code(app->debugger)); ++i) {
                const TbCodeFile_t *file = tb_code_file(tb_session_code(app->debugger), i);
                if (!*filter || strstr(file->file, filter) || strstr(file->full, filter))
                    ++total;
            }
        }

        if (control.value < 0) {
            if (app->file_page > 0)
                --app->file_page;
        } else if (((size_t)app->file_page + 1) * (size_t)app->file_rows < total) {
            ++app->file_page;
        }

        app->focus = 0;
        break;
    }
    case CODE_FILE_PICK:
        source_tab_save(app, control.pane);
        if (tb_code_open(tb_session_code(app->debugger), control.pane, (size_t)control.value)) {
            source_tab_restore(app, control.pane);
            status(app, tb_code_message(tb_session_code(app->debugger)));
            page_result(app, WORKSPACE);
        } else {
            status(app, tb_code_message(tb_session_code(app->debugger)));
        }

        break;
    case CODE_SOURCE_TAB:
    case CODE_SOURCE_CYCLE: {
        TbCode_t *code    = tb_session_code(app->debugger);
        size_t    count   = tb_code_tab_count(code, control.pane);
        size_t    current = tb_code_tab_active(code, control.pane);
        size_t tab = control.kind == CODE_SOURCE_TAB
            ? (size_t)control.value
            : (current + count + (control.value < 0 ? count - 1 : 1)) % count;

        source_tab_save(app, control.pane);
        if (tb_code_tab_select(code, control.pane, tab)) {
            source_tab_restore(app, control.pane);
            code_focus(app, control.pane);
        }

        break;
    }
    case CODE_SOURCE_CLOSE: {
        TbCode_t *code = tb_session_code(app->debugger);
        size_t    tab  = (size_t)control.value;

        source_tab_save(app, control.pane);
        if (tb_code_tab_close(code, control.pane, tab)) {
            if (tab + 1 < TB_CODE_TABS) {
                memmove(&app->source_tabs[control.pane][tab], &app->source_tabs[control.pane][tab + 1],
                        (TB_CODE_TABS - tab - 1) * sizeof(app->source_tabs[0][0]));
            }

            memset(&app->source_tabs[control.pane][TB_CODE_TABS - 1], 0, sizeof(app->source_tabs[0][0]));
            source_tab_restore(app, control.pane);
        }

        break;
    }
    case INPUT_SUBMIT: {
        if (app->page == SYMBOL_INPUT) {
            char symbol_input[TB_CODE_PATH * 4];
            if (field_utf8(app->input, symbol_input, sizeof(symbol_input)))
                symbol_input_submit(app, symbol_input);
            else
                status(app, "Invalid text encoding.");
            break;
        }
        char input[FIELD_SIZE * 4];
        if (!field_utf8(app->input, input, sizeof(input))) {
            status(app, "Invalid text encoding.");
            break;
        }

        if (app->page == REGISTER_EDIT) {
            activate(app, (Control_t) {
                .kind  = REGISTER_EDIT_ACTION,
                .value = 1,
                .pane  = app->register_pane
            });
            break;
        }

        if (app->page == VARIABLE_EDIT) {
            TbVariables_t *v = tb_session_variables(app->debugger);
            if (app->variable_edit_confirm) {
                activate(app, (Control_t) {
                    .kind  = VARIABLE_ACTION,
                    .value = 8,
                    .pane  = app->variable_pane
                });
            } else if (tb_variables_edit_state(v) != TB_VARIABLE_EDIT_READY) {
                status(app, *tb_variables_edit_error(v)
                    ? tb_variables_edit_error(v)
                    : "Edit proof is still pending; review remains unavailable.");
            } else {
                app->variable_edit_confirm = true;
            }

            break;
        }

        if (app->page == STACK_INPUT) {
            TbStack_t *stack = tb_session_stack(app->debugger);
            bool       okay  = false;

            if (app->stack_input == 1) {
                okay = tb_stack_navigate(stack, app->stack_pane, input);
            } else {
                uint64_t  number = 0;
                char     *end    = NULL;

                errno = 0;
                if (*input && *input != '-' && *input != '+' && *input != ' ' && *input != '\t')
                    number = strtoull(input, &end, 0);

                if (end && !*end && !errno) {
                    if (app->stack_input == 2) {
                        okay = number >= 1 && number <= 1024 &&
                               tb_stack_size(stack, app->stack_pane, (unsigned)number);
                    } else {
                        if (app->stack_input == 3) {
                            app->stack_low = number;
                        } else {
                            app->stack_high = number;
                        }

                        okay = true;
                    }
                }
            }

            if (okay) {
                page(app, app->stack_input >= 3 ? STACK_BOUNDS : STACK_MENU);
                status(app, "Literal setting applied; no bytes read.");
            } else {
                status(app, "Invalid literal, size, target width or SP arithmetic; draft retained.");
            }

            break;
        }

        if (app->page == SCRIPT_FILTER) {
            (void)snprintf(app->script_filter, sizeof(app->script_filter), "%.*s",
                           (int)sizeof(app->script_filter) - 1, input);
            app->script_offset  = app->script_selected = 0;
            app->script_refocus = true;

            page(app, SCRIPT_LIST);
            break;
        }

        if (app->page == PROFILE_TEXT) {
            profile_text_submit(app, input);
            break;
        }

        if (app->page == DATA_WATCH_INPUT) {
            const TbContextSnapshot_t *context = tb_context_snapshot(tb_session_context(app->debugger));
            if (context->stale || context->generation.session != app->watch_context.session ||
                context->generation.stop != app->watch_context.stop ||
                context->generation.context != app->watch_context.context) {
                status(app, "Context changed; cancel and reopen data-watchpoint creation.");
                break;
            }

            TbBreakpoints_t *b = tb_session_breakpoints(app->debugger);
            bool             okay;

            if (app->watch_address) {
                char *end;
                errno = 0;

                unsigned long long address = strtoull(input, &end, 0);
                if (!*input || *input == '-' || *input == '+' || *end || errno) {
                    status(app, "Enter a complete nonnegative numeric address (for example 0x20000000).");
                    break;
                }

                okay = tb_break_watch_address(b, (uint64_t)address, app->watch_width, app->watch_mode);
            } else {
                okay = tb_break_watch(b, input, app->watch_mode);
            }

            status(app, okay ? "Data watchpoint requested; execution waits for hardware verification."
                : tb_break_message(b));
            if (okay)
                page_result(app, WORKSPACE);

            break;
        }

        if (app->page == WATCH_INPUT) {
            TbVariables_t *v    = tb_session_variables(app->debugger);
            bool           okay = tb_variables_watch(v, input);

            status(app, okay ? "Watch added without a memory read. Select Read to inspect it."
                : tb_variables_error(v, TB_VARIABLE_WATCHES));
            if (okay) {
                app->demo.pane = app->variable_pane;
                tb_demo_view(&app->demo, TB_WATCHES);

                TbDemoPane_t *pane = &app->demo.panes[app->variable_pane];
                for (size_t row = 0; row < tb_variables_count(v, TB_VARIABLE_WATCHES); ++row) {
                    const TbVariable_t *value = tb_variables_row(v, TB_VARIABLE_WATCHES, row);
                    if (!value->depth && strcmp(value->name, input) == 0)
                        pane->row[TB_WATCHES] = (int)row;
                }

                int height = app->body_height[app->variable_pane];
                if (height < 1)
                    height = 1;

                pane->scroll[TB_WATCHES] =
                    pane->row[TB_WATCHES] >= height ? pane->row[TB_WATCHES] - height + 1 : 0;
                page_result(app, WORKSPACE);
            }

            break;
        }

        if (app->page == MEMORY_RANGE_INPUT) {
            TbMemory_t            *m = tb_session_memory(app->debugger);
            const TbMemoryRange_t *r = tb_memory_range(m, app->memory_pane, app->memory_range);

            if (!r)
                break;

            uint64_t address = 0;
            bool     symbol  = false;
            bool     risks   = app->memory_range_input == RANGE_RISKS;

            if (!risks && (!tb_code_location(input, &address, &symbol) || symbol)) {
                status(app, "Use a numeric hexadecimal address, 0x...");
                break;
            }

            if (!tb_memory_range_set(m, app->memory_pane, app->memory_range,
                                     app->memory_range_input == RANGE_BEGIN ? address : r->begin,
                                     app->memory_range_input == RANGE_END ? address : r->end, r->policy,
                                     r->width, risks ? input : r->risks)) {
                status(app, "Invalid bounds or side-effect text exceeds 159 bytes; draft unchanged.");
                break;
            }

            page(app, MEMORY_RANGE);
            status(app, "Range edited; permission revoked. No target read.");
            break;
        }

        if (app->page == MEMORY_INPUT) {
            TbMemory_t *m  = tb_session_memory(app->debugger);
            int         id = app->memory_pane;

            if (app->memory_edit_input) {
                if (!app->memory_edit_confirm) {
                    if (tb_memory_edit_state(m) != TB_MEMORY_EDIT_READY) {
                        status(app, tb_memory_edit_error(m));
                        break;
                    }

                    app->memory_edit_confirm = true;
                    status(app, "Review the exact byte edit, then Apply or Cancel.");
                    break;
                }

                bool okay = tb_memory_edit_apply(m, input);
                status(
                    app,
                    okay
                        ? "Memory write requested; completion is pending. Refresh explicitly to verify "
                        "afterward."
                        : tb_memory_edit_error(m));
                if (okay) {
                    app->memory_edit_input = app->memory_edit_confirm = false;
                    page_result(app, WORKSPACE);
                }

                break;
            }

            if (app->memory_length_input) {
                errno = 0;

                char          *end;
                unsigned long  length = strtoul(input, &end, 10);

                if (!*input || *end || errno || length < 1 || length > TB_MEMORY_BYTES) {
                    (void)snprintf(app->memory_input_error, sizeof(app->memory_input_error),
                                   "Enter a byte count from 1 to 1024.");
                    status(app, app->memory_input_error);
                    break;
                }

                (void)tb_memory_length(m, id, (unsigned)length);
                status(app, "Range changed; use Address or Refresh to read it.");
                page_result(app, MEMORY_MENU);
                break;
            }

            bool okay = tb_memory_address(m, id, input);
            (void)snprintf(app->memory_input_error, sizeof(app->memory_input_error), "%s",
                           okay ? "" : tb_memory_view(m, id)->error);
            status(app, okay ? "Memory read requested." : tb_memory_view(m, id)->error);
            if (okay) {
                app->demo.panes[id].scroll[TB_MEMORY] = app->demo.panes[id].row[TB_MEMORY] = 0;
                page_result(app, WORKSPACE);
            }

            break;
        }

        if (app->page == BREAK_INPUT) {
            TbBreakpoints_t *b = tb_session_breakpoints(app->debugger);
            bool okay = app->break_action == 0 ? tb_break_add(b, input, app->break_hardware)
                : app->break_action == 3 ? tb_break_condition(b, app->break_id, input)
                : tb_break_ignore(b, app->break_id, input);

            status(app, okay ? "Breakpoint change queued; GDB validates the request." : tb_break_message(b));
            if (okay)
                page_result(app, WORKSPACE);

            break;
        }

        if (app->page == CODE_FILES) {
            app->file_page = 0;
            break;
        }

        if (app->page == CODE_INPUT) {
            TbCode_t *code = tb_session_code(app->debugger);
            if (app->code_action == CODE_IMAGE_MAP) {
                uint64_t bias;
                bool     symbol;

                if (!tb_code_location(input, &bias, &symbol) || symbol) {
                    status(app, "Use a nonnegative numeric load bias, for example 0x0. No target read.");
                    break;
                }

                if (!tb_code_image_review(code, bias, &app->image_review)) {
                    status(
                        app,
                        "Stop a remote target with a readable configured ELF; unsupported/overflowing "
                        "mappings remain unverified.");
                    break;
                }

                app->image_review_row = 0;
                page(app, IMAGE_REVIEW);
                break;
            }

            TbDemoPane_t *pane = &app->demo.panes[app->code_pane];
            bool          okay = false;

            if (app->code_action == CODE_FIND || app->code_action == CODE_LINE) {
                int row = app->code_action == CODE_FIND
                    ? tb_code_find(code, app->code_pane, input, pane->row[TB_SOURCE] + 1)
                    : -1;

                if (app->code_action == CODE_LINE && *input && strspn(input, "0123456789") == strlen(input)) {
                    errno = 0;

                    unsigned long line = strtoul(input, NULL, 10);
                    if (!errno && line > 0 && line <= tb_code_view(code, app->code_pane)->line_count)
                        row = (int)line - 1;
                }

                okay = row >= 0;
                if (okay) {
                    pane->scroll[TB_SOURCE] = row > 2 ? row - 2 : 0;
                    pane->row[TB_SOURCE]    = row;

                    char found[128];
                    (void)snprintf(found, sizeof(found), "Browsing source line %d; execution unchanged.",
                                   row + 1);
                    status(app, found);
                } else {
                    status(app,
                           "Text/line not found in the loaded source. Use source recovery if unavailable.");
                }
            } else if (app->code_action == CODE_ADDRESS) {
                okay = tb_code_address(code, app->code_pane, input);
                status(app, okay ? "Resolving code location; execution unchanged." : tb_code_message(code));
            } else if (app->code_action == CODE_DIRECTORY_ADD) {
                okay = tb_code_add_directory(code, input);
                status(app, okay ? "Source directory queued." : tb_code_message(code));
            } else if (app->code_action == CODE_RULE_FROM) {
                if (*input) {
                    (void)snprintf(app->rule_from, sizeof(app->rule_from), "%s", input);
                    app->code_action = CODE_RULE_TO;
                    app->input[0]    = L'\0';

                    page(app, CODE_INPUT);
                } else {
                    status(app, "Enter the build prefix first.");
                }

                break;
            } else if (app->code_action == CODE_RULE_TO) {
                okay = tb_code_add_rule(code, app->rule_from, input);
                status(app, okay ? "Source mapping queued." : tb_code_message(code));
            }

            if (okay)
                page_result(app, WORKSPACE);

            break;
        }

        bool okay = tb_session_save_log(app->debugger, input);
        status(app, tb_session_message(app->debugger));
        if (okay)
            page_result(app, WORKSPACE);

        break;
    }
    case CLOSE_ACCEPT:
        setup_native_cancel(app);
        tb_session_disconnect(app->debugger, app->close_resume);
        app->leave_session = true;
        page(app, WORKSPACE);
        break;
    case CLOSE_POLICY:
        app->close_resume = !app->close_resume;
        break;
    case CONFIRM_RESET:
        if (app->live) {
            bool okay = tb_session_reset_halt(app->debugger);
            page(app, WORKSPACE);
            status(app, okay ? "OpenOCD reset/halt queued." : tb_session_message(app->debugger));
            break;
        }
        tb_demo_action(&app->demo, TB_RESET);
        status(app, "DEMO reset confirmed.");
        page_result(app, WORKSPACE);
        break;
    }
}


static bool content_accelerator(App_t *app, wint_t key, bool special)
{
    if (special || key < 33 || key > 126)
        return false;

    for (int i = 0; i < TB_BIND_COUNT; ++i) {
        if (tb_keybind_matches(app->preferences.keys[i], key, false))
            return false;
    }

    int pane = app->content_pane;
    TbView_e view = app->demo.panes[pane].tabs[app->demo.panes[pane].active];
    app->row_pane = pane;
    app->popup.count = 0;
    row_choices(app);
    for (int i = 0; i < app->popup.count; ++i) {
        PopupItem_t item = app->popup.items[i];
        if (!tb_keybind_matches(item.shortcut, key, false))
            continue;

        Control_t control = {
            .kind  = item.kind,
            .value = item.value,
            .pane  = item.pane,
            .rect  = app->panes[pane]
        };
        app->popup.trigger = (Control_t) {
            .kind = BODY,
            .pane = pane,
            .rect = app->panes[pane]
        };
        app->popup.trigger.rect.h = 1;
        app->popup.content = pane;
        activate(app, control);
        if (app->page == WORKSPACE && app->demo.pane == pane &&
            tb_layout_has_pane(&app->layout, pane) &&
            app->demo.panes[pane].tabs[app->demo.panes[pane].active] == view) {
            enter_content(app, pane);
        }
        return true;
    }

    return false;
}


static void popup_dismiss(App_t *app)
{
    app->popup.list = false;
    app->popup.drag = -1;
    if (app->menu >= 0) {
        app->menu = -1;
        app->popup.restore = true;
    } else {
        activate(app, (Control_t) {.kind = BACK});
    }
}


static void popup_choose(App_t *app)
{
    int index = app->popup.selected;
    if (index < 0 || index >= app->popup.count)
        return;

    PopupItem_t item = app->popup.items[index];
    const char *unavailable = action_unavailable(app, (Control_t) {
        .kind  = item.kind,
        .value = item.value,
        .pane  = item.pane
    });
    if (unavailable) {
        status(app, unavailable);
        return;
    }
    if (item.kind == MENU_NOTE)
        return;
    if (item.kind == BACK) {
        popup_dismiss(app);
        return;
    }
    Page_e previous = app->page;
    int menu = app->menu;
    app->popup.list = false;
    activate(app, (Control_t) {
        .kind  = item.kind,
        .value = item.value,
        .pane  = item.pane
    });
    if (app->page == previous && app->menu == menu && item.kind != MENU_SECTION && item.kind != SYMBOL_ACTION)
        page_result(app, WORKSPACE);
    app->popup.stack_feedback = item.kind == STACK_ACTION;
}


static void popup_move(App_t *app, int selected)
{
    int visible = app->popup.rect.h - 3;
    if (selected < 0)
        selected = 0;
    if (selected >= app->popup.count)
        selected = app->popup.count - 1;
    app->popup.selected = selected;
    if (selected < app->popup.offset)
        app->popup.offset = selected;
    if (selected >= app->popup.offset + visible)
        app->popup.offset = selected - visible + 1;
}


static void memory_draft_edited(App_t *app, int pane)
{
    char text[FIELD_SIZE * 4];
    if (!field_utf8(app->memory_input[pane], text, sizeof(text)) || strlen(text) >= 256)
        text[0] = 0;
    (void)tb_memory_draft_expression(tb_session_memory(app->debugger), pane, text);
}


static bool edit_field(App_t *app, Control_t control, wint_t key, bool special)
{
    bool input_page    = editing_page(app);
    bool memory_field  = app->page == WORKSPACE && control.kind == MEMORY_FIELD;
    bool command_field = app->page == WORKSPACE && control.kind == COMMAND_FIELD;

    if (!memory_field && !command_field &&
        (control.kind != FIELD || (app->page != CONFIGURE && !input_page))) {
        return false;
    }

    if (!memory_field && !command_field && !input_page &&
        ((app->session < 2 && control.value == 0) || (app->session == 1 && control.value == 8))) {
        if (key == KEY_LEFT || key == KEY_RIGHT || key == ' ') {
            activate(app, control);
            return true;
        }

        return false;
    }

    wchar_t *value = command_field ? app->command_input[control.pane]
        : memory_field ? app->memory_input[control.pane]
        : input_page ? app->input
        : app->forms[app->session].values[control.value];

    if (memory_field)
        app->cursor = app->memory_cursor[control.pane];

    if (command_field)
        app->cursor = app->command_cursor[control.pane];

    wchar_t previous[FIELD_SIZE];
    if (memory_field)
        wmemcpy(previous, value, FIELD_SIZE);
    size_t length = wcslen(value);
    if (app->cursor > length)
        app->cursor = length;

    TbEditAction_e action;
    bool           editing = true;

    if (special && key == KEY_LEFT) {
        action = TB_EDIT_LEFT;
    } else if (special && key == KEY_RIGHT) {
        action = TB_EDIT_RIGHT;
    } else if ((special && key == KEY_HOME) || (!special && key == 1)) {
        action = TB_EDIT_BEGIN;
    } else if ((special && key == KEY_END) || (!special && key == 5)) {
        action = TB_EDIT_END;
    } else if (special && key == WORD_BACK) {
        action = TB_EDIT_WORD_BACK;
    } else if (special && key == WORD_FORWARD) {
        action = TB_EDIT_WORD_FORWARD;
    } else if ((special && key == KEY_BACKSPACE) || (!special && (key == 127 || key == 8))) {
        action = TB_EDIT_BACKSPACE;
    } else if (special && key == KEY_DC) {
        action = TB_EDIT_DELETE;
    } else if (!special && key == 21) {
        action = TB_EDIT_CLEAR;
    } else if (!special && key == 11) {
        action = TB_EDIT_DELETE_END;
    } else {
        editing = false;
    }

    if (editing) {
        tb_editor_edit(value, &app->cursor, action);
    } else if (!special && iswprint(key) && wcwidth((wchar_t)key) > 0) {
        size_t capacity = app->page == SYMBOL_INPUT ? TB_CODE_PATH : FIELD_SIZE;
        if (length < capacity - 1U) {
            wmemmove(value + app->cursor + 1, value + app->cursor, length - app->cursor + 1);
            value[app->cursor++] = (wchar_t)key;
        } else {
            status(app, "Input field is full.");
        }
    } else {
        return false;
    }

    if (memory_field) {
        app->memory_cursor[control.pane] = app->cursor;
        if (wcscmp(previous, value) != 0) {
            memory_draft_edited(app, control.pane);
        }
    }

    if (command_field)
        app->command_cursor[control.pane] = app->cursor;

    return true;
}


static void scroll_body(App_t *app, Control_t control, int amount)
{
    app->demo.pane = control.pane;

    TbDemoPane_t *pane   = &app->demo.panes[control.pane];
    TbView_e      view   = pane->tabs[pane->active];
    TbScroll_t    scroll = workspace_scroll(app, pane, app->panes[control.pane].h - 3);

    if (app->live && view == TB_DISASSEMBLY && amount) {
        int boundary = app->assembly_boundary[control.pane];
        app->assembly_boundary[control.pane] = 0;
        if (boundary && ((boundary < 0) != (amount < 0)) && !scroll.maximum)
            return;
    }

    if (view == TB_CALL_STACK && app->frame_details[control.pane].open) {
        int next = scroll.offset + amount;
        app->frame_details[control.pane].offset = next < 0 ? 0
            : next > scroll.maximum ? scroll.maximum
            : next;
        return;
    }

    if (app->live && view == TB_STACK) {
        tb_stack_manual(tb_session_stack(app->debugger), control.pane);
        if ((amount < 0 && scroll.offset == 0) || (amount > 0 && scroll.offset == scroll.maximum)) {
            if (tb_stack_page(tb_session_stack(app->debugger), control.pane, amount))
                pane->scroll[view] = amount > 0 ? 0 : scroll.maximum;

            return;
        }
    }

    if (app->live && view == TB_MEMORY &&
        ((amount < 0 && scroll.offset == 0) || (amount > 0 && scroll.offset == scroll.maximum))) {
        if (tb_memory_browse(tb_session_memory(app->debugger), control.pane, amount))
            pane->scroll[view] = amount > 0 ? 0 : scroll.maximum;

        return;
    }

    if (app->live && view == TB_DISASSEMBLY &&
        ((amount < 0 && scroll.offset == 0) || (amount > 0 && scroll.offset == scroll.maximum))) {
        char previous[48];
        {
            const TbCodeView_t *code    = tb_code_view(tb_session_code(app->debugger), control.pane);
            TbCodeRow_t         rows[TB_CODE_ROWS];
            size_t              count   = tb_code_rows(code, rows);
            size_t              visible = (size_t)scroll.offset < count ? rows[scroll.offset].instruction : 0;

            (void)snprintf(previous, sizeof(previous), "%s",
                           code->instruction_count ? code->instructions[visible].address : "");
        }
        if (tb_code_assembly_scroll(tb_session_code(app->debugger), control.pane, amount < 0 ? -1 : 1)) {
            app->assembly_tail[control.pane] = true;
            memcpy(app->assembly_previous[control.pane], previous, sizeof(previous));
            app->assembly_scroll_up[control.pane] = -amount;
            pane->scroll[view]                    = 0;
            return;
        }
        const TbCodeView_t *code = tb_code_view(tb_session_code(app->debugger), control.pane);
        if (tb_session_state(app->debugger) == TB_SESSION_STOPPED &&
            code->instruction_count && !code->stale &&
            tb_code_settled(tb_session_code(app->debugger), control.pane)) {
            app->assembly_boundary[control.pane] = amount < 0 ? -1 : 1;
            app->assembly_boundary_offset[control.pane] = scroll.offset;
            app->assembly_boundary_maximum[control.pane] = scroll.maximum;
        }
    }

    int offset = scroll.offset + amount;
    pane->scroll[view] = offset < 0 ? 0 : offset > scroll.maximum ? scroll.maximum : offset;
    if (app->live)
        app->follow_log[control.pane] = pane->scroll[view] == scroll.maximum;
}


static void mouse_event(App_t *app, MEVENT event)
{
    if (app->page == ROW_DETAILS && (event.bstate & (BUTTON4_PRESSED | BUTTON5_PRESSED))) {
        app->details.offset += event.bstate & BUTTON4_PRESSED ? -3 : 3;
        return;
    }

    if (COLS < 80 || LINES < 20 || event.x < 0 || event.x >= COLS || event.y < 0 || event.y >= LINES)
        return;

    if (app->popup.list) {
        TbRect_t card = app->popup.rect;
        int visible = card.h - 3;
        int scrolling = app->popup.count - 1;
        TbRect_t track = tb_scrollbar_track(card, false);
        TbScroll_t bar = tb_scrollbar_layout(axis_scroll(scrolling, visible, app->popup.offset), track.h);
        if (event.bstate & (BUTTON4_PRESSED | BUTTON5_PRESSED)) {
            app->popup.offset = axis_scroll(scrolling, visible, app->popup.offset +
                (event.bstate & BUTTON4_PRESSED ? -3 : 3)).offset;
            return;
        }
        int position = event.y - track.y;
        if (app->popup.drag >= 0) {
            int travel = track.h - bar.thumb_size;
            int next = position - app->popup.drag;
            if (next < 0)
                next = 0;
            if (next > travel)
                next = travel;
            if (travel > 0)
                app->popup.offset = next * bar.maximum / travel;
            if (event.bstate & BUTTON1_RELEASED)
                app->popup.drag = -1;
            return;
        }
        if (!(event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED)))
            return;
        if (!tb_rect_contains(card, event.x, event.y)) {
            popup_dismiss(app);
            return;
        }
        if (bar.maximum > 0 && tb_rect_contains(track, event.x, event.y)) {
            if (position >= bar.thumb_start && position < bar.thumb_start + bar.thumb_size) {
                if (event.bstate & BUTTON1_PRESSED)
                    app->popup.drag = position - bar.thumb_start;
            } else {
                app->popup.offset = axis_scroll(scrolling, visible, bar.offset +
                    (position < bar.thumb_start ? -visible : visible)).offset;
            }
        } else if (event.y == card.y + card.h - 2 && event.x > card.x &&
                   event.x < card.x + card.w - 2) {
            app->popup.selected = app->popup.count - 1;
            popup_choose(app);
        } else if (position >= 0 && position < visible && event.x > card.x && event.x < card.x + card.w - 2) {
            app->popup.selected = bar.offset + position;
            popup_choose(app);
        }
        return;
    }
    if (app->popup.active && app->popup.card.w > 0 &&
        !tb_rect_contains(app->popup.card, event.x, event.y))
        return;

    if (app->theme_menu) {
        size_t     choices[64];
        int        count   = theme_choices(app, choices);
        int        visible = app->theme_list_rect.h - 2;
        TbScroll_t bar     = axis_scroll(count, visible, app->theme_offset);
        if (event.bstate & (BUTTON4_PRESSED | BUTTON5_PRESSED)) {
            app->theme_offset = axis_scroll(count, visible, app->theme_offset +
                                 (event.bstate & BUTTON4_PRESSED ? -3 : 3)).offset;
            return;
        }

        for (int i = 0; i < app->count; ++i) {
            Control_t item = app->controls[i];
            if (item.kind == THEME_SCROLLBAR &&
                (app->theme_drag_grab >= 0 || tb_rect_contains(item.rect, event.x, event.y))) {
                int position = event.y - item.rect.y;
                if (app->theme_drag_grab >= 0) {
                    int travel = bar.visible - bar.thumb_size;
                    int next   = position - app->theme_drag_grab;
                    if (next < 0)
                        next = 0;
                    if (next > travel)
                        next = travel;
                    if (travel > 0)
                        app->theme_offset = next * bar.maximum / travel;
                    if (event.bstate & BUTTON1_RELEASED)
                        app->theme_drag_grab = -1;
                } else if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED)) {
                    if (position >= bar.thumb_start && position < bar.thumb_start + bar.thumb_size) {
                        if (event.bstate & BUTTON1_PRESSED)
                            app->theme_drag_grab = position - bar.thumb_start;
                    } else {
                        app->theme_offset = axis_scroll(count, visible, app->theme_offset +
                            (position < bar.thumb_start ? -visible : visible)).offset;
                    }
                }
                return;
            }

            if (item.kind == THEME_PICK && tb_rect_contains(item.rect, event.x, event.y) &&
                (event.bstate & (BUTTON1_CLICKED | BUTTON1_PRESSED))) {
                app->theme_selected = item.value;
                theme_list_close(app, true);
                return;
            }
        }

        if (!tb_rect_contains(app->theme_list_rect, event.x, event.y) &&
            (event.bstate & (BUTTON1_CLICKED | BUTTON1_PRESSED)))
            theme_list_close(app, false);

        return;
    }

    if (app->frame_display.active) {
        for (int i = 0; i < TB_MAX_PANES; ++i) {
            if (app->frame_display.panes[i] &&
                tb_rect_contains(app->frame_display.rectangles[i], event.x, event.y)) {
                return;
            }
        }
    }

    app->keyboard_focus = false;
    if (app->page == SCRIPT_LIST && (event.bstate & (BUTTON4_PRESSED | BUTTON5_PRESSED))) {
        script_scroll(app, app->script_offset + (event.bstate & BUTTON4_PRESSED ? -3 : 3));
        return;
    }

    if (app->page == SCRIPT_LIST) {
        for (int i = 0; i < app->count; ++i) {
            Control_t bar = app->controls[i];
            if (bar.kind != SCRIPT_SCROLLBAR)
                continue;

            TbScroll_t scroll = tb_scrollbar_layout(
                axis_scroll(script_count(app), script_visible(), app->script_offset), bar.rect.h);
            int position = event.y - bar.rect.y;

            if (app->script_drag_grab >= 0) {
                int travel = bar.rect.h - scroll.thumb_size;
                int next   = position - app->script_drag_grab;

                if (next < 0)
                    next = 0;

                if (next > travel)
                    next = travel;

                if (travel > 0)
                    script_scroll(app, next * scroll.maximum / travel);

                if (event.bstate & BUTTON1_RELEASED)
                    app->script_drag_grab = -1;

                return;
            }

            if (tb_rect_contains(bar.rect, event.x, event.y) &&
                (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED))) {
                if (position >= scroll.thumb_start && position < scroll.thumb_start + scroll.thumb_size) {
                    if (event.bstate & BUTTON1_PRESSED)
                        app->script_drag_grab = position - scroll.thumb_start;
                } else {
                    script_scroll(app, scroll.offset + (position < scroll.thumb_start ? -scroll.visible
                        : scroll.visible));
                }

                return;
            }
        }
    }

    if (app->page == KEYBINDS && !app->key_confirm && app->key_capture < 0) {
        for (int i = 0; i < app->count; ++i) {
            Control_t bar = app->controls[i];
            if (bar.kind != KEY_SCROLLBAR)
                continue;

            TbScroll_t scroll = tb_scrollbar_layout(
                axis_scroll((COLS >= 112 ? KEYBIND_HALF : TB_BIND_COUNT) * 3,
                            keybind_rows() * 3, app->key_scroll * 3), bar.rect.h);
            int position = event.y - bar.rect.y;

            if (app->key_drag_grab >= 0) {
                int travel = bar.rect.h - scroll.thumb_size;
                int next   = position - app->key_drag_grab;

                if (next < 0)
                    next = 0;

                if (next > travel)
                    next = travel;

                if (travel > 0)
                    keybind_scroll(app, (next * scroll.maximum / travel + 1) / 3);

                if (event.bstate & BUTTON1_RELEASED)
                    app->key_drag_grab = -1;

                return;
            }

            if (tb_rect_contains(bar.rect, event.x, event.y) &&
                (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED))) {
                if (position >= scroll.thumb_start && position < scroll.thumb_start + scroll.thumb_size) {
                    if (event.bstate & BUTTON1_PRESSED)
                        app->key_drag_grab = position - scroll.thumb_start;
                } else {
                    keybind_scroll(app, app->key_scroll + (position < scroll.thumb_start ? -keybind_rows()
                        : keybind_rows()));
                }

                return;
            }
        }
    }

    if ((event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED)) && app->content_pane >= 0 &&
        !tb_rect_contains(app->panes[app->content_pane], event.x, event.y)) {
        leave_content(app);
    }

    if (app->page == WORKSPACE && app->scroll_drag_pane >= 0) {
        int           pane_index = app->scroll_drag_pane;
        TbDemoPane_t *pane       = &app->demo.panes[pane_index];
        TbScroll_t scroll = app->scroll_drag_horizontal
            ? app->horizontal_scroll[pane_index]
            : workspace_scroll(app, pane, app->panes[pane_index].h - 3);
        TbRect_t track = pane_scrollbar_track(app, pane_index, app->scroll_drag_horizontal);
        int length = app->scroll_drag_horizontal ? track.w : track.h;
        scroll = tb_scrollbar_layout(scroll, length);
        int travel = length - scroll.thumb_size;
        int position = (app->scroll_drag_horizontal ? event.x - track.x : event.y - track.y) -
                       app->scroll_drag_grab;

        if (position < 0)
            position = 0;

        if (position > travel)
            position = travel;

        if (travel > 0) {
            int *offset = app->scroll_drag_horizontal ? &app->horizontal[pane_index][pane->tabs[pane->active]]
                : pane->tabs[pane->active] == TB_CALL_STACK && app->frame_details[pane_index].open
                ? &app->frame_details[pane_index].offset
                : &pane->scroll[pane->tabs[pane->active]];

            *offset = position * scroll.maximum / travel;
        }

        if (app->live && pane->tabs[pane->active] == TB_STACK)
            tb_stack_manual(tb_session_stack(app->debugger), pane_index);

        if (app->live && !app->scroll_drag_horizontal)
            app->follow_log[pane_index] = pane->scroll[pane->tabs[pane->active]] == scroll.maximum;

        if (event.bstate & BUTTON1_RELEASED)
            app->scroll_drag_pane = -1;

        return;
    }

    if (app->page == WORKSPACE && app->drag >= 0) {
        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_RELEASED | REPORT_MOUSE_POSITION)) {
            if (app->drag < app->layout.divider_count) {
                TbDivider_t divider = app->layout.dividers[app->drag];
                (void)tb_layout_move_divider(&app->layout, app->drag,
                                             divider.direction == TB_SPLIT_RIGHT ? event.x : event.y);
            }

            if (event.bstate & BUTTON1_RELEASED) {
                app->drag     = -1;
                app->resizing = false;

                status(app, "Divider resized.");
            }
        }

        return;
    }

    if (app->page == WORKSPACE && app->fullscreen_source < 0 && (event.bstate & BUTTON1_PRESSED)) {
        int divider = tb_layout_divider_at(&app->layout, event.x, event.y);
        if (divider >= 0) {
            app->drag      = divider;
            app->drag_node = app->layout.dividers[divider].node;
            for (int i = 2; i >= 0; --i) {
                int lower = app->layout.lower_order[i];
                if (tb_rect_contains(app->layout.lower_areas[lower], event.x, event.y)) {
                    select_pane(app, app->layout.root_focus[lower + 3]);
                    break;
                }
            }

            app->menu = -1;
            status(app, "Dragging divider; release to finish.");
            return;
        }

        app->resizing = false;
    }

    if (event.bstate & (BUTTON4_PRESSED | BUTTON5_PRESSED)) {
        int direction = event.bstate & BUTTON4_PRESSED ? -1 : 1;
        if (app->page == KEYBINDS && !app->key_confirm && app->key_capture < 0) {
            keybind_scroll(app, app->key_scroll + direction * 3);
            return;
        }

        if (app->page == REVIEW) {
            Field_t list[FORM_FIELDS];
            int     count = fields(app, list);
            int     next  = app->form_scroll + direction;

            if (next >= 0 && next < count)
                app->form_scroll = next;

            return;
        }

        if (app->menu >= 0) {
            for (int i = 0; i < app->count; ++i) {
                if (app->controls[i].kind == SHOW_VIEW || app->controls[i].kind == PANE_ACTION) {
                    int selected = app->focus + direction;
                    int count =
                        app->menu_actions
                            ? (app->demo.panes[app->menu].tabs[app->demo.panes[app->menu].active] == TB_SOURCE
                                ? 6
                                : 5)
                            : TB_VIEW_COUNT;

                    if (selected >= i && selected < i + count)
                        app->focus = selected;

                    return;
                }
            }
        }
    }

    int hit_pane = -1;
    bool layered = app->page == WORKSPACE && app->layout.overlays && app->fullscreen_source < 0 &&
                    tb_rect_contains(app->layout.area, event.x, event.y);

    if (layered) {
        hit_pane = tb_layout_pane_at(&app->layout, event.x, event.y);
        for (int lower = 0; lower < 3; ++lower) {
            if (hit_pane < 0 &&
                tb_rect_contains(app->layout.lower_bars[lower], event.x, event.y)) {
                hit_pane = app->layout.root_focus[lower + 3];
            }
        }

        if (hit_pane < 0)
            return;
    }

    for (int i = 0; i < app->count; ++i) {
        Control_t control = app->controls[i];
        if (layered && control.pane != hit_pane)
            continue;

        if (!tb_rect_contains(control.rect, event.x, event.y))
            continue;

        if ((control.kind == BODY || control.kind == SCROLLBAR || control.kind == HSCROLLBAR) &&
            (event.bstate & (BUTTON4_PRESSED | BUTTON5_PRESSED))) {
            if (control.kind == HSCROLLBAR) {
                if (app->live &&
                    app->demo.panes[control.pane].tabs[app->demo.panes[control.pane].active] == TB_STACK) {
                    tb_stack_manual(tb_session_stack(app->debugger), control.pane);
                }

                TbDemoPane_t *pane   = &app->demo.panes[control.pane];
                int          *offset = &app->horizontal[control.pane][pane->tabs[pane->active]];
                int           next   = *offset + (event.bstate & BUTTON4_PRESSED ? -4 : 4);

                *offset = next < 0 ? 0
                    : next > app->horizontal_scroll[control.pane].maximum
                    ? app->horizontal_scroll[control.pane].maximum
                    : next;
                return;
            }

            scroll_body(app, control, event.bstate & BUTTON4_PRESSED ? -3 : 3);
            return;
        }

        if (control.kind == BODY && (event.bstate & BUTTON3_PRESSED)) {
            TbDemoPane_t *pane = &app->demo.panes[control.pane];
            TbView_e view = pane->tabs[pane->active];
            TbScroll_t scroll = workspace_scroll(app, pane, app->panes[control.pane].h - 3);
            int row = scroll.offset + event.y - app->panes[control.pane].y - body_top(app, control.pane);
            if (row >= 0 && row < scroll.total)
                pane->row[view] = row;
            enter_content(app, control.pane);
            interaction(app, (Control_t) {
                .value = TB_BIND_ROW_MENU,
                .pane  = control.pane
            });
            return;
        }

        if (!(event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED)))
            return;

        bool content = control.kind == BODY || control.kind == SCROLLBAR || control.kind == HSCROLLBAR;
        if (content) {
            app->content_pane = control.pane;
            if (app->live &&
                app->demo.panes[control.pane].tabs[app->demo.panes[control.pane].active] == TB_STACK) {
                tb_stack_manual(tb_session_stack(app->debugger), control.pane);
            }
        } else {
            app->content_pane = -1;
        }

        app->focus  = i;
        app->cursor = 0;

        bool input_page = editing_page(app);
        bool text_field =
            control.kind == FIELD && (input_page || !((app->session < 2 && control.value == 0) ||
                                                      (app->session == 1 && control.value == 8)));

        if (control.kind == COMMAND_FIELD) {
            app->demo.pane                    = control.pane;
            app->command_cursor[control.pane] = wcslen(app->command_input[control.pane]);
        } else if (control.kind == MEMORY_FIELD) {
            app->demo.pane                   = control.pane;
            app->memory_cursor[control.pane] = wcslen(app->memory_input[control.pane]);
        } else if (text_field) {
            app->cursor = wcslen(input_page ? app->input : app->forms[app->session].values[control.value]);
        } else if (control.kind != BODY) {
            activate(app, control);
        }

        if (control.kind == SCROLLBAR || control.kind == HSCROLLBAR) {
            TbDemoPane_t *pane       = &app->demo.panes[control.pane];
            bool          horizontal = control.kind == HSCROLLBAR;
            TbScroll_t scroll = horizontal ? app->horizontal_scroll[control.pane]
                : workspace_scroll(app, pane, control.rect.h);
            scroll = tb_scrollbar_layout(scroll, horizontal ? control.rect.w : control.rect.h);
            int row = horizontal ? event.x - control.rect.x : event.y - control.rect.y;

            if (row >= scroll.thumb_start && row < scroll.thumb_start + scroll.thumb_size) {
                app->scroll_drag_pane       = control.pane;
                app->scroll_drag_grab       = row - scroll.thumb_start;
                app->scroll_drag_horizontal = horizontal;
            } else if (horizontal) {
                int next = scroll.offset + (row < scroll.thumb_start ? -scroll.visible : scroll.visible);
                app->horizontal[control.pane][pane->tabs[pane->active]] = next < 0 ? 0
                    : next > scroll.maximum
                    ? scroll.maximum
                    : next;
            } else {
                scroll_body(app, control, row < scroll.thumb_start ? -scroll.visible : scroll.visible);
            }
        } else if (control.kind == BODY) {
            app->demo.pane = control.pane;
            code_focus(app, control.pane);

            TbDemoPane_t *pane = &app->demo.panes[control.pane];
            TbView_e      view = pane->tabs[pane->active];

            if (view == TB_CALL_STACK && app->frame_details[control.pane].open)
                return;

            int row = event.y - app->panes[control.pane].y - body_top(app, control.pane);
            if (row >= 0) {
                TbScroll_t scroll = workspace_scroll(app, pane, app->panes[control.pane].h - 3);
                int        target = scroll.offset + row;

                if (target < scroll.total)
                    pane->row[view] = target;

                if (app->live && target < scroll.total)
                    select_context_row(app, control.pane);

                if (app->live && target < scroll.total && view == TB_SOURCE &&
                    !symbol_preview(app, control.pane) &&
                    event.x < control.rect.x + 2)
                    (void)toggle_breakpoint(app);

                const TbVariable_t *value =
                    view == TB_LOCALS || view == TB_WATCHES
                        ? tb_variables_row(tb_session_variables(app->debugger),
                                           view == TB_LOCALS ? TB_VARIABLE_LOCALS : TB_VARIABLE_WATCHES,
                                           (size_t)target)
                        : NULL;

                if (app->live && target < scroll.total && value &&
                    (view == TB_LOCALS || view == TB_WATCHES) && value->fresh &&
                    event.x - control.rect.x + app->horizontal[control.pane][view] <=
                        3 + (int)value->depth * 2) {
                    activate(app, (Control_t) {
                        .kind  = VARIABLE_ACTION,
                        .value = 1,
                        .pane  = control.pane
                    });
                }

                if (!app->live && target < scroll.total && view == TB_SOURCE &&
                    event.x < control.rect.x + 2) {
                    tb_demo_action(&app->demo, TB_BREAKPOINT);
                    status(app, "DEMO gutter breakpoint toggled.");
                }
            }
        }

        return;
    }
}


/* Decimal SGR coordinates avoid the legacy mouse protocol's 223-column limit.
 * Consume bounded packets incrementally; never wait for terminal input here. */
static bool mouse_input(App_t *app, wint_t key, bool special)
{
    if (special && key == SGR_MOUSE) {
        memset(app->mouse_values, 0, sizeof(app->mouse_values));
        app->mouse_field    = app->mouse_digits = app->mouse_bytes = 0;
        app->mouse_deadline = tb_gdb_now_ms() + 250;
        app->mouse_rejected = false;
        app->mouse_reading  = true;
        return true;
    }

    if (!app->mouse_reading)
        return false;

    if (!special && (key == 3 || key == 17)) {
        app->mouse_reading = false;
        return false;
    }

    if (special || tb_gdb_now_ms() > app->mouse_deadline) {
        app->mouse_reading = false;
        return false;
    }

    if (app->mouse_bytes < 33)
        ++app->mouse_bytes;

    if (app->mouse_bytes > 32 || app->mouse_rejected) {
        app->mouse_rejected = true;
        if (key == 'M' || key == 'm')
            app->mouse_reading = false;

        return true;
    }

    if (key >= '0' && key <= '9') {
        int *value = &app->mouse_values[app->mouse_field];
        if (*value > 100000) {
            app->mouse_rejected = true;
            return true;
        }

        *value = *value * 10 + (int)(key - '0');
        ++app->mouse_digits;
        return true;
    }

    if (key == ';' && app->mouse_field < 2 && app->mouse_digits) {
        ++app->mouse_field;
        app->mouse_digits = 0;
        return true;
    }

    if (key != 'M' && key != 'm') {
        app->mouse_rejected = true;
        return true;
    }

    app->mouse_reading = false;
    if (app->mouse_field != 2 || !app->mouse_digits || app->mouse_values[1] < 1 || app->mouse_values[2] < 1)
        return true;

    unsigned code = (unsigned)app->mouse_values[0];
    if (code > 127U)
        return true;

    MEVENT event = {
        .x = app->mouse_values[1] - 1,
        .y = app->mouse_values[2] - 1
    };

    if (code & 64U) {
        if (key == 'm' || (code & 3U) > 1)
            return true;

        event.bstate = (code & 1U) ? BUTTON5_PRESSED : BUTTON4_PRESSED;
    } else {
        unsigned button = code & 3U;
        if (button > 2)
            return true;

        event.bstate = button == 0 ? (key == 'm' ? BUTTON1_RELEASED : BUTTON1_PRESSED)
            : button == 1 ? (key == 'm' ? BUTTON2_RELEASED : BUTTON2_PRESSED)
            : (key == 'm' ? BUTTON3_RELEASED : BUTTON3_PRESSED);
        if (code & 32U)
            event.bstate |= REPORT_MOUSE_POSITION;
    }

    if (code & 4U)
        event.bstate |= BUTTON_SHIFT;

    if (code & 8U)
        event.bstate |= BUTTON_ALT;

    if (code & 16U)
        event.bstate |= BUTTON_CTRL;

    mouse_event(app, event);

    return true;
}


static void paste_character(App_t *app, wint_t key)
{
    if (!app->paste_target || app->page != app->paste_page || app->focus >= app->count ||
        !same_control(app->controls[app->focus], app->paste_control)) {
        app->paste_target = false;
        return;
    }

    /* All fields are single-line. Separators become text, never navigation. */
    if (key == '\r' || key == '\n' || key == '\t')
        key = ' ';
    if (!iswprint(key) || wcwidth((wchar_t)key) <= 0)
        return;

    size_t  *cursor;
    wchar_t *value = editable_value(app, app->paste_control, &cursor);
    size_t capacity = app->page == SYMBOL_INPUT ? TB_CODE_PATH : FIELD_SIZE;
    if (wcslen(value) >= capacity - 1U) {
        app->paste_truncated = true;
        return;
    }
    (void)edit_field(app, app->paste_control, key, false);
}


static bool paste_event(App_t *app, wint_t key, bool special)
{
    static const wchar_t end[] = L"\033[201~";
    if (!app->paste_active) {
        if (!special || key != PASTE_BEGIN)
            return false;

        app->paste_active    = true;
        app->paste_end       = 0;
        app->paste_truncated = false;
        app->paste_page      = app->page;
        app->paste_control   = app->controls[app->focus];
        app->paste_target    = app->count > 0 && text_control(app, app->paste_control);
        /* Read payload literally: escape sequences must not become UI events. */
        (void)keypad(app->input_window, FALSE);
        return true;
    }

    if (special)
        return key != KEY_RESIZE;

    if (key == (wint_t)end[app->paste_end]) {
        if (++app->paste_end == sizeof(end) / sizeof(*end) - 1) {
            app->paste_active = false;
            (void)keypad(app->input_window, TRUE);
            if (app->paste_truncated) {
                char message[80];
                (void)snprintf(message, sizeof(message),
                               "Paste truncated: field limit is %u characters.",
                               (unsigned)(app->page == SYMBOL_INPUT ? TB_CODE_PATH : FIELD_SIZE) - 1U);
                status(app, message);
            }
            if (app->page == CODE_FILES)
                app->file_page = 0;
        }
        return true;
    }

    /* An incomplete delimiter can also be ordinary clipboard text. */
    for (size_t i = 0; i < app->paste_end; ++i)
        paste_character(app, (wint_t)end[i]);
    app->paste_end = 0;
    if (key == (wint_t)end[0])
        app->paste_end = 1;
    else
        paste_character(app, key);
    return true;
}


static void key_event(App_t *app, wint_t key, bool special)
{
    bool delete_pending       = app->field_delete_pending;
    app->field_delete_pending = false;
    if (special || key != 'd')
        delete_pending = false;

    if (paste_event(app, key, special))
        return;

    if (mouse_input(app, key, special))
        return;

    if (app->page == KEYBINDS && app->key_capture >= 0 &&
        !(special && (key == KEY_MOUSE || key == KEY_RESIZE))) {
        keybind_capture(app, key, special);
        return;
    }

    if (!special && key == 3) {
        if (app->page == KEYBINDS && keybind_dirty(app)) {
            request_leave(app, true);
            return;
        }

        interrupted = SIGINT;
        return;
    }

    if (!special && key == 17) {
        request_leave(app, true);
        return;
    }

    if (special && key == KEY_RESIZE) {
        memset(app->assembly_boundary, 0, sizeof(app->assembly_boundary));
        /* A new wrap width must not skip unread register-review text. */
        if (app->page == REGISTER_EDIT)
            app->register_offset = 0;

        app->key_drag_grab    = app->script_drag_grab = app->theme_drag_grab = app->popup.drag = -1;
        app->drag             = -1;
        app->scroll_drag_pane = -1;
        app->resizing         = false;

        (void)clearok(stdscr, TRUE);
        return;
    }

    if (COLS < 80 || LINES < 20)
        return;

    /* Saved Ctrl assignments win over fallback navigation and field editing.
     * Pane-transfer aliases apply outside text fields. */
    int bound_action = -1;
    if (!special && key > 0 && key <= 26) {
        for (int i = 0; i < TB_BIND_COUNT; ++i) {
            if (tb_keybind_matches(app->preferences.keys[i], key, false)) {
                bound_action = i;
                break;
            }
        }
    }

    bool content_binding   = bound_action >= TB_BIND_CONTENT_LEFT && bound_action <= TB_BIND_CONTENT_RIGHT;
    bool content_transfer  = content_binding && app->page == WORKSPACE && app->count > 0 &&
                             !text_control(app, app->controls[app->focus]) &&
                             app->menu < 0 && !app->resizing;
    bool direction_binding = bound_action >= TB_BIND_LEFT && bound_action <= TB_BIND_RIGHT;
    bool bound_control     = bound_action >= 0 && !content_binding && !direction_binding;
    if (direction_binding) {
        const int arrows[] = {KEY_LEFT, KEY_DOWN, KEY_UP, KEY_RIGHT};
        key     = (wint_t)arrows[bound_action - TB_BIND_LEFT];
        special = true;
    } else if (!special && !bound_control && !content_transfer) {
        int arrow = key == 2 ? KEY_LEFT
            : key == 6 ? KEY_RIGHT
            : key == 16 ? KEY_UP
            : key == 14 ? KEY_DOWN
            : 0;
        if (arrow) {
            key     = (wint_t)arrow;
            special = true;
        }
    }

    if (app->theme_menu && !(special && key == KEY_MOUSE)) {
        size_t choices[64];
        int    count   = theme_choices(app, choices);
        int    visible = theme_dropdown_rect(app, count).h - 2;
        if (!special && key == 27) {
            theme_list_close(app, false);
        } else if ((!special && (key == '\n' || key == '\r' || key == ' ')) ||
                   (special && key == KEY_ENTER)) {
            theme_list_close(app, true);
        } else if (special && (key == KEY_PPAGE || key == KEY_NPAGE)) {
            app->theme_offset = axis_scroll(count, visible, app->theme_offset +
                                (key == KEY_PPAGE ? -visible : visible)).offset;
        } else {
            if ((special && key == KEY_UP) || (!special && app->preferences.vim && key == 'k'))
                --app->theme_selected;
            else if ((special && key == KEY_DOWN) || (!special && app->preferences.vim && key == 'j'))
                ++app->theme_selected;
            else if (special && key == KEY_HOME)
                app->theme_selected = 0;
            else if (special && key == KEY_END)
                app->theme_selected = count - 1;

            if (app->theme_selected < 0)
                app->theme_selected = 0;
            if (app->theme_selected >= count)
                app->theme_selected = count - 1;
            if (app->theme_selected < app->theme_offset)
                app->theme_offset = app->theme_selected;
            if (app->theme_selected >= app->theme_offset + visible)
                app->theme_offset = app->theme_selected - visible + 1;
        }
        return;
    }

    if (app->popup.list && !(special && key == KEY_MOUSE)) {
        for (int action = 0; action < TB_BIND_LEFT; ++action) {
            if (tb_keybind_matches(app->preferences.keys[action], key, special)) {
                activate(app, (Control_t) {
                    .kind  = TOOL,
                    .value = action,
                    .pane  = -1
                });
                return;
            }
        }
        if (!special && key >= 33 && key <= 126) {
            for (int i = 0; i < app->popup.count; ++i) {
                if (tb_keybind_matches(app->popup.items[i].shortcut, key, false)) {
                    app->popup.selected = i;
                    popup_choose(app);
                    return;
                }
            }
        }
        int visible = app->popup.rect.h - 3;
        if ((!special && key == 27) ||
            tb_keybind_matches(app->preferences.keys[TB_BIND_BACK], key, special)) {
            popup_dismiss(app);
        } else if ((!special && (key == '\n' || key == '\r' || key == ' ')) ||
                   (special && key == KEY_ENTER)) {
            popup_choose(app);
        } else if ((special && (key == KEY_UP || key == KEY_DOWN || key == KEY_PPAGE || key == KEY_NPAGE ||
                                key == KEY_HOME || key == KEY_END || key == KEY_BTAB)) ||
                   (!special && key == '\t') ||
                   tb_keybind_matches(app->preferences.keys[TB_BIND_UP], key, special) ||
                   tb_keybind_matches(app->preferences.keys[TB_BIND_DOWN], key, special)) {
            int next = app->popup.selected;
            if (special && key == KEY_HOME)
                next = 0;
            else if (special && key == KEY_END)
                next = app->popup.count - 1;
            else if (special && (key == KEY_PPAGE || key == KEY_NPAGE))
                next = app->popup.offset + (key == KEY_PPAGE ? -visible : visible);
            else if ((special && (key == KEY_UP || key == KEY_BTAB)) ||
                     tb_keybind_matches(app->preferences.keys[TB_BIND_UP], key, special))
                --next;
            else
                ++next;
            popup_move(app, next);
        }
        return;
    }

    if (app->page == ROW_DETAILS && special &&
        (key == KEY_UP || key == KEY_DOWN || key == KEY_PPAGE || key == KEY_NPAGE)) {
        int amount = key == KEY_UP ? -1 : key == KEY_DOWN ? 1
            : key == KEY_PPAGE ? -(LINES - 14) : LINES - 14;
        app->details.offset += amount;
        return;
    }

    if (app->count == 0)
        return;

    if (special && key == KEY_MOUSE) {
        MEVENT event;
        if (getmouse(&event) == OK)
            mouse_event(app, event);

        return;
    }

    app->keyboard_focus = true;
    if (app->page == SCRIPT_LIST && app->controls[app->focus].kind == SCRIPT_PICK)
        app->script_selected = app->script_offset + app->focus;

    Control_t control        = app->controls[app->focus];
    int       pane_direction = content_direction(app, key, special);

    if (pane_direction && app->page == WORKSPACE && !text_control(app, control) && app->menu < 0 &&
        !app->resizing) {
        directional_pane(app, pane_direction);
        return;
    }

    sync_field(app);

    bool text_entry = text_control(app, control) && !bound_control;
    if (app->page == REVIEW &&
        ((special && (key == KEY_UP || key == KEY_DOWN)) ||
         (!special && app->preferences.vim && !app->field_insert && (key == 'j' || key == 'k')))) {
        Field_t list[FORM_FIELDS];
        int     count = fields(app, list);
        bool    down  = special ? key == KEY_DOWN : key == 'j';
        int     next  = app->form_scroll + (down ? 1 : -1);

        if (next >= 0 && next < count)
            app->form_scroll = next;

        return;
    }

    /* Function keys are commands in ordinary fields and Vim Normal mode.
     * Explicit Ctrl assignments also precede editing, including Vim Insert. */
    if (app->page == WORKSPACE && app->menu < 0 && !app->resizing &&
        !(text_entry && app->preferences.vim && app->field_insert)) {
        for (int i = 0; i < TB_BIND_LEFT; ++i) {
            int binding = app->preferences.keys[i];
            if ((bound_control || (binding > 0 && binding <= 24)) &&
                tb_keybind_matches(binding, key, special)) {
                activate(app, (Control_t) {
                    .kind  = TOOL,
                    .value = i
                });
                return;
            }
        }
    }

    if (text_entry && app->preferences.vim) {
        size_t  *cursor;
        wchar_t *value = editable_value(app, control, &cursor);

        if (!special && key == 27 && app->field_insert) {
            app->field_insert = false;
            if (*cursor)
                --*cursor;

            return;
        }

        bool submit = (!special && (key == '\n' || key == '\r' || key == '\t' || key == 27)) ||
                      (special && (key == KEY_ENTER || key == KEY_BTAB));

        if (!app->field_insert && !submit) {
            if (!special && key == 'd') {
                if (delete_pending) {
                    tb_editor_edit(value, cursor, TB_EDIT_CLEAR);
                    if (control.kind == MEMORY_FIELD)
                        memory_draft_edited(app, control.pane);
                    if (app->page == CODE_FILES)
                        app->file_page = 0;
                } else {
                    app->field_delete_pending = true;
                }
                return;
            }

            if ((special && (key == KEY_UP || key == KEY_DOWN)) || (!special && (key == 'j' || key == 'k'))) {
                app->focus = spatial_target(app, key == KEY_UP || key == 'k' ? KEY_UP : KEY_DOWN, false);
            } else {
                wint_t command = key;
                if (special) {
                    command = key == KEY_LEFT ? 'h'
                        : key == KEY_RIGHT ? 'l'
                        : key == KEY_HOME ? '0'
                        : key == KEY_END ? '$'
                        : key == KEY_DC ? 'x'
                        : 0;
                }

                wchar_t previous[FIELD_SIZE];
                if (control.kind == MEMORY_FIELD)
                    wmemcpy(previous, value, FIELD_SIZE);
                app->field_insert = tb_editor_normal(value, cursor, command);
                if (control.kind == MEMORY_FIELD && wcscmp(previous, value) != 0)
                    memory_draft_edited(app, control.pane);
                if (app->page == CODE_FILES)
                    app->file_page = 0;
            }

            return;
        }
    }

    if (special && (key == KEY_PPAGE || key == KEY_NPAGE) &&
        (app->page == SCRIPT_LIST || (app->page == KEYBINDS && !app->key_confirm))) {
        int direction = key == KEY_PPAGE ? -1 : 1;
        if (app->page == SCRIPT_LIST)
            script_scroll(app, app->script_offset + direction * script_visible());
        else
            keybind_scroll(app, app->key_scroll + direction * keybind_rows());
        return;
    }

    if (app->page == SCRIPT_LIST && control.kind == SCRIPT_PICK &&
        ((special && (key == KEY_UP || key == KEY_DOWN || key == KEY_PPAGE || key == KEY_NPAGE)) ||
         (!special && app->preferences.vim && !app->field_insert && (key == 'j' || key == 'k')))) {
        int delta = special ? key == KEY_UP ? -1
            : key == KEY_DOWN ? 1
            : (key == KEY_PPAGE ? -script_visible() : script_visible())
            : (key == 'k' ? -1 : 1);

        if (special && (key == KEY_PPAGE || key == KEY_NPAGE))
            script_scroll(app, app->script_offset + delta);
        else
            script_move(app, delta);

        return;
    }

    if (!text_entry) {
        const int arrows[] = {KEY_LEFT, KEY_DOWN, KEY_UP, KEY_RIGHT};
        for (int i = 0; i < 4; ++i) {
            if (tb_keybind_matches(app->preferences.keys[TB_BIND_LEFT + i], key, special)) {
                key     = (wint_t)arrows[i];
                special = true;
                break;
            }
        }

        if (tb_keybind_matches(app->preferences.keys[TB_BIND_BACK], key, special)) {
            if (app->page == WORKSPACE) {
                request_leave(app, false);
                return;
            }

            key     = 27;
            special = false;
        }

        if (tb_keybind_matches(app->preferences.keys[TB_BIND_QUIT], key, special)) {
            request_leave(app, true);
            return;
        }
    }

    if (app->resizing) {
        if ((!special && (key == 27 || key == '\n' || key == '\r')) || (special && key == KEY_ENTER)) {
            app->resizing = false;
            app->drag     = -1;
            app->focus    = 0;

            status(app, "Divider resizing finished.");
        } else if ((!special && key == '\t') || (special && key == KEY_BTAB)) {
            int direction = key == KEY_BTAB ? -1 : 1;
            for (int step = 1; step <= app->count; ++step) {
                int next = (app->focus + direction * step + app->count) % app->count;
                if (app->controls[next].kind != DIVIDER)
                    continue;

                app->resize_divider = app->controls[next].value;
                app->resize_node    = app->layout.dividers[app->resize_divider].node;
                app->focus          = next;
                break;
            }
        } else if (special && control.kind == DIVIDER &&
                   (key == KEY_LEFT || key == KEY_RIGHT || key == KEY_UP || key == KEY_DOWN)) {
            TbDivider_t divider = app->layout.dividers[control.value];
            bool        right   = divider.direction == TB_SPLIT_RIGHT;

            if ((right && (key == KEY_LEFT || key == KEY_RIGHT)) ||
                (!right && (key == KEY_UP || key == KEY_DOWN))) {
                int position = right ? divider.rect.x : divider.rect.y;
                (void)tb_layout_move_divider(&app->layout, control.value,
                                             position + (key == KEY_RIGHT || key == KEY_DOWN ? 1 : -1));
            }
        }

        return;
    }

    if (app->page == KEYBINDS && !app->key_confirm && control.kind == KEY_ACTION) {
        bool previous = (special && key == KEY_BTAB) ||
                        tb_keybind_matches(app->preferences.keys[TB_BIND_PREVIOUS_CONTROL], key, special);
        bool next = (!special && key == '\t') ||
                        tb_keybind_matches(app->preferences.keys[TB_BIND_NEXT_CONTROL], key, special);

        if (control.value == 7 && previous) {
            keybind_select(app, TB_BIND_COUNT - 1);
            return;
        }

        if (control.value == 1) {
            int action = control.pane;
            int target = action;

            app->key_selected = action;
            if (next && action + 1 < TB_BIND_COUNT) {
                target = action + 1;
            } else if (previous && action > 0) {
                target = action - 1;
            } else if (special) {
                int local = COLS >= 112 ? action % KEYBIND_HALF : action;
                int total = COLS >= 112 ? KEYBIND_HALF : TB_BIND_COUNT;

                if (key == KEY_UP && local > 0) {
                    target = action - 1;
                } else if (key == KEY_DOWN && local + 1 < total) {
                    target = action + 1;
                } else if (key == KEY_LEFT && COLS >= 112 && action >= KEYBIND_HALF) {
                    target = action - KEYBIND_HALF;
                } else if (key == KEY_RIGHT && COLS >= 112 && action < KEYBIND_HALF) {
                    target = action + KEYBIND_HALF;
                } else if (key == KEY_HOME) {
                    target = 0;
                } else if (key == KEY_END) {
                    target = TB_BIND_COUNT - 1;
                } else if (key == KEY_PPAGE || key == KEY_NPAGE) {
                    keybind_scroll(app, app->key_scroll +
                                   (key == KEY_PPAGE ? -keybind_rows() : keybind_rows()));
                    return;
                }
            }

            if (target != action || (special && (key == KEY_HOME || key == KEY_END ||
                key == KEY_UP || key == KEY_DOWN || key == KEY_LEFT || key == KEY_RIGHT))) {
                keybind_select(app, target);
                return;
            }
        }
    }

    if (special && app->page == THEMES && control.kind == THEME_ACTION &&
        (control.value == 1 || control.value == 2) && (key == KEY_LEFT || key == KEY_RIGHT)) {
        theme_cycle(app, control.value == 1, key == KEY_LEFT ? -1 : 1);
        return;
    }

    if ((!special && (key == '\n' || key == '\r' || key == ' ')) ||
        (special && key == KEY_ENTER)) {
        if (app->page == KEYBINDS && control.kind == KEY_ACTION && control.value == 1) {
            keybind_select(app, control.pane);
        } else if (app->page == SCRIPT_LIST && control.kind == SCRIPT_PICK) {
            script_move(app, 0);
        }
    }

    if (!special && key == 27) {
        if (app->popup.active && !(text_entry && app->field_insert)) {
            activate(app, (Control_t) {.kind = BACK});
            return;
        }

        int focused_pane = app->content_pane >= 0 ? app->content_pane : app->demo.pane;
        if (app->page == WORKSPACE && focused_pane >= 0 && focused_pane < TB_MAX_PANES &&
            app->demo.panes[focused_pane].tabs[app->demo.panes[focused_pane].active] == TB_CALL_STACK &&
            app->frame_details[focused_pane].open) {
            app->frame_details[focused_pane].open        = false;
            app->horizontal[focused_pane][TB_CALL_STACK] = app->frame_details[focused_pane].list_horizontal;
            app->content_pane                            = focused_pane;
            return;
        }

        if (app->page == VARIABLE_EDIT || app->page == REGISTER_EDIT ||
            (app->page == MEMORY_INPUT && app->memory_edit_input)) {
            activate(app, (Control_t) {.kind = BACK});
            return;
        }

        if (app->page >= STACK_MENU && app->page <= STACK_GUARD_PAGE) {
            activate(app, (Control_t) {.kind = BACK});
            return;
        }

        if (app->page == WORKSPACE && restore_peek(app))
            return;

        if (app->content_pane >= 0) {
            leave_content(app);
            return;
        }

        if (app->page == WORKSPACE && (control.kind == MEMORY_FIELD || control.kind == COMMAND_FIELD)) {
            app->focus = 0; /* End inline editing without acquiring content or closing the session. */
            return;
        }

        if (app->page == WORKSPACE && app->fullscreen_source >= 0) {
            toggle_source_fullscreen(app, app->fullscreen_source);
            return;
        }

        if (app->page == CONFIG_MENU || app->page == THEMES || app->page == THEME_PREVIEW ||
            app->page == KEYBINDS) {
            activate(app, (Control_t) {.kind = BACK});
            return;
        }

        if (app->page == PROFILE_LIST || app->page == PROFILE_OPTIONS || app->page == PROFILE_ITEMS ||
            app->page == PROFILE_TEXT || app->page == PROFILE_CONFIRM || app->page == SETUP_MENU ||
            app->page == SETUP_SAVE || app->page == SETUP_INFO || app->page == SETUP_RESTORE_REVIEW ||
            app->page == RAM_REVIEW) {
            activate(app, (Control_t) {.kind = BACK});
            return;
        }

        if (app->page == MEMORY_RANGES || app->page == MEMORY_RANGE || app->page == MEMORY_CONSENT ||
            app->page == MEMORY_RANGE_INPUT || app->page == MMIO_SETUP || app->page == IMAGE_REVIEW) {
            activate(app, (Control_t) {.kind = BACK});
            return;
        }

        if (app->menu >= 0) {
            app->menu  = -1;
            app->focus = 0;
        } else if (app->page == LAUNCHER) {
            if (app->previewed) {
                page(app, WORKSPACE);
            } else {
                status(app, "Already at the launcher. Ctrl+Q quits the application.");
            }
        } else if (app->page == SCRIPT_LIST || app->page == SCRIPT_FILTER) {
            page(app, app->page == SCRIPT_FILTER ? SCRIPT_LIST : CONFIGURE);
        } else if (app->page == RESET_CONFIRM || app->page == CLOSE_CONFIRM || app->page == CODE_MENU ||
                   app->page == SOURCE_SETTINGS || app->page == MEMORY_MENU || app->page == VARIABLE_MENU ||
                   editing_page(app)) {
            page(app, WORKSPACE);
        } else if (app->page == WORKSPACE) {
            status(app, "Controls selected. Session closes with q; Ctrl+Q quits the application.");
        } else {
            page(app, app->page == REVIEW ? CONFIGURE : LAUNCHER);
        }

        return;
    }

    if ((!special && key == '\t') || (special && key == KEY_BTAB) ||
        (!text_entry &&
         (tb_keybind_matches(app->preferences.keys[TB_BIND_NEXT_CONTROL], key, special) ||
          tb_keybind_matches(app->preferences.keys[TB_BIND_PREVIOUS_CONTROL], key, special)))) {
        if (app->content_pane >= 0) {
            leave_content(app);
            return;
        }

        int direction =
            (special && key == KEY_BTAB) ||
                    tb_keybind_matches(app->preferences.keys[TB_BIND_PREVIOUS_CONTROL], key, special)
                ? -1
                : 1;

        for (int step = 1; step <= app->count; ++step) {
            int next = (app->focus + direction * step + app->count) % app->count;
            if (navigable(app, app->controls[next]) ||
                (app->page == CONFIGURE && app->controls[next].kind == FIELD)) {
                app->focus = next;

                int pane = app->controls[next].pane;
                int root = tb_layout_root(&app->layout, pane);

                if (app->page == WORKSPACE && root >= 3 && app->layout.lower_open[root - 3])
                    select_pane(app, pane);

                break;
            }
        }

        app->cursor = 0;
        return;
    }

    if (!bound_control && edit_field(app, control, key, special)) {
        if (app->page == CODE_FILES)
            app->file_page = 0;

        return;
    }

    if ((editing_page(app)) && control.kind == FIELD &&
        ((!special && (key == '\n' || key == '\r')) || (special && key == KEY_ENTER))) {
        activate(app, (Control_t) {.kind = INPUT_SUBMIT});
        return;
    }

    if (control.kind == MEMORY_FIELD &&
        ((!special && (key == '\n' || key == '\r')) || (special && key == KEY_ENTER))) {
        activate(app, (Control_t) {
            .kind  = MEMORY_ACTION,
            .value = 0,
            .pane  = control.pane
        });
        return;
    }

    if (control.kind == COMMAND_FIELD &&
        ((!special && (key == '\n' || key == '\r')) || (special && key == KEY_ENTER))) {
        activate(app, (Control_t) {
            .kind = COMMAND_SEND,
            .pane = control.pane
        });
        return;
    }

    if (!text_entry && app->page == WORKSPACE && app->menu < 0 && !app->resizing) {
        for (int i = TB_BIND_HELP; i < TB_BIND_COUNT; ++i) {
            if (tb_keybind_matches(app->preferences.keys[i], key, special)) {
                interaction(app, (Control_t) {
                    .value = i,
                    .pane  = -1
                });
                return;
            }
        }
        if (special && key >= PEEK_FIRST && key <= PEEK_THIRD) {
            interaction(app, (Control_t) {
                .value = TB_BIND_PEEK,
                .pane  = app->layout.root_focus[key - PEEK_FIRST]
            });
            return;
        }
    }

    if (!text_entry && app->page == WORKSPACE && app->content_pane >= 0 && app->menu < 0 &&
        content_accelerator(app, key, special))
        return;

    if (!text_entry && app->page == WORKSPACE && app->fullscreen_source < 0) {
        for (int i = 0; i < 9; ++i) {
            if (!tb_keybind_matches(app->preferences.keys[TB_BIND_PANE_1 + i], key, special))
                continue;

            if (app->content_pane >= 0)
                leave_content(app);

            select_pane(app, i);
            app->popup.base = WORKSPACE;
            app->popup.content = -1;
            app->popup.trigger = (Control_t) {
                .kind = TAB,
                .value = app->demo.panes[app->demo.pane].active,
                .pane = app->demo.pane
            };
            app->popup.restore = true;
            app->menu = -1;
            return;
        }

        if (tb_keybind_matches(app->preferences.keys[TB_BIND_PREVIOUS_PANE], key, special) ||
            tb_keybind_matches(app->preferences.keys[TB_BIND_NEXT_PANE], key, special)) {
            if (app->content_pane >= 0)
                leave_content(app);

            cycle_pane(
                app, tb_keybind_matches(app->preferences.keys[TB_BIND_PREVIOUS_PANE], key, special) ? -1 : 1);
            app->popup.base = WORKSPACE;
            app->popup.content = -1;
            app->popup.trigger = (Control_t) {
                .kind = TAB,
                .value = app->demo.panes[app->demo.pane].active,
                .pane = app->demo.pane
            };
            app->popup.restore = true;
            return;
        }
    }

    if ((!special && (key == '\n' || key == '\r' || key == ' ')) || (special && key == KEY_ENTER)) {
        if (app->page == WORKSPACE && app->content_pane >= 0 && control.kind == BODY &&
            app->demo.panes[control.pane].tabs[app->demo.panes[control.pane].active] == TB_SYMBOLS) {
            symbol_action(app, (Control_t) {
                .kind  = SYMBOL_ACTION,
                .value = SYMBOL_DETAIL,
                .pane  = control.pane
            });
            return;
        }
        if (app->live && app->page == WORKSPACE && control.kind == BODY) {
            TbDemoPane_t *pane = &app->demo.panes[control.pane];
            TbView_e      view = pane->tabs[pane->active];

            if (view == TB_REGISTERS) {
                activate(app, (Control_t) {
                    .kind = REGISTER_EDIT_ACTION,
                    .pane = control.pane
                });
                return;
            }

            if (view == TB_STACK) {
                activate(app, (Control_t) {
                    .kind  = STACK_ACTION,
                    .value = ST_DETAILS,
                    .pane  = control.pane
                });
                return;
            }

            if (view == TB_LOCALS || view == TB_WATCHES) {
                activate(app, (Control_t) {
                    .kind  = VARIABLE_ACTION,
                    .value = 1,
                    .pane  = control.pane
                });
                return;
            }
        }

        activate(app, control);
        return;
    }

    if (app->page == WORKSPACE && app->menu < 0 && !text_entry) {
        for (int i = 0; i < TB_BIND_LEFT; ++i) {
            int binding = app->preferences.keys[i];
            if (tb_keybind_matches(binding, key, special)) {
                activate(app, (Control_t) {
                    .kind  = TOOL,
                    .value = i
                });
                return;
            }
        }
    }

    if (special && app->page == WORKSPACE && app->menu < 0) {
        if ((app->live || symbol_preview(app, control.pane) ||
             app->demo.panes[control.pane].tabs[app->demo.panes[control.pane].active] == TB_SYMBOLS) &&
            (control.kind == BODY || control.kind == HSCROLLBAR || control.kind == SCROLLBAR) &&
            (key == KEY_LEFT || key == KEY_RIGHT)) {
            TbDemoPane_t *pane = &app->demo.panes[control.pane];
            TbView_e      view = pane->tabs[pane->active];

            if (view == TB_STACK)
                tb_stack_manual(tb_session_stack(app->debugger), control.pane);

            int *offset  = &app->horizontal[control.pane][view];
            int  next    = *offset + (key == KEY_LEFT ? -4 : 4);
            int  maximum = app->horizontal_scroll[control.pane].maximum;

            *offset = next < 0 ? 0 : next > maximum ? maximum : next;
            return;
        }

        if ((control.kind == BODY || control.kind == SCROLLBAR) &&
            (key == KEY_UP || key == KEY_DOWN || key == KEY_PPAGE || key == KEY_NPAGE)) {
            TbDemoPane_t *pane = &app->demo.panes[control.pane];
            TbView_e      view = pane->tabs[pane->active];

            if (view == TB_CALL_STACK && app->frame_details[control.pane].open) {
                scroll_body(app, control,
                            key == KEY_UP ? -1
                                : key == KEY_DOWN ? 1
                                : key == KEY_PPAGE ? -app->body_height[control.pane]
                                : app->body_height[control.pane]);
                return;
            }

            if (app->live && (view == TB_CALL_STACK || view == TB_THREADS || view == TB_LOCALS ||
                              view == TB_WATCHES || view == TB_STACK || view == TB_REGISTERS ||
                              view == TB_MEMORY)) {
                TbScroll_t scroll = workspace_scroll(app, pane, app->panes[control.pane].h - 3);
                int row = pane->row[view] + (key == KEY_UP ? -1
                    : key == KEY_DOWN ? 1
                    : key == KEY_PPAGE ? -scroll.visible
                    : scroll.visible);

                if (view == TB_MEMORY && (row < 0 || row >= scroll.total)) {
                    scroll_body(app, control, row < 0 ? -1 : 1);
                    return;
                }

                if (view == TB_STACK) {
                    tb_stack_manual(tb_session_stack(app->debugger), control.pane);
                    if ((row < 0 || row >= scroll.total) &&
                        tb_stack_page(tb_session_stack(app->debugger), control.pane, row < 0 ? -1 : 1)) {
                        row = row < 0 ? scroll.total - 1 : 0;
                    }
                }

                if (row < 0)
                    row = 0;

                if (row >= scroll.total)
                    row = scroll.total ? scroll.total - 1 : 0;

                pane->row[view] = row;
                if (row < scroll.offset) {
                    pane->scroll[view] = row;
                } else if (row >= scroll.offset + scroll.visible) {
                    pane->scroll[view] = row - scroll.visible + 1;
                }

                return;
            }

            scroll_body(app, control, key == KEY_UP ? -1 : key == KEY_DOWN ? 1 : key == KEY_PPAGE ? -5 : 5);
            return;
        }
    }

    if (special && (key == KEY_UP || key == KEY_LEFT || key == KEY_DOWN || key == KEY_RIGHT)) {
        if (((app->menu >= 0 && (control.kind == SHOW_VIEW || control.kind == PANE_ACTION)) ||
             (app->page == CONFIGURE && control.kind == FIELD)) &&
            (key == KEY_UP || key == KEY_DOWN)) {
            /* Scroll an adjacent menu item into view before the next paint. */
            int next = app->focus + (key == KEY_DOWN ? 1 : -1);
            if (next >= 0 && next < app->count && app->controls[next].kind == control.kind &&
                app->controls[next].pane == control.pane) {
                app->focus = next;
            } else {
                spatial_focus(app, (int)key);
            }
        } else {
            spatial_focus(app, (int)key);
        }
    }
}


static size_t symbol_ui_bytes(const App_t *app)
{
    /* Native consumers share these model allocations. Charge retained capacity
     * once, including existing rows, rather than excluding their bookkeeping. */
    return sizeof(app->symbols) + sizeof(app->input) + sizeof(TbSymbolPreparedFact_t *) +
           sizeof(app->transfer.destinations) + sizeof(app->transfer.native_definition) +
           sizeof(app->native_source) + sizeof(app->native_break_selected) + sizeof(app->native_break_page) +
           tb_variables_storage_bytes() + tb_memory_storage_bytes() +
           tb_code_storage_bytes() + tb_break_storage_bytes() +
           tb_setup_capture_native_storage_bytes() + sizeof(TbSetupNative_t *) +
           sizeof(app->setup_native_draft_revision) + sizeof(app->setup_native_revision);
}


static bool symbol_native_context(void *context, TbSymbolNativeContext_t *capture)
{
    const App_t *app = context;
    return app->debugger && tb_session_symbol_native_context(app->debugger, capture);
}


static void initialize_symbols(App_t *app)
{
    TbSymbolHelperConfig_t   config;
    TbSymbolArtifactConfig_t artifact_config;
    tb_symbol_helper_defaults(&config);
    tb_symbol_artifact_defaults(&artifact_config);
    if (!tb_symbol_helper_environment(&config) || !tb_symbol_artifact_environment(&artifact_config)) {
        status(app, "Symbol Engine unavailable: invalid startup resource configuration.");
        return;
    }
    app->symbols.cleanup_grace_ms = config.ready_ns / UINT64_C(1000000);
    if (tb_symbol_budget_init(&app->symbols.storage, config.frontend_bytes) &&
        tb_symbol_budget_reserve(&app->symbols.storage, symbol_ui_bytes(app))) {
        app->symbols.artifacts = tb_symbol_artifacts_create(artifact_config.file_bytes,
                                                           artifact_config.aggregate_bytes,
                                                           &app->symbols.identities, &app->symbols.storage);
        if (app->symbols.artifacts)
            app->symbols.helper = tb_symbol_helper_create(&config, &app->symbols.storage);
        if (app->symbols.helper)
            app->symbols.browser = tb_symbol_browser_create(app->symbols.helper, app->symbols.artifacts,
                &app->symbols.storage, artifact_config.file_bytes);
    }
    if (!app->symbols.browser)
        status(app, "Symbol Engine unavailable: frontend allocation budget exhausted.");
    else {
        if (!tb_symbol_browser_native_context(app->symbols.browser, symbol_native_context, app))
            status(app, "Native binding unavailable: proof ownership could not be allocated.");
        tb_break_native_adapter(tb_session_breakpoints(app->debugger),
            tb_symbol_native_break_adapter(app->symbols.browser));
    }
}


/* Closing keeps the supervisor and exact release consumers alive until all
 * backing cleanup has completed. Failure remains visible and charged through
 * process exit; it is never converted into a successful deletion claim. */
static bool shutdown_symbols(App_t *app)
{
    tb_symbol_prepared_release(app->transfer.native);
    app->transfer.native = NULL;
    tb_symbol_prepared_release(app->native_source.source);
    app->native_source.source = NULL;
    tb_setup_capture_native_clear(app->setup);
    if (!app->symbols.browser)
        return true;

    tb_symbol_browser_shutdown(app->symbols.browser);
    uint64_t started = tb_gdb_now_ms();
    while (!tb_symbol_browser_destroy(app->symbols.browser)) {
        (void)symbol_service(app);
        if (tb_gdb_now_ms() - started >= app->symbols.cleanup_grace_ms ||
            tb_symbol_helper_state(app->symbols.helper) == TB_SYMBOL_HELPER_UNAVAILABLE) {
            return false;
        }
        struct pollfd fds[2];
        size_t count = tb_symbol_helper_pollfds(app->symbols.helper, fds);
        (void)poll(fds, (nfds_t)count, tb_symbol_helper_timeout(app->symbols.helper, 1));
    }
    app->symbols.browser = NULL;

    return true;
}


static void initialize(App_t *app, bool demo)
{
    memset(app, 0, sizeof(*app));
    app->fullscreen_source = -1;
    app->content_pane      = -1;
    app->demo_mode         = demo;
    app->profiles          = tb_profiles_create();
    app->profile           = calloc(1, sizeof(*app->profile));
    app->session_profile   = calloc(1, sizeof(*app->session_profile));
    if (!app->profiles || !app->profile || !app->session_profile)
        app->quit = true;

    if (app->profile)
        tb_profile_defaults(app->profile, 0);

    app->debugger = tb_session_create();
    if (app->debugger == NULL)
        app->quit = true;

    app->keyboard_focus   = true;
    app->menu             = -1;
    app->drag             = -1;
    app->scroll_drag_pane = -1;

    tb_demo_init(&app->demo);
    tb_layout_init(&app->layout);
    app->layout.overlays       = true;
    app->forms[1].start_server = true;
    if (!demo && app->profiles) {
        bool loaded = tb_profiles_load(app->profiles);
        if (!loaded || tb_profiles_read_only(app->profiles))
            status(app, tb_profiles_error(app->profiles));
    }
    initialize_symbols(app);
}


int tb_tui_run(bool demo)
{
    const char *term = getenv("TERM");
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO) || term == NULL || term[0] == '\0' ||
        strcmp(term, "dumb") == 0) {
        fputs("the-bugger: an interactive terminal with a usable TERM is required.\n"
              "Run the-bugger --help or --version without a terminal.\n",
              stderr);
        return EXIT_FAILURE;
    }

    (void)setlocale(LC_ALL, "");
    interrupted = 0;

    const int        signals[] = {SIGINT, SIGTERM, SIGHUP};
    struct sigaction saved[3];
    struct sigaction action;

    memset(&action, 0, sizeof(action));
    action.sa_handler = handle_signal;
    (void)sigemptyset(&action.sa_mask);
    for (int i = 0; i < 3; ++i) {
        if (sigaction(signals[i], &action, &saved[i]) == -1) {
            for (int j = 0; j < i; ++j)
                (void)sigaction(signals[j], &saved[j], NULL);

            fputs("the-bugger: could not install terminal cleanup handlers.\n", stderr);
            return EXIT_FAILURE;
        }
    }

    /* Keep matching key/mouse capabilities; use RGB only when confirmed. */
    const char *description = tb_terminal_description();
    SCREEN     *screen      = tb_terminal_screen(description, stdout, stdin);

    if (screen == NULL && description)
        screen = tb_terminal_screen(NULL, stdout, stdin);

    int result = EXIT_FAILURE;
    if (screen == NULL) {
        fputs("the-bugger: terminal initialization failed; check TERM/terminfo.\n", stderr);
    } else {
        App_t app;
        initialize(&app, demo);
        if (!tb_preferences_load(&app.preferences))
            status(&app, app.preferences.error);

        apply_theme(&app, app.preferences.palette);
        /* Raw input also disables XON/XOFF, so Ctrl+Q reaches the application. */
        (void)raw();
        /* Keep Enter (CR) distinct from Ctrl+J (LF) in get_wch as well as termios. */
        (void)nonl();
        (void)noecho();
        WINDOW *input_window = newwin(1, 1, 0, 0);
        bool input_failed = !input_window;
        if (input_failed) {
            app.quit = true;
            input_window = stdscr;
        }
        app.input_window = input_window;
        (void)keypad(input_window, TRUE);
        (void)leaveok(input_window, TRUE);
        (void)wnoutrefresh(input_window);
        (void)define_key("\033[1;5D", CONTENT_LEFT);
        (void)define_key("\033[1;5B", CONTENT_DOWN);
        (void)define_key("\033[1;5A", CONTENT_UP);
        (void)define_key("\033[1;5C", CONTENT_RIGHT);
        (void)define_key("\033b", WORD_BACK);
        (void)define_key("\033f", WORD_FORWARD);
        (void)define_key("\0331", PEEK_FIRST);
        (void)define_key("\0332", PEEK_SECOND);
        (void)define_key("\0333", PEEK_THIRD);
        bool bracketed_paste = define_key("\033[200~", PASTE_BEGIN) != ERR;
        if (bracketed_paste) {
            (void)fputs("\033[?2004h", stdout);
            (void)fflush(stdout);
        }
        (void)set_escdelay(25);
        (void)mouseinterval(0);

        mmask_t supported = mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON3_PRESSED |
                                          BUTTON4_PRESSED | BUTTON5_PRESSED | REPORT_MOUSE_POSITION,
                                      NULL);
        /* ncurses' XM commonly enables click mode 1000 only, even when its
         * event mask accepts REPORT_MOUSE_POSITION. Ask xterm-compatible
         * terminals/tmux for held-button motion, and undo it on every exit. */
        const char *mouse_sequence = tigetstr("kmous");
        bool drag_reporting =
            (supported & REPORT_MOUSE_POSITION) != 0 && mouse_sequence != NULL &&
            mouse_sequence != (char *)-1 &&
            (strcmp(mouse_sequence, "\033[<") == 0 || strcmp(mouse_sequence, "\033[M") == 0);

        /* Compatible terminals ignore unknown private modes; modern terminals
         * and tmux hold partial frame output until the matching reset. */
        app.synchronized_output = drag_reporting;
        (void)typeahead(-1); /* Finish a frame even during a burst of mouse input. */
        (void)idlok(stdscr, FALSE);
        (void)idcok(stdscr, FALSE);
        if (drag_reporting) {
            (void)define_key("\033[<", SGR_MOUSE);
            (void)fputs("\033[?1006h\033[?1002h", stdout);
            (void)fflush(stdout);
        }

        if (supported == 0)
            status(&app, "Mouse unavailable: use Tab, arrows and Enter.");

        (void)wtimeout(input_window, 0);
        draw(&app);
        present(&app);

        uint64_t revision = app.debugger ? tb_session_revision(app.debugger) : 0;
        TbSessionState_e previous_state = app.debugger ? tb_session_state(app.debugger) : TB_SESSION_CLOSED;
        char previous_message[sizeof(app.status)] = "";
        if (app.debugger)
            (void)snprintf(previous_message, sizeof(previous_message), "%s",
                           tb_session_message(app.debugger));

        while (!app.quit) {
            TbSymbolHelperState_e symbol_state = tb_symbol_helper_state(app.symbols.helper);
            if (symbol_service(&app))
                draw(&app);
            if (symbol_state != tb_symbol_helper_state(app.symbols.helper) &&
                tb_symbol_helper_state(app.symbols.helper) == TB_SYMBOL_HELPER_UNAVAILABLE) {
                status(&app, tb_symbol_helper_error(app.symbols.helper));
            }
            if (interrupted != 0) {
                if (app.debugger)
                    tb_session_close(app.debugger);

                if (!app.debugger || !tb_session_active(app.debugger))
                    break;
            }

            if (app.debugger) {
                tb_session_pump(app.debugger, 0);

                const char *before_restore = tb_setup_restore_status(app.restoration);
                bool        before_active  = tb_setup_restore_active(app.restoration);

                tb_setup_restore_pump(app.restoration, app.setup, app.debugger);
                if (app.live && (before_restore != tb_setup_restore_status(app.restoration) ||
                                 before_active != tb_setup_restore_active(app.restoration))) {
                    draw(&app);
                }

                if (app.recent_pending) {
                    TbSessionState_e state = tb_session_state(app.debugger);
                    if (state == TB_SESSION_READY || state == TB_SESSION_STOPPED) {
                        app.recent_pending = false;
                        if (!tb_profiles_touch(app.profiles, app.profile->name)) {
                            status(&app, tb_profiles_error(app.profiles));
                            draw(&app);
                        }
                    } else if (state == TB_SESSION_FAILED || state == TB_SESSION_CLOSED) {
                        app.recent_pending = false;
                    }
                }

                uint64_t next = tb_session_revision(app.debugger);
                if (next != revision) {
                    revision = next;
                    TbSessionState_e state = tb_session_state(app.debugger);
                    const char *message = tb_session_message(app.debugger);
                    bool session_changed = state != previous_state || strcmp(message, previous_message) != 0;
                    previous_state = state;
                    (void)snprintf(previous_message, sizeof(previous_message), "%s", message);
                    if (app.live) {
                        if (app.page == WORKSPACE && session_changed)
                            status(&app, message);

                        draw(&app);
                    }
                }

                if (app.leave_session && !tb_session_active(app.debugger)) {
                    app.leave_session = false;
                    if (app.exit_after_close) {
                        app.quit = true;
                        continue;
                    }

                    app.live      = false;
                    app.previewed = false;

                    page(&app, LAUNCHER);
                    draw(&app);
                }
            }

            unsigned events = 0;
            uint64_t slice = tb_gdb_now_ms();
            while (!app.quit && interrupted == 0 && events < 32) {
                wint_t key;
                (void)untouchwin(input_window);
                int type = wget_wch(input_window, &key);
                if (type == ERR)
                    break;

                key_event(&app, key, type == KEY_CODE_YES);
                if (!app.quit && interrupted == 0 && !app.paste_active)
                    draw(&app);
                ++events;
                if (tb_gdb_now_ms() - slice >= 5)
                    break;
            }
            if (!app.quit && !app.paste_active)
                present(&app);
            if (events)
                continue;

            struct pollfd fds[8] = {
                {
                    STDIN_FILENO,
                    POLLIN,
                    0
                }
            };

            int    timeout = 100;
            nfds_t count   = 1;

            if (app.debugger) {
                count   += (nfds_t)tb_session_pollfds(app.debugger, fds + 1);
                timeout  = tb_session_timeout(app.debugger, 100);
            }
            count += (nfds_t)tb_symbol_helper_pollfds(app.symbols.helper, fds + count);
            timeout = tb_symbol_helper_timeout(app.symbols.helper, timeout);
            if (tb_symbol_browser_pending(app.symbols.browser) && timeout > 5)
                timeout = 5;

            if (poll(fds, count, timeout) < 0 && errno != EINTR)
                interrupted = SIGTERM;
        }

        frame_display_clear(&app);
        for (size_t i = 0; i < TB_MAX_PANES; ++i) {
            if (app.symbols.panes[i])
                app.symbols.panes[i]->watch_pending = false;
        }
        bool debugger_cleaned = app.debugger != NULL;
        if (app.debugger) {
            tb_session_close(app.debugger);
            while (tb_session_active(app.debugger)) {
                tb_session_pump(app.debugger, 20);
                (void)symbol_service(&app);
            }
            debugger_cleaned = tb_session_destroy(app.debugger);
            if (debugger_cleaned)
                app.debugger = NULL;
            app.live = false;
        }
        bool symbol_cleaned = shutdown_symbols(&app);
        char pending_storage[128] = "";
        if (!symbol_cleaned) {
            (void)snprintf(pending_storage, sizeof(pending_storage), "%s",
                tb_symbol_browser_storage(app.symbols.browser));
        }
        tb_symbol_helper_close(app.symbols.helper);
        uint64_t symbol_close_started = tb_gdb_now_ms();
        while (!tb_symbol_helper_destroy(app.symbols.helper)) {
            if (app.symbols.browser) {
                tb_symbol_helper_pump_with_release(app.symbols.helper, tb_symbol_browser_receive,
                    tb_symbol_browser_released, app.symbols.browser);
                (void)tb_symbol_browser_step(app.symbols.browser);
            } else {
                tb_symbol_helper_pump(app.symbols.helper, NULL, NULL);
            }
            if (tb_gdb_now_ms() - symbol_close_started >= app.symbols.cleanup_grace_ms) {
                symbol_cleaned = false;
                break;
            }
            struct pollfd fds[2];
            size_t count = tb_symbol_helper_pollfds(app.symbols.helper, fds);
            (void)poll(fds, (nfds_t)count, tb_symbol_helper_timeout(app.symbols.helper, 20));
        }
        tb_setup_capture_destroy(app.setup);
        app.setup = NULL;
        free(app.setup_native_review);
        app.setup_native_review = NULL;
        free(app.setup_review);
        app.setup_review = NULL;
        free(app.restore_definition);
        app.restore_definition = NULL;

        if (symbol_cleaned) {
            (void)tb_symbol_artifacts_destroy(app.symbols.artifacts);
            for (size_t i = 0; i < TB_MAX_PANES; ++i) {
                if (app.symbols.panes[i]) {
                    free(app.symbols.panes[i]);
                    (void)tb_symbol_budget_release(&app.symbols.storage, sizeof(SymbolPane_t));
                }
            }
            if (app.symbols.storage.limit)
                (void)tb_symbol_budget_release(&app.symbols.storage, symbol_ui_bytes(&app));
        }

        if (bracketed_paste)
            (void)fputs("\033[?2004l", stdout);
        if (drag_reporting)
            (void)fputs("\033[?1002l\033[?1006l", stdout);

        if (input_window != stdscr)
            (void)delwin(input_window);
        (void)mousemask(0, NULL);
        (void)curs_set(1);
        (void)endwin();
        delscreen(screen);
        result = input_failed || !symbol_cleaned || !app.profile || !app.profiles ||
            !debugger_cleaned || !app.session_profile
            ? EXIT_FAILURE
            : interrupted == 0 ? EXIT_SUCCESS
            : 128 + interrupted;
        if (!symbol_cleaned) {
            (void)fprintf(stderr, "the-bugger: Symbol Engine cleanup unconfirmed; retained namespace: %s\n",
                *pending_storage ? pending_storage : "unavailable");
        }
        free(app.server_plan);
        free(app.catalog);
        tb_profiles_destroy(app.profiles);
        free(app.profile);
        free(app.session_profile);
        free(app.review_paths);
        free(app.setup_review_connection);
        free(app.restore_connection);
        tb_setup_restore_destroy(app.restoration);
    }

    for (int i = 0; i < 3; ++i)
        (void)sigaction(signals[i], &saved[i], NULL);

    return result;
}
