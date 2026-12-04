#include "model/variables.h"
#include "model/code.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    VAR_NAMES = 9601,
    VAR_CREATE,
    VAR_CHILDREN,
    VAR_FORMAT,
    VAR_DELETE,
    VAR_PRUNE,
    VAR_EDIT_ATTRIBUTES,
    VAR_EDIT_PATH,
    VAR_EDIT_ADDRESS,
    VAR_EDIT_SIZE,
    VAR_EDIT_ASSIGN,
    OWNED_MAX = 128
};

typedef struct {
    TbVariable_t      row;
    TbNativeWatch_t   *native;
    uint64_t          native_revision;
    char              object[256];
    char              expression[256];
    char              canonical[512];
    char              baseline[512];
    char              key[512];
    int               parent;
    bool              used;
    bool              wanted;
    bool              read;
    bool              expand;
    bool              evaluate;
    bool              evaluate_explicit;
    bool              failed;
    bool              canonical_ok;
    bool              baseline_ok;
    TbGdbGeneration_t sampled;
    uint64_t          identity;
} Node_t;

typedef struct {
    Node_t nodes[TB_VARIABLE_NODES];
    int    order[TB_VARIABLE_NODES];
    size_t count;
    bool   visible;
    bool   names_ready;
    bool   names_failed;
    bool   limited;
    char   error[192];
    struct {
        char key[512];
        char type[192];
        char value[512];
    } previous[TB_VARIABLE_NODES];
    size_t previous_count;
} Tree_t;

typedef struct {
    char name[64];
    bool retired;
    bool possible;
} Owned_t;

struct tb_variables {
    TbGdb_t                  *gdb;
    TbContext_t              *context;
    Tree_t                    trees[TB_VARIABLE_VIEWS];
    Owned_t                   owned[OWNED_MAX];
    size_t                    owned_count;
    TbGdbGeneration_t         generation;
    TbGdbGeneration_t         request_generation;
    char                      thread[32];
    char                      function[160];
    int                       frame;
    unsigned                  job;
    int                       view;
    int                       node;
    size_t                    deletion;
    bool                      waiting;
    bool                      cleanup_failed;
    char                      prune[256];
    uint64_t                  serial;
    uint64_t                  revision;
    TbNativeWatchAdapter_t    native_adapter;
    tb_variable_authorize_fn  authorize;
    void                     *authorize_user;
    TbVariableRegion_t        regions[TB_MEMORY_REGIONS];
    size_t                    region_count;
    TbVariableEditState_e     edit_state;
    int                       edit_view;
    int                       edit_node;
    unsigned                  edit_phase;
    unsigned                  edit_bytes;
    unsigned                  edit_bits;
    bool                      edit_signed;
    bool                      edit_bool;
    bool                      edit_complete;
    bool                      edit_unresolved;
    bool                      edit_dispatched;
    bool                      octets;
    char                      edit_object[256];
    char                      edit_key[512];
    char                      edit_thread[32];
    int                       edit_frame;
    uint64_t                  edit_address;
    uint64_t                  regions_epoch;
    uint64_t                  edit_regions_epoch;
    char                      edit_path[512];
    char                      edit_value[128];
    char                      edit_old[512];
    char                      edit_type[192];
    char                      edit_error[192];
    TbGdbGeneration_t         edit_generation;
};

static bool native_busy(const TbVariables_t *variables)
{
    const Tree_t *tree = &variables->trees[TB_VARIABLE_WATCHES];
    for (size_t i = 0; i < TB_VARIABLE_NODES; ++i) {
        if (tree->nodes[i].used && tb_native_watch_busy(tree->nodes[i].native))
            return true;
    }

    return false;
}


static Node_t *native_edit_node(TbVariables_t *variables)
{
    if (variables->edit_view != TB_VARIABLE_WATCHES || variables->edit_node < 0 ||
        variables->edit_node >= TB_VARIABLE_NODES)
        return NULL;
    Node_t *node = &variables->trees[TB_VARIABLE_WATCHES].nodes[variables->edit_node];

    return node->used && node->native ? node : NULL;
}


static void native_sync(TbVariables_t *variables, Node_t *node)
{
    TbNativeWatchView_t view;
    if (!node->native || !tb_native_watch_view(node->native, &view))
        return;

    const char *value = view.raw_bytes ? view.value : "Unread native object";
    char display[sizeof(node->row.value)];
    size_t length = strlen(value);
    bool limited = length >= sizeof(display);
    size_t copied = limited ? sizeof(display) - 4 : length;
    memcpy(display, value, copied);
    if (limited)
        memcpy(display + copied, "...", 4);
    else
        display[copied] = 0;
    uint64_t revision = tb_native_watch_revision(node->native);
    if (revision != node->native_revision || strcmp(node->row.value, display) != 0 ||
        strcmp(node->row.type, view.type) != 0 || node->row.fresh != view.fresh ||
        node->row.changed != view.changed || node->row.available != (view.raw_bytes != 0))
        ++variables->revision;
    node->native_revision = revision;
    node->row.limited = limited;
    memcpy(node->row.value, display, strlen(display) + 1);
    (void)snprintf(node->row.type, sizeof(node->row.type), "%s", view.type);
    node->row.native    = true;
    node->row.fresh     = view.fresh;
    node->row.changed   = view.changed;
    node->row.available = view.raw_bytes != 0;
    node->sampled = variables->generation;
    if (native_edit_node(variables) == node) {
        variables->edit_state = view.edit == TB_NATIVE_EDIT_REVIEW ? TB_VARIABLE_EDIT_READY
                                : view.edit == TB_NATIVE_EDIT_PENDING ? TB_VARIABLE_EDIT_PENDING
                                : view.edit == TB_NATIVE_EDIT_ACKNOWLEDGED ? TB_VARIABLE_EDIT_ACKNOWLEDGED
                                : view.edit == TB_NATIVE_EDIT_UNCERTAIN ? TB_VARIABLE_EDIT_UNCERTAIN
                                : TB_VARIABLE_EDIT_NONE;
        (void)snprintf(variables->edit_error, sizeof(variables->edit_error), "%s", view.error);
    }
}


static void native_release(TbVariables_t *variables)
{
    Tree_t *tree = &variables->trees[TB_VARIABLE_WATCHES];
    for (size_t i = 0; i < TB_VARIABLE_NODES; ++i) {
        if (tree->nodes[i].native && tb_native_watch_destroy(tree->nodes[i].native))
            tree->nodes[i].native = NULL;
    }
}


static bool same(TbGdbGeneration_t a, TbGdbGeneration_t b)
{
    return a.session == b.session && a.stop == b.stop && a.context == b.context;
}


static bool text(char *out, size_t size, const TbMiValue_t *value)
{
    out[0] = 0;
    if (!value || value->type != TB_MI_STRING)
        return false;

    tb_code_safe(out, size, value->string.data, value->string.length);

    return value->string.length < size && strlen(out) == value->string.length;
}


static unsigned number(const TbMiValue_t *v)
{
    unsigned n = 0;

    if (!v || v->type != TB_MI_STRING || !v->string.length)
        return 0;

    for (size_t i = 0; i < v->string.length; ++i) {
        unsigned char c = (unsigned char)v->string.data[i];

        if (c < '0' || c > '9' || n > (UINT_MAX - (unsigned)(c - '0')) / 10)
            return UINT_MAX;

        n = n * 10 + c - '0';
    }

    return n;
}


static void walk(Tree_t *t, int parent)
{
    for (int i = 0; i < TB_VARIABLE_NODES; ++i) {
        Node_t *n = &t->nodes[i];

        if (!n->used || n->parent != parent)
            continue;

        t->order[t->count++] = i;
        if (n->row.expanded)
            walk(t, i);
    }
}


static void order(Tree_t *t)
{
    t->count = 0;
    walk(t, -1);
}


static Node_t *at(TbVariables_t *v, TbVariableView_e view, size_t row)
{
    if (view < 0 || view >= TB_VARIABLE_VIEWS || row >= v->trees[view].count)
        return NULL;

    return &v->trees[view].nodes[v->trees[view].order[row]];
}


static void children_remove(Tree_t *t, int parent)
{
    for (int i = 0; i < TB_VARIABLE_NODES; ++i) {
        if (!t->nodes[i].used || t->nodes[i].parent != parent)
            continue;

        children_remove(t, i);
        memset(&t->nodes[i], 0, sizeof(t->nodes[i]));
    }
    t->nodes[parent].row.expanded = false;
    t->nodes[parent].expand = false;
    order(t);
}


static int allocate(Tree_t *t, int parent)
{
    unsigned roots = 0;

    for (int i = 0; i < TB_VARIABLE_NODES; ++i)
        roots += t->nodes[i].used && t->nodes[i].parent == -1;

    if (parent < 0 && roots >= TB_VARIABLE_ROOTS) {
        t->limited = true;
        return -1;
    }

    for (int i = 0; i < TB_VARIABLE_NODES; ++i) {
        if (t->nodes[i].used)
            continue;

        Node_t *n = &t->nodes[i];
        memset(n, 0, sizeof(*n));
        n->used = true;
        n->parent    = parent;
        n->row.depth = parent < 0 ? 0 : t->nodes[parent].row.depth + 1;
        (void)snprintf(n->row.value, sizeof(n->row.value), "Read required");
        return i;
    }
    t->limited = true;

    return -1;
}


static void retire(TbVariables_t *v, const char *object)
{
    for (size_t i = 0; i < v->owned_count; ++i) {
        if (strcmp(v->owned[i].name, object) == 0)
            v->owned[i].retired = true;
    }
}


static bool stopped(const TbVariables_t *v)
{
    const TbContextSnapshot_t *s = tb_context_snapshot(v->context);

    return tb_gdb_state(v->gdb) == TB_GDB_STOPPED && s->ready && !s->stale &&
           same(v->generation, s->generation);
}


static bool edit_type(TbVariables_t *v, const char *type)
{
    /* Only builtin integer types with unambiguous signedness. Width comes from
     * the target sizeof reply, never the frontend ABI or a substring match. */
    if (!type)
        return false;

    while (!strncmp(type, "volatile ", 9))
        type += 9;

    static const char *const signed_types[] = {
        "signed char",
        "short",
        "short int",
        "signed short",
        "signed short int",
        "int",
        "signed",
        "signed int",
        "long",
        "long int",
        "signed long",
        "signed long int",
        "long long",
        "long long int",
        "signed long long",
        "signed long long int"
    };

    static const char *const unsigned_types[] = {
        "unsigned char",
        "unsigned short",
        "unsigned short int",
        "unsigned",
        "unsigned int",
        "unsigned long",
        "unsigned long int",
        "unsigned long long",
        "unsigned long long int"
    };

    v->edit_bool = !strcmp(type, "bool") || !strcmp(type, "_Bool");
    v->edit_bits = 0;
    if (v->edit_bool) {
        v->edit_signed = false;
        return true;
    }

    for (size_t i = 0; i < sizeof(signed_types) / sizeof(*signed_types); ++i) {
        if (!strcmp(type, signed_types[i])) {
            v->edit_signed = true;
            return true;
        }
    }

    for (size_t i = 0; i < sizeof(unsigned_types) / sizeof(*unsigned_types); ++i) {
        if (!strcmp(type, unsigned_types[i])) {
            v->edit_signed = false;
            return true;
        }
    }

    return false;
}


static bool edit_path_safe(const char *path)
{
    /* GDB may parenthesize a fixed array/member path. Pointer dereferences,
     * operators, casts and calls do not establish a fixed destination. */
    char   plain[512];
    size_t used  = 0;
    int    depth = 0;

    for (const char *p = path; *p; ++p) {
        if (*p == '(') {
            if (used && (isalnum((unsigned char)plain[used - 1]) || plain[used - 1] == '_' ||
                         plain[used - 1] == ']')) {
                return false;
            }
            ++depth;
            continue;
        }
        if (*p == ')') {
            if (--depth < 0)
                return false;

            continue;
        }
        if (!(isalnum((unsigned char)*p) || *p == '_' || *p == '.' || *p == '[' || *p == ']'))
            return false;

        if (used + 1 == sizeof(plain))
            return false;

        plain[used++] = *p;
    }

    plain[used] = 0;

    return depth == 0 && used && plain[0] != '[' && tb_memory_expression(plain);
}


static bool decimal_value(const char *input, bool is_bool, bool is_signed, unsigned bits, char *out,
                          size_t capacity)
{
    if (!input || !*input || !bits || bits > 64)
        return false;

    while (isspace((unsigned char)*input))
        ++input;

    size_t length = strlen(input);

    while (length && isspace((unsigned char)input[length - 1]))
        --length;

    if (!length || length >= 128)
        return false;

    char copy[128];
    memcpy(copy, input, length);
    copy[length] = 0;

    if (is_bool) {
        if (!strcmp(copy, "true") || !strcmp(copy, "1")) {
            (void)snprintf(out, capacity, "1");
            return true;
        }
        if (!strcmp(copy, "false") || !strcmp(copy, "0")) {
            (void)snprintf(out, capacity, "0");
            return true;
        }
        return false;
    }

    char *end = NULL;

    errno = 0;
    if (is_signed) {
        long long value = strtoll(copy, &end, 0);

        if (errno || end == copy || *end ||
            (bits < 64 && (value < -(long long)(UINT64_C(1) << (bits - 1)) ||
                           value >= (long long)(UINT64_C(1) << (bits - 1))))) {
            return false;
        }
        (void)snprintf(out, capacity, "%lld", value);
    } else {
        if (*copy == '-')
            return false;

        unsigned long long value = strtoull(copy, &end, 0);

        if (errno || end == copy || *end || (bits < 64 && value > (1ULL << bits) - 1ULL))
            return false;

        (void)snprintf(out, capacity, "%llu", value);
    }

    return true;
}


static bool mi_number(const TbMiValue_t *value, uint64_t *out)
{
    if (!value || value->type != TB_MI_STRING || !value->string.length)
        return false;

    char text[96];

    if (value->string.length >= sizeof(text))
        return false;

    memcpy(text, value->string.data, value->string.length);
    text[value->string.length] = 0;

    char *end = NULL;
    errno = 0;
    unsigned long long number = strtoull(text, &end, 0);

    if (errno || end == text || *end || number > UINT64_MAX)
        return false;

    *out = (uint64_t)number;
    return true;
}


size_t tb_variables_storage_bytes(void)
{
    return sizeof(TbVariables_t);
}


TbVariables_t *tb_variables_create(TbGdb_t *gdb, TbContext_t *context)
{
    TbVariables_t *v = calloc(1, sizeof(*v));

    if (v) {
        v->gdb       = gdb;
        v->context   = context;
        v->frame     = -1;
        v->edit_view = v->edit_node = -1;
    }

    return v;
}


void tb_variables_destroy(TbVariables_t *v)
{
    native_release(v);
    free(v);
}


void tb_variables_reset(TbVariables_t *v)
{
    /* Session owner calls reset only after the previous GDB has exited. Native
     * artifact intent is independent of that process; all live authority expires. */
    struct {
        TbNativeWatch_t *watch;
        uint64_t         identity;
        TbVariableFormat_e format;
        char             name[256];
    } saved[TB_VARIABLE_ROOTS];
    size_t saved_count = 0;
    Tree_t *watches = &v->trees[TB_VARIABLE_WATCHES];
    for (size_t i = 0; i < watches->count && saved_count < TB_VARIABLE_ROOTS; ++i) {
        Node_t *node = &watches->nodes[watches->order[i]];
        if (!node->native || !tb_native_watch_reset(node->native))
            continue;
        saved[saved_count].watch = node->native;
        saved[saved_count].identity = node->identity;
        saved[saved_count].format = node->row.format;
        memcpy(saved[saved_count].name, node->row.name, sizeof(node->row.name));
        ++saved_count;
    }
    TbGdb_t                  *gdb       = v->gdb;
    TbContext_t              *context   = v->context;
    uint64_t                  revision  = v->revision, serial = v->serial;
    tb_variable_authorize_fn  authorize = v->authorize;
    void                     *user      = v->authorize_user;

    memset(v, 0, sizeof(*v));
    v->gdb            = gdb;
    v->context        = context;
    v->frame          = -1;
    v->edit_view      = v->edit_node = -1;
    v->revision       = revision + 1;
    v->serial         = serial;
    v->authorize      = authorize;
    v->authorize_user = user;
    watches = &v->trees[TB_VARIABLE_WATCHES];
    for (size_t i = 0; i < saved_count; ++i) {
        int index = allocate(watches, -1);
        if (index < 0)
            break;
        Node_t *node = &watches->nodes[index];
        node->native = saved[i].watch;
        node->identity = saved[i].identity;
        node->row.format = saved[i].format;
        memcpy(node->row.name, saved[i].name, sizeof(node->row.name));
        (void)snprintf(node->key, sizeof(node->key), "n:%llu", (unsigned long long)node->identity);
        native_sync(v, node);
    }
    order(watches);
}


void tb_variables_authorizer(TbVariables_t *v, tb_variable_authorize_fn authorize, void *user)
{
    v->authorize      = authorize;
    v->authorize_user = user;
}


void tb_variables_target(TbVariables_t *v, bool octets)
{
    v->octets = octets;
}


void tb_variables_regions(TbVariables_t *v, const TbVariableRegion_t *regions, size_t count)
{
    ++v->regions_epoch;

    if (v->edit_state == TB_VARIABLE_EDIT_PENDING && v->edit_dispatched)
        tb_gdb_context_changed(v->gdb);

    if (v->edit_state == TB_VARIABLE_EDIT_READY || v->edit_state == TB_VARIABLE_EDIT_PROBING ||
        (v->edit_state == TB_VARIABLE_EDIT_PENDING && !v->edit_dispatched)) {
        v->edit_state = TB_VARIABLE_EDIT_NONE;
        v->edit_phase = 0;
        (void)snprintf(v->edit_error, sizeof(v->edit_error),
                       "RAM evidence changed; destination proof expired. Review a new edit.");
    }
    ++v->revision;
    v->region_count = 0;
    /* Truncated or malformed policy must not accidentally omit a deny overlay. */
    if (count > TB_MEMORY_REGIONS || (count && !regions))
        return;

    for (size_t i = 0; i < count; ++i) {
        if (regions[i].end <= regions[i].begin || regions[i].kind < TB_VARIABLE_UNKNOWN ||
            regions[i].kind > TB_VARIABLE_SIDE_EFFECT) {
            return;
        }
        for (size_t j = 0; j < i; ++j) {
            if (regions[i].kind == TB_VARIABLE_ORDINARY && regions[j].kind == TB_VARIABLE_ORDINARY &&
                regions[i].begin < regions[j].end && regions[j].begin < regions[i].end &&
                regions[i].writable != regions[j].writable) {
                return;
            }
        }
    }

    if (count)
        memcpy(v->regions, regions, count * sizeof(*regions));

    v->region_count = count;
}


void tb_variables_visible(TbVariables_t *v, bool locals, bool watches)
{
    v->trees[0].visible = locals;
    v->trees[1].visible = watches;
    tb_context_variables(v->context, locals || watches);
}


void tb_variables_begin(TbVariables_t *v)
{
    for (int j = 0; j < TB_VARIABLE_VIEWS; ++j) {
        for (int i = 0; i < TB_VARIABLE_NODES; ++i)
            v->trees[j].nodes[i].wanted = false;
    }
}


void tb_variables_want(TbVariables_t *v, TbVariableView_e view, size_t first, size_t count)
{
    if (view < 0 || view >= TB_VARIABLE_VIEWS)
        return;

    for (size_t i = first; count && i < v->trees[view].count; ++i, --count)
        v->trees[view].nodes[v->trees[view].order[i]].wanted = true;
}


size_t tb_variables_count(const TbVariables_t *v, TbVariableView_e view)
{
    return view >= 0 && view < TB_VARIABLE_VIEWS ? v->trees[view].count : 0;
}


const TbVariable_t *tb_variables_row(const TbVariables_t *v, TbVariableView_e view, size_t row)
{
    if (view < 0 || view >= TB_VARIABLE_VIEWS || row >= v->trees[view].count)
        return NULL;

    return &v->trees[view].nodes[v->trees[view].order[row]].row;
}


bool tb_variables_settled(const TbVariables_t *v, TbVariableView_e view)
{
    if (view < 0 || view >= TB_VARIABLE_VIEWS || !stopped(v))
        return false;

    const Tree_t *t = &v->trees[view];

    return (v->cleanup_failed || *t->error || view != TB_VARIABLE_LOCALS || t->names_ready ||
            t->names_failed) &&
           (!v->waiting || v->view != (int)view) && !native_busy(v);
}


bool tb_variables_stale(const TbVariables_t *v, TbVariableView_e view)
{
    if (view < 0 || view >= TB_VARIABLE_VIEWS || !stopped(v))
        return true;

    const Tree_t *t = &v->trees[view];

    for (size_t i = 0; i < t->count; ++i) {
        const Node_t *n = &t->nodes[t->order[i]];

        if (!n->row.fresh || n->row.format_pending || !same(n->sampled, v->generation))
            return true;
    }

    return false;
}


const char *tb_variables_error(const TbVariables_t *v, TbVariableView_e view)
{
    return view >= 0 && view < TB_VARIABLE_VIEWS ? v->trees[view].error : "Invalid variable view";
}


bool tb_variables_limited(const TbVariables_t *v, TbVariableView_e view)
{
    return view >= 0 && view < TB_VARIABLE_VIEWS && v->trees[view].limited;
}


const char *tb_variables_format_name(TbVariableFormat_e format)
{
    static const char *const names[] = {"Natural", "Hex", "Decimal", "Octal", "Binary"};

    return format >= 0 && format < TB_VARIABLE_FORMATS ? names[format] : "Unknown";
}


uint64_t tb_variables_revision(const TbVariables_t *v)
{
    return v->revision;
}


bool tb_variables_expression(TbVariableView_e view, const TbVariables_t *v, size_t row,
                              char *expression, size_t capacity)
{
    if (!v || !expression || !capacity || view < 0 || view >= TB_VARIABLE_VIEWS)
        return false;

    const Tree_t *tree = &v->trees[view];
    if (row >= tree->count)
        return false;

    const Node_t *node = &tree->nodes[tree->order[row]];
    size_t        size = strlen(node->expression);
    if (node->native || node->parent >= 0 || !tb_memory_expression(node->expression) || size >= capacity)
        return false;

    memcpy(expression, node->expression, size + 1);

    return true;
}


bool tb_variables_read(TbVariables_t *v, TbVariableView_e view, size_t row)
{
    Node_t *n = at(v, view, row);

    if (!n || !stopped(v) || v->waiting || native_busy(v) || *v->prune)
        return false;
    if (n->native) {
        bool accepted = tb_native_watch_read(n->native);
        native_sync(v, n);
        ++v->revision;
        return accepted;
    }

    Tree_t *t = &v->trees[view];

    while (n->parent >= 0)
        n = &t->nodes[n->parent];
    if (!tb_memory_expression(n->expression)) {
        (void)snprintf(t->error, sizeof(t->error),
                       "Unsupported saved expression; remove it and add a supported Watch.");
        return false;
    }
    retire(v, n->object);
    n->object[0] = 0;
    children_remove(t, (int)(n - t->nodes));
    n->read = true;
    n->failed = false;
    n->row.fresh = false;
    t->error[0] = 0;
    v->cleanup_failed = false;
    ++v->revision;

    return true;
}


bool tb_variables_toggle(TbVariables_t *v, TbVariableView_e view, size_t row)
{
    Node_t *n = at(v, view, row);

    if (!n || !stopped(v) || v->waiting || *v->prune)
        return false;

    Tree_t *t = &v->trees[view];

    if (!n->row.fresh || !*n->object)
        return false;

    if (!n->row.children || n->row.depth >= TB_VARIABLE_DEPTH)
        return false;

    t->error[0] = 0;
    if (n->row.expanded) {
        (void)snprintf(v->prune, sizeof(v->prune), "%s", n->object);
        children_remove(t, (int)(n - t->nodes));
    } else {
        n->expand = true;
        n->failed = false;
    }
    ++v->revision;

    return true;
}


/* Row identifies the parent; direction is a signed paging action. */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
bool tb_variables_page(TbVariables_t *v, TbVariableView_e view, size_t row, int direction)
{
    Node_t *n = at(v, view, row);

    if (!n || !stopped(v) || v->waiting || *v->prune)
        return false;

    Tree_t *t = &v->trees[view];

    if (!n->row.expanded && n->parent >= 0)
        n = &t->nodes[n->parent];
    if (!*n->object || !n->row.fresh || !n->row.children)
        return false;

    t->error[0] = 0;
    if (direction < 0) {
        if (!n->row.first)
            return false;

        n->row.first -= TB_VARIABLE_CHILDREN;
    } else {
        if (n->row.first > UINT_MAX - TB_VARIABLE_CHILDREN ||
            n->row.first + TB_VARIABLE_CHILDREN >= n->row.children) {
            return false;
        }
        n->row.first += TB_VARIABLE_CHILDREN;
    }

    (void)snprintf(v->prune, sizeof(v->prune), "%s", n->object);
    children_remove(t, (int)(n - t->nodes));
    n->expand = true;
    n->failed = false;
    ++v->revision;

    return true;
}


bool tb_variables_format(TbVariables_t *v, TbVariableView_e view, size_t row)
{
    Node_t *n = at(v, view, row);

    if (n && n->native) {
        static const unsigned bases[] = {0, 16, 10, 8, 2};
        TbVariableFormat_e next = (TbVariableFormat_e)((n->row.format + 1) % TB_VARIABLE_FORMATS);
        if (!tb_native_watch_format(n->native, bases[next]))
            return false;
        n->row.format = next;
        native_sync(v, n);
        ++v->revision;
        return true;
    }
    if (!n || !stopped(v) || v->waiting || !n->row.fresh || !*n->object)
        return false;

    n->row.format           = (TbVariableFormat_e)((n->row.format + 1) % TB_VARIABLE_FORMATS);
    v->trees[view].error[0] = 0;
    n->evaluate = n->evaluate_explicit = true;
    n->row.format_pending = true;
    n->failed = false;
    ++v->revision;

    return true;
}


static bool watch_definition(TbVariables_t *v, const char *expression, bool restored)
{
    Tree_t *t = &v->trees[TB_VARIABLE_WATCHES];

    if (!expression || !*expression || strlen(expression) >= sizeof(t->nodes[0].expression) ||
        (!restored && !tb_memory_expression(expression))) {
        (void)snprintf(
            t->error, sizeof(t->error),
            "Use a name, member, constant index or simple offset; calls and mutations are rejected.");
        return false;
    }

    if (v->waiting) {
        (void)snprintf(t->error, sizeof(t->error), "Wait for the current variable operation.");
        return false;
    }

    int i = allocate(t, -1);

    if (i < 0) {
        (void)snprintf(t->error, sizeof(t->error),
                       "Watch/node limit reached (64 roots, 256 rows); collapse children or remove a watch.");
        return false;
    }

    Node_t *n = &t->nodes[i];
    (void)snprintf(n->row.name, sizeof(n->row.name), "%s", expression);
    (void)snprintf(n->expression, sizeof(n->expression), "%s", expression);
    n->identity = ++v->serial;
    (void)snprintf(n->key, sizeof(n->key), "w:%llu", (unsigned long long)n->identity);
    /* Adding a name does not grant a value read; Read is an explicit action. */
    order(t);
    t->error[0] = 0;
    ++v->revision;

    return true;
}


bool tb_variables_native_watch(TbVariables_t *v, TbSymbolPreparedFact_t *fact, const char *display_label)
{
    if (!v || !display_label || !*display_label ||
        strlen(display_label) >= sizeof(v->trees[0].nodes[0].row.name) ||
        v->waiting || native_busy(v) || v->serial == UINT64_MAX)
        return false;
    TbNativeWatch_t *watch = tb_native_watch_create(v->gdb, v->context, fact, v->native_adapter);
    if (!watch)
        return false;
    Tree_t *tree = &v->trees[TB_VARIABLE_WATCHES];
    int index = allocate(tree, -1);
    if (index < 0) {
        (void)tb_native_watch_destroy(watch);
        return false;
    }
    Node_t *node = &tree->nodes[index];
    node->native = watch;
    node->identity = ++v->serial;
    (void)snprintf(node->row.name, sizeof(node->row.name), "%s", display_label);
    (void)snprintf(node->key, sizeof(node->key), "n:%llu", (unsigned long long)node->identity);
    native_sync(v, node);
    order(tree);
    ++v->revision;

    return true;
}


bool tb_variables_native_restore(TbVariables_t *variables, TbSymbolPreparedFact_t *fact,
    const char *label, TbVariableFormat_e format, uint64_t *identity)
{
    if (!identity || format < 0 || format >= TB_VARIABLE_FORMATS ||
        !tb_variables_native_watch(variables, fact, label))
        return false;

    static const unsigned bases[] = {0, 16, 10, 8, 2};
    Tree_t *tree = &variables->trees[TB_VARIABLE_WATCHES];
    for (size_t i = 0; i < TB_VARIABLE_NODES; ++i) {
        Node_t *node = &tree->nodes[i];
        if (node->used && node->native && node->identity == variables->serial) {
            if (!tb_native_watch_format(node->native, bases[format])) {
                (void)tb_variables_remove_definition(variables, node->identity);
                return false;
            }
            node->row.format = format;
            *identity = node->identity;
            ++variables->revision;
            return true;
        }
    }
    return false;
}


void tb_variables_native_adapter(TbVariables_t *v, TbNativeWatchAdapter_t adapter)
{
    if (!v)
        return;
    v->native_adapter = adapter;
    Tree_t *tree = &v->trees[TB_VARIABLE_WATCHES];
    for (size_t i = 0; i < TB_VARIABLE_NODES; ++i) {
        if (tree->nodes[i].used && tree->nodes[i].native) {
            tb_native_watch_adapter(tree->nodes[i].native, adapter);
            native_sync(v, &tree->nodes[i]);
        }
    }
    ++v->revision;
}


const char *tb_variables_native_status(const TbVariables_t *variables, size_t row)
{
    static const char unavailable[] = "No selected native Watch.";
    if (!variables || row >= variables->trees[TB_VARIABLE_WATCHES].count)
        return unavailable;
    const Tree_t *tree = &variables->trees[TB_VARIABLE_WATCHES];
    const Node_t *node = &tree->nodes[tree->order[row]];
    return node->native ? tb_native_watch_error(node->native) : unavailable;
}


const char *tb_variables_native_unavailable(const TbVariables_t *variables, size_t row)
{
    if (!variables || row >= variables->trees[TB_VARIABLE_WATCHES].count)
        return "Select a native Watch.";
    const Tree_t *tree = &variables->trees[TB_VARIABLE_WATCHES];
    const Node_t *node = &tree->nodes[tree->order[row]];

    return tb_native_watch_unavailable(node->native);
}


bool tb_variables_native_sample(const TbVariables_t *variables, size_t row,
    TbNativeWatchView_t *sample, TbSymbolPreparedView_t *intent)
{
    if (!variables || row >= variables->trees[TB_VARIABLE_WATCHES].count)
        return false;
    const Tree_t *tree = &variables->trees[TB_VARIABLE_WATCHES];
    const Node_t *node = &tree->nodes[tree->order[row]];

    return tb_native_watch_view(node->native, sample) && tb_native_watch_identity(node->native, intent);
}


bool tb_variables_watch(TbVariables_t *v, const char *expression)
{
    return watch_definition(v, expression, false);
}


bool tb_variables_restore_watch(TbVariables_t *v, const char *expression, TbVariableFormat_e format)
{
    if (format < 0 || format >= TB_VARIABLE_FORMATS || !watch_definition(v, expression, true))
        return false;

    Tree_t *t = &v->trees[TB_VARIABLE_WATCHES];

    for (size_t i = 0; i < TB_VARIABLE_NODES; ++i) {
        Node_t *n = &t->nodes[i];

        if (n->used && n->parent < 0 && n->identity == v->serial) {
            n->row.format = format;
            return true;
        }
    }

    return false;
}


size_t tb_variables_definitions(const TbVariables_t *v)
{
    size_t        count = 0;
    const Tree_t *t     = &v->trees[TB_VARIABLE_WATCHES];

    for (size_t i = 0; i < t->count; ++i)
        count += t->nodes[t->order[i]].parent < 0;

    return count;
}


bool tb_variables_definition(const TbVariables_t *v, size_t index, TbWatchDefinition_t *out)
{
    const Tree_t *t = &v->trees[TB_VARIABLE_WATCHES];

    for (size_t i = 0; i < t->count; ++i) {
        const Node_t *n = &t->nodes[t->order[i]];

        if (n->parent >= 0)
            continue;

        if (index--)
            continue;

        memset(out, 0, sizeof(*out));
        out->identity = n->identity;
        out->kind = n->native ? TB_WATCH_NATIVE : TB_WATCH_EXPRESSION;
        (void)snprintf(out->label, sizeof(out->label), "%s", n->row.name);
        if (n->native) {
            TbSymbolPreparedView_t intent;
            if (tb_native_watch_identity(n->native, &intent))
                out->record = intent.location.record;
        }
        out->format   = n->row.format;
        memcpy(out->expression, n->expression, sizeof(out->expression));
        return true;
    }

    return false;
}


bool tb_variables_remove_definition(TbVariables_t *v, uint64_t identity)
{
    Tree_t *t = &v->trees[TB_VARIABLE_WATCHES];

    for (size_t row = 0; row < t->count; ++row) {
        const Node_t *n = &t->nodes[t->order[row]];

        if (n->parent < 0 && n->identity == identity)
            return tb_variables_remove(v, row);
    }

    return false;
}


bool tb_variables_remove(TbVariables_t *v, size_t row)
{
    Node_t *n = at(v, TB_VARIABLE_WATCHES, row);
    Tree_t *t = &v->trees[TB_VARIABLE_WATCHES];

    if (!n || v->waiting || native_busy(v))
        return false;

    while (n->parent >= 0)
        n = &t->nodes[n->parent];
    if (n->native) {
        TbNativeWatchView_t state;
        if (!tb_native_watch_view(n->native, &state) || state.edit != TB_NATIVE_EDIT_NONE ||
            !tb_native_watch_destroy(n->native))
            return false;
        n->native = NULL;
    }
    retire(v, n->object);
    children_remove(t, (int)(n - t->nodes));
    memset(n, 0, sizeof(*n));
    order(t);
    ++v->revision;

    return true;
}


bool tb_variables_names(TbVariables_t *v)
{
    if (!stopped(v) || v->waiting)
        return false;

    v->trees[0].names_ready = v->trees[0].names_failed = false;
    v->trees[0].error[0] = 0;
    ++v->revision;

    return true;
}


/* Direct lvalues only: resolving a pointer path can itself read unsafe storage. */
static bool direct_lvalue(const Tree_t *tree, const Node_t *node)
{
    for (;;) {
        if (strchr(node->row.type, '*') || strchr(node->row.type, '&'))
            return false;

        if (node->parent < 0)
            break;

        node = &tree->nodes[node->parent];
    }

    const unsigned char *p = (const unsigned char *)node->expression;

    if (!(*p == '_' || isalpha(*p)))
        return false;

    for (++p; *p; ++p) {
        if (*p != '_' && !isalnum(*p))
            return false;
    }

    return true;
}


bool tb_variables_edit_begin(TbVariables_t *v, TbVariableView_e view, size_t row)
{
    Node_t *n = at(v, view, row);

    if (n && n->native) {
        if (!v->octets || !stopped(v) || v->waiting || native_busy(v) ||
            (v->edit_state != TB_VARIABLE_EDIT_NONE && v->edit_state != TB_VARIABLE_EDIT_ACKNOWLEDGED) ||
            !tb_native_watch_edit_begin(n->native)) {
            (void)snprintf(v->edit_error, sizeof(v->edit_error), "%s", tb_native_watch_error(n->native));
            return false;
        }
        v->edit_view = view;
        v->edit_node = (int)(n - v->trees[view].nodes);
        (void)snprintf(v->edit_old, sizeof(v->edit_old), "%s", n->row.value);
        (void)snprintf(v->edit_type, sizeof(v->edit_type), "%s", n->row.type);
        native_sync(v, n);
        ++v->revision;
        return true;
    }
    if (!n || !v->octets || !stopped(v) || v->waiting || native_busy(v) ||
        tb_context_write_blocked(v->context) ||
        v->edit_state == TB_VARIABLE_EDIT_PROBING || v->edit_state == TB_VARIABLE_EDIT_READY ||
        v->edit_state == TB_VARIABLE_EDIT_PENDING || v->edit_state == TB_VARIABLE_EDIT_UNCERTAIN ||
        !n->row.fresh || !*n->object || n->row.children || !direct_lvalue(&v->trees[view], n) ||
        !edit_type(v, n->row.type)) {
        (void)snprintf(v->edit_error, sizeof(v->edit_error),
                       v->edit_state == TB_VARIABLE_EDIT_UNCERTAIN
                           ? "Previous write is uncertain; explicitly verify and reconcile first."
                           : "Selected variable has no supported complete edit proof.");
        return false;
    }

    (void)snprintf(v->edit_object, sizeof(v->edit_object), "%s", n->object);
    (void)snprintf(v->edit_key, sizeof(v->edit_key), "%s", n->key);
    (void)snprintf(v->edit_thread, sizeof(v->edit_thread), "%s", v->thread);
    v->edit_frame         = v->frame;
    v->edit_view          = view;
    v->edit_node          = (int)(n - v->trees[view].nodes);
    v->edit_regions_epoch = v->regions_epoch;
    v->edit_generation    = v->generation;
    v->edit_state         = TB_VARIABLE_EDIT_PROBING;
    v->edit_phase         = VAR_EDIT_ATTRIBUTES;
    v->edit_address       = 0;
    v->edit_bytes         = 0;
    v->edit_path[0]       = v->edit_value[0] = v->edit_error[0] = 0;
    (void)snprintf(v->edit_old, sizeof(v->edit_old), "%s", n->row.value);
    (void)snprintf(v->edit_type, sizeof(v->edit_type), "%s", n->row.type);
    ++v->revision;

    return true;
}


bool tb_variables_edit_apply(TbVariables_t *v, const char *value)
{
    Node_t *native = native_edit_node(v);
    if (native) {
        bool accepted = !v->waiting && !native_busy(v) && tb_native_watch_edit_apply(native->native, value);
        native_sync(v, native);
        ++v->revision;
        return accepted;
    }
    if (v->edit_state != TB_VARIABLE_EDIT_READY || v->edit_regions_epoch != v->regions_epoch || !stopped(v) ||
        !same(v->edit_generation, tb_gdb_generation(v->gdb))) {
        (void)snprintf(v->edit_error, sizeof(v->edit_error), "Edit proof expired; reopen the edit review.");
        return false;
    }

    char canonical[sizeof(v->edit_value)];

    if (!decimal_value(value, v->edit_bool, v->edit_signed, v->edit_bits, canonical, sizeof(canonical))) {
        (void)snprintf(v->edit_error, sizeof(v->edit_error),
                       "Value is outside the supported integer/bool range.");
        return false;
    }

    (void)snprintf(v->edit_value, sizeof(v->edit_value), "%s", canonical);
    v->edit_phase = VAR_EDIT_ASSIGN;
    v->edit_state = TB_VARIABLE_EDIT_PENDING;
    v->edit_dispatched = false;
    ++v->revision;

    return true;
}


void tb_variables_edit_cancel(TbVariables_t *v)
{
    Node_t *native = native_edit_node(v);
    if (native) {
        tb_native_watch_edit_cancel(native->native);
        native_sync(v, native);
        ++v->revision;
        return;
    }
    if (v->edit_state == TB_VARIABLE_EDIT_UNCERTAIN ||
        (v->edit_state == TB_VARIABLE_EDIT_PENDING && v->edit_dispatched)) {
        return;
    }
    v->edit_state    = TB_VARIABLE_EDIT_NONE;
    v->edit_phase    = 0;
    v->edit_error[0] = 0;
    ++v->revision;
}


bool tb_variables_edit_reconcile(TbVariables_t *v)
{
    Node_t *native = native_edit_node(v);
    if (native) {
        bool accepted = tb_native_watch_edit_reconcile(native->native);
        native_sync(v, native);
        ++v->revision;
        return accepted;
    }
    Node_t *n = v->edit_view >= 0 && v->edit_view < TB_VARIABLE_VIEWS && v->edit_node >= 0 &&
                        v->edit_node < TB_VARIABLE_NODES
                    ? &v->trees[v->edit_view].nodes[v->edit_node]
                    : NULL;

    if (v->edit_state != TB_VARIABLE_EDIT_UNCERTAIN || !n || !n->row.fresh || tb_gdb_pending(v->gdb) ||
        !stopped(v) || strcmp(n->key, v->edit_key) != 0 || strcmp(n->row.type, v->edit_type) != 0 ||
        v->edit_generation.session != v->generation.session ||
        v->edit_generation.stop != v->generation.stop || v->edit_frame != v->frame ||
        strcmp(v->edit_thread, v->thread) != 0 || !tb_context_write_reconcile(v->context, VAR_EDIT_ASSIGN)) {
        return false;
    }
    v->edit_state = TB_VARIABLE_EDIT_NONE;
    v->edit_phase = 0;
    (void)snprintf(v->edit_error, sizeof(v->edit_error),
                   "Reconciled after explicit verification; review a new edit.");
    ++v->revision;

    return true;
}


TbVariableEditState_e tb_variables_edit_state(const TbVariables_t *v)
{
    return v->edit_state;
}


const char *tb_variables_edit_error(const TbVariables_t *v)
{
    return v->edit_error;
}


const char *tb_variables_edit_old_value(const TbVariables_t *v)
{
    return v->edit_old;
}


const char *tb_variables_edit_type(const TbVariables_t *v)
{
    return v->edit_type;
}


static bool allowed(TbVariables_t *v, Node_t *n, TbVariableRead_e operation, bool explicit_action)
{
    /* Native definitions must never reach the ordinary expression path. */
    if (n->native)
        return false;
    /* Never discover a value in order to authorize discovering that value. */
    if (explicit_action)
        return true;

    if (tb_context_written(v->context))
        return false;

    TbVariableAccess_t access = {0};

    if (!v->authorize ||
        !v->authorize(v->authorize_user, v->generation, n->expression, operation, n->row.first,
                      operation == TB_VARIABLE_EXPAND ? TB_VARIABLE_CHILDREN : 1, &access) ||
        access.count > TB_VARIABLE_READ_SPANS) {
        return false;
    }

    uint64_t total = 0;

    for (size_t i = 0; i < access.count; ++i) {
        uint64_t begin = access.spans[i].address, bytes = access.spans[i].bytes;

        if (!bytes || bytes > TB_MEMORY_BYTES || begin > UINT64_MAX - bytes)
            return false;

        if (bytes > TB_MEMORY_BYTES - total)
            return false;

        total             += bytes;
        uint64_t end       = begin + bytes;
        bool     ordinary  = false;

        for (size_t j = 0; j < v->region_count; ++j) {
            const TbVariableRegion_t *region = &v->regions[j];

            if (begin >= region->end || end <= region->begin)
                continue;

            if (region->kind != TB_VARIABLE_ORDINARY)
                return false;

            if (begin >= region->begin && end <= region->end)
                ordinary = true;
        }
        if (!ordinary)
            return false;
    }

    return true;
}


static bool writable_destination(const TbVariables_t *v, uint64_t address, unsigned bytes)
{
    if (!bytes || address > UINT64_MAX - bytes)
        return false;

    uint64_t end       = address + bytes;
    bool     contained = false;

    for (size_t i = 0; i < v->region_count; ++i) {
        const TbVariableRegion_t *region = &v->regions[i];

        if (address >= region->end || end <= region->begin)
            continue;

        if (region->kind != TB_VARIABLE_ORDINARY || !region->writable)
            return false;

        if (address >= region->begin && end <= region->end)
            contained = true;
    }

    return contained;
}


static bool request(TbVariables_t *v, unsigned job, const char *op, const char *const *args, size_t count,
                    TbGdbScope_e scope)
{
    v->job                = job;
    v->request_generation = v->generation;
    v->waiting            = tb_gdb_request(v->gdb, op, args, count, scope, job, 3000, NULL);

    return v->waiting;
}


static bool unavailable(const char *value)
{
    return *value == '<' && (strstr(value, "optimized out") || strstr(value, "unavailable") ||
                             strstr(value, "not available") || strstr(value, "error"));
}


static void publish(Node_t *n, const TbMiValue_t *values, TbGdbGeneration_t generation, bool canonical)
{
    const TbMiValue_t *value = tb_mi_find(values, "value");
    char               buffer[512];
    bool               complete = text(buffer, sizeof(buffer), value);

    if (canonical) {
        n->canonical_ok = complete && *buffer && !unavailable(buffer);
        n->row.changed =
            n->canonical_ok && n->baseline_ok && !n->row.children && strcmp(buffer, n->baseline) != 0;
        (void)snprintf(n->canonical, sizeof(n->canonical), "%s", buffer);
    }
    n->row.available = (value || n->row.children) && !unavailable(buffer);
    (void)snprintf(n->row.value, sizeof(n->row.value), "%s",
                   value             ? buffer
                   : n->row.children ? "{...}"
                                     : "Unavailable");
    n->row.fresh = true;
    n->sampled     = generation;
    n->row.limited = value && !complete;
}


static void catalog(TbVariables_t *v, const TbMiValue_t *list)
{
    Tree_t *t                       = &v->trees[0];
    bool    seen[TB_VARIABLE_NODES] = {false};
    t->limited = false;
    /* Reclaim vanished scopes before allocating new names, even at the cap. */
    for (int i = 0; i < TB_VARIABLE_NODES; ++i) {
        Node_t *n = &t->nodes[i];

        if (!n->used || n->parent >= 0)
            continue;

        bool found = false;

        for (const TbMiValue_t *item = list->children; item; item = item->next) {
            char name[256];

            if (item->type == TB_MI_TUPLE && text(name, sizeof(name), tb_mi_find(item->children, "name")) &&
                strcmp(name, n->row.name) == 0) {
                found = true;
                break;
            }
        }
        if (!found) {
            retire(v, n->object);
            children_remove(t, i);
            memset(n, 0, sizeof(*n));
        }
    }

    for (const TbMiValue_t *item = list->children; item; item = item->next) {
        if (item->type != TB_MI_TUPLE)
            continue;

        char name[256];

        if (!text(name, sizeof(name), tb_mi_find(item->children, "name")) || !*name)
            continue;

        int index = -1;

        for (int i = 0; i < TB_VARIABLE_NODES; ++i) {
            if (t->nodes[i].used && t->nodes[i].parent == -1 && strcmp(t->nodes[i].row.name, name) == 0) {
                index = i;
                break;
            }
        }
        if (index < 0)
            index = allocate(t, -1);
        if (index < 0)
            break;

        seen[index] = true;
        Node_t *n   = &t->nodes[index];
        (void)snprintf(n->row.name, sizeof(n->row.name), "%s", name);
        (void)snprintf(n->expression, sizeof(n->expression), "%s", name);
        (void)snprintf(n->key, sizeof(n->key), "l:%s", name);
        if (!tb_memory_expression(name)) {
            n->failed = true;
            (void)snprintf(n->row.value, sizeof(n->row.value), "Unsupported compiler-generated name");
        }
    }

    for (int i = 0; i < TB_VARIABLE_NODES; ++i) {
        Node_t *n = &t->nodes[i];

        if (n->used && n->parent < 0 && !seen[i]) {
            children_remove(t, i);
            memset(n, 0, sizeof(*n));
        }
    }
    order(t);
    t->names_ready = true;
}


bool tb_variables_event(TbVariables_t *v, const TbGdbEvent_t *event)
{
    Tree_t *native_tree = &v->trees[TB_VARIABLE_WATCHES];
    for (size_t i = 0; i < TB_VARIABLE_NODES; ++i) {
        Node_t *node = &native_tree->nodes[i];
        if (node->used && node->native && tb_native_watch_event(node->native, event)) {
            native_sync(v, node);
            TbNativeWatchView_t state;
            if (tb_native_watch_view(node->native, &state))
                (void)snprintf(native_tree->error, sizeof(native_tree->error), "%s", state.error);
            ++v->revision;
            return true;
        }
    }
    if (event->cookie < VAR_NAMES || event->cookie > VAR_EDIT_ASSIGN ||
        !(event->kind == TB_GDB_REPLY || event->kind == TB_GDB_STALE || event->kind == TB_GDB_TIMEOUT ||
          event->kind == TB_GDB_CANCELLED)) {
        return false;
    }
    v->waiting = false;
    bool okay  = event->record && strcmp(event->record->klass, "done") == 0 && event->kind == TB_GDB_REPLY;

    if (event->cookie >= VAR_EDIT_ATTRIBUTES && event->cookie <= VAR_EDIT_ASSIGN) {
        bool assignment = event->cookie == VAR_EDIT_ASSIGN;

        if (assignment) {
            v->edit_complete = true;
            v->edit_unresolved = !event->record || (strcmp(event->record->klass, "done") != 0 &&
                                                    strcmp(event->record->klass, "error") != 0);
        }
        if (!event->record || v->edit_regions_epoch != v->regions_epoch ||
            !same(event->generation, v->edit_generation) ||
            !same(event->generation, tb_gdb_generation(v->gdb))) {
            if (assignment) {
                v->edit_phase = 0;
                v->edit_state = TB_VARIABLE_EDIT_UNCERTAIN;
                (void)snprintf(
                    v->edit_error, sizeof(v->edit_error),
                    v->edit_unresolved
                        ? "Write completion unresolved; reconnect before editing again."
                        : "Write completion is uncertain; verify explicitly before reconciliation.");
            } else {
                v->edit_state = TB_VARIABLE_EDIT_NONE;
                (void)snprintf(v->edit_error, sizeof(v->edit_error),
                               "Edit proof expired; reopen the edit review.");
            }
            ++v->revision;
            return true;
        }
        if (!okay) {
            char message[192] = "Edit request failed; destination or backend state is unknown.";

            if (event->record) {
                const TbMiValue_t *msg = tb_mi_find(event->record->results, "msg");

                if (msg && msg->type == TB_MI_STRING)
                    tb_code_safe(message, sizeof(message), msg->string.data, msg->string.length);
            }
            if (assignment) {
                v->edit_phase = 0;
                v->edit_state = TB_VARIABLE_EDIT_UNCERTAIN;
                (void)snprintf(v->edit_error, sizeof(v->edit_error),
                               "UNCERTAIN: %.150s Verify before retrying.", message);
                Node_t *n    = &v->trees[v->edit_view].nodes[v->edit_node];
                n->row.fresh = false;
                (void)snprintf(n->row.value, sizeof(n->row.value), "Write uncertain; Verify required");
            } else {
                v->edit_state = TB_VARIABLE_EDIT_NONE;
                (void)snprintf(v->edit_error, sizeof(v->edit_error), "%s", message);
            }
            ++v->revision;
            return true;
        }

        const TbMiValue_t *value = tb_mi_find(event->record->results, "value");

        if (event->cookie == VAR_EDIT_ATTRIBUTES) {
            char attr[32];

            if (!text(attr, sizeof(attr), tb_mi_find(event->record->results, "attr")) ||
                strcmp(attr, "editable") != 0) {
                v->edit_state = TB_VARIABLE_EDIT_NONE;
                (void)snprintf(v->edit_error, sizeof(v->edit_error),
                               "GDB does not report this variable as editable.");
            } else {
                v->edit_phase = VAR_EDIT_PATH;
            }
        } else if (event->cookie == VAR_EDIT_PATH) {
            if (!text(v->edit_path, sizeof(v->edit_path), tb_mi_find(event->record->results, "path_expr")) ||
                !edit_path_safe(v->edit_path)) {
                v->edit_state = TB_VARIABLE_EDIT_NONE;
                (void)snprintf(v->edit_error, sizeof(v->edit_error),
                               "Complete write path is unavailable for this variable.");
            } else {
                v->edit_phase = VAR_EDIT_ADDRESS;
            }
        } else if (event->cookie == VAR_EDIT_ADDRESS) {
            if (!mi_number(value, &v->edit_address)) {
                v->edit_state = TB_VARIABLE_EDIT_NONE;
                (void)snprintf(v->edit_error, sizeof(v->edit_error),
                               "Variable destination address is unavailable.");
            } else {
                v->edit_phase = VAR_EDIT_SIZE;
            }
        } else if (event->cookie == VAR_EDIT_SIZE) {
            uint64_t bytes;

            if (!mi_number(value, &bytes) || !v->octets || !bytes || bytes > 8 ||
                !writable_destination(v, v->edit_address, (unsigned)bytes)) {
                v->edit_state = TB_VARIABLE_EDIT_NONE;
                (void)snprintf(v->edit_error, sizeof(v->edit_error),
                               "Destination lacks complete proof of ordinary writable storage.");
            } else {
                v->edit_bytes = (unsigned)bytes;
                v->edit_bits  = (unsigned)bytes * 8;
                v->edit_state = TB_VARIABLE_EDIT_READY;
            }
        } else {
            Node_t *n    = &v->trees[v->edit_view].nodes[v->edit_node];
            n->row.fresh = false;
            (void)snprintf(n->row.value, sizeof(n->row.value), "Backend acknowledged; Verify");
            v->edit_phase = 0;
            v->edit_state = TB_VARIABLE_EDIT_ACKNOWLEDGED;
            (void)snprintf(v->edit_error, sizeof(v->edit_error),
                           "Backend acknowledged; Verify explicitly to establish the current value.");
        }
        ++v->revision;
        return true;
    }

    if (event->cookie == VAR_CREATE && event->record) {
        Node_t *created = &v->trees[v->view].nodes[v->node];

        for (size_t i = 0; i < v->owned_count; ++i) {
            if (strcmp(v->owned[i].name, created->object) == 0 && strcmp(event->record->klass, "done") == 0)
                v->owned[i].possible = true;
        }
    }

    if (event->cookie == VAR_CREATE && event->kind == TB_GDB_STALE && !event->record) {
        Node_t *created = &v->trees[v->view].nodes[v->node];

        for (size_t i = 0; i < v->owned_count; ++i) {
            if (strcmp(v->owned[i].name, created->object) == 0)
                v->owned[i].possible = false;
        }
    }

    if (event->cookie == VAR_DELETE) {
        /* An obsolete queued create may never have reached GDB. A structured
         * error deleting that unconfirmed name is not a leaked live object. */
        if (okay || (event->kind == TB_GDB_REPLY && !v->owned[v->deletion].possible)) {
            v->owned[v->deletion] = v->owned[--v->owned_count];
        } else {
            v->cleanup_failed = true;
        }
        ++v->revision;
        return true;
    }

    if (event->cookie == VAR_PRUNE) {
        v->prune[0] = 0;
        if (!okay)
            v->cleanup_failed = true;
        ++v->revision;
        return true;
    }

    if (!same(event->generation, v->generation) || !same(event->generation, tb_gdb_generation(v->gdb)) ||
        event->kind == TB_GDB_STALE || event->kind == TB_GDB_CANCELLED) {
        ++v->revision;
        return true;
    }

    Tree_t *t = &v->trees[v->view];
    Node_t *n = &t->nodes[v->node];

    if (!okay) {
        (void)text(t->error, sizeof(t->error),
                   event->record ? tb_mi_find(event->record->results, "msg") : NULL);
        if (!*t->error)
            (void)snprintf(t->error, sizeof(t->error), "Variable request failed/timed out; Read retries.");
        if (event->cookie == VAR_NAMES) {
            t->names_failed = true;
        } else {
            n->failed = true;
            n->read = n->expand = n->evaluate = false;
            char message[192];
            memcpy(message, t->error, sizeof(message));
            (void)snprintf(n->row.value, sizeof(n->row.value), "Unavailable: %.190s", message);
            n->row.available = false;
            n->row.fresh = true;
            n->sampled = v->generation;
            n->row.changed = false;
            if (event->cookie == VAR_CREATE && event->kind == TB_GDB_REPLY) {
                for (size_t i = 0; i < v->owned_count; ++i) {
                    if (strcmp(v->owned[i].name, n->object) == 0) {
                        v->owned[i] = v->owned[--v->owned_count];
                        break;
                    }
                }
                n->object[0] = 0;
            }
        }
        ++v->revision;
        return true;
    }

    const TbMiValue_t *results = event->record->results;

    if (event->cookie == VAR_NAMES) {
        const TbMiValue_t *list = tb_mi_find(results, "variables");

        if (!list || list->type != TB_MI_LIST) {
            t->names_failed = true;
            (void)snprintf(t->error, sizeof(t->error), "Malformed local-name list.");
        } else {
            catalog(v, list);
        }
    } else if (event->cookie == VAR_CREATE) {
        char name[256];
        bool valid = text(name, sizeof(name), tb_mi_find(results, "name")) && strcmp(name, n->object) == 0;

        if (!valid || tb_mi_find(results, "dynamic")) {
            n->failed = true;
            n->expand = false;
            retire(v, n->object);
            n->object[0] = 0;
            (void)snprintf(t->error, sizeof(t->error),
                           "Unexpected variable object; pretty-printer objects are unsupported.");
        } else {
            char type[192] = {0};
            (void)text(type, sizeof(type), tb_mi_find(results, "type"));
            if (strcmp(type, n->row.type) != 0)
                n->baseline_ok = false;
            memcpy(n->row.type, type, sizeof(type));
            n->row.children = number(tb_mi_find(results, "numchild"));
            publish(n, results, v->generation, true);
            /* A format conversion is a separate value-producing operation. */
            n->row.format_pending = n->row.format != TB_VARIABLE_NATURAL;
            if (n->row.format_pending) {
                n->evaluate = true;
                n->evaluate_explicit = n->read;
            }
        }
        n->read = false;
    } else if (event->cookie == VAR_FORMAT) {
        publish(n, results, v->generation, false);
        n->evaluate = false;
        n->row.format_pending = false;
    } else {
        const TbMiValue_t *list = tb_mi_find(results, "children");
        n->expand = false;
        if (!list || list->type != TB_MI_LIST) {
            n->failed = true;
            (void)snprintf(t->error, sizeof(t->error), "Malformed child list; collapse/read retries.");
        } else {
            unsigned count = 0;

            for (const TbMiValue_t *item = list->children; item; item = item->next) {
                if (count++ == TB_VARIABLE_CHILDREN) {
                    t->limited = true;
                    break;
                }
                if (item->type != TB_MI_TUPLE)
                    continue;

                char   id[256];
                size_t prefix = strlen(n->object);

                if (!text(id, sizeof(id), tb_mi_find(item->children, "name")) ||
                    strncmp(id, n->object, prefix) != 0 || id[prefix] != '.') {
                    t->limited = true;
                    continue;
                }

                int index = allocate(t, v->node);

                if (index < 0)
                    break;

                Node_t *child = &t->nodes[index];
                (void)snprintf(child->object, sizeof(child->object), "%s", id);
                (void)text(child->row.name, sizeof(child->row.name), tb_mi_find(item->children, "exp"));
                (void)text(child->row.type, sizeof(child->row.type), tb_mi_find(item->children, "type"));
                child->row.children = number(tb_mi_find(item->children, "numchild"));
                char parent_key[512], child_name[256];
                memcpy(parent_key, n->key, sizeof(parent_key));
                memcpy(child_name, child->row.name, sizeof(child_name));
                int length = snprintf(child->key, sizeof(child->key), "%s/%s", parent_key, child_name);

                if (length < 0 || (size_t)length >= sizeof(child->key) || !*parent_key) {
                    child->key[0] = 0;
                    child->row.limited = true;
                }
                for (size_t previous = 0; *child->key && previous < t->previous_count; ++previous) {
                    if (strcmp(child->key, t->previous[previous].key) == 0 &&
                        strcmp(child->row.type, t->previous[previous].type) == 0) {
                        memcpy(child->baseline, t->previous[previous].value, sizeof(child->baseline));
                        child->baseline_ok = true;
                        break;
                    }
                }
                /* Child names are display data, never reconstructed C expressions. */
                publish(child, item->children, v->generation, true);
            }
            n->row.expanded = true;
            order(t);
        }
    }
    ++v->revision;

    return true;
}


static void invalidate(TbVariables_t *v, const TbContextSnapshot_t *s)
{
    if (v->edit_state != TB_VARIABLE_EDIT_UNCERTAIN && v->edit_state != TB_VARIABLE_EDIT_ACKNOWLEDGED &&
        v->edit_state != TB_VARIABLE_EDIT_NONE) {
        v->edit_state = TB_VARIABLE_EDIT_NONE;
        v->edit_phase = 0;
        (void)snprintf(v->edit_error, sizeof(v->edit_error), "Context changed; edit draft discarded.");
    }

    bool identity = v->generation.session == s->generation.session && v->frame == s->selected.level &&
                    strcmp(v->thread, s->selected_thread) == 0 &&
                    strcmp(v->function, s->selected.function) == 0;
    /* Generations reject obsolete requests; their numeric deltas do not
     * identify a scope. Native Continue/Step also invalidate the context. */
    bool new_stop = v->generation.stop != s->generation.stop;

    for (size_t i = 0; i < v->owned_count; ++i)
        v->owned[i].retired = true;
    v->prune[0] = 0;

    for (int j = 0; j < TB_VARIABLE_VIEWS; ++j) {
        Tree_t *t = &v->trees[j];

        if (!identity || new_stop)
            t->previous_count = 0;
        for (int i = 0; identity && new_stop && i < TB_VARIABLE_NODES; ++i) {
            Node_t *n = &t->nodes[i];

            if (!n->used || !n->canonical_ok || !*n->key || n->sampled.stop != v->generation.stop)
                continue;

            size_t previous = t->previous_count++;
            memcpy(t->previous[previous].key, n->key, sizeof(n->key));
            memcpy(t->previous[previous].type, n->row.type, sizeof(n->row.type));
            memcpy(t->previous[previous].value, n->canonical, sizeof(n->canonical));
        }
        for (int i = 0; i < TB_VARIABLE_NODES; ++i) {
            Node_t *n = &t->nodes[i];

            if (!n->used)
                continue;

            if (n->native) {
                n->row.fresh = false;
                continue;
            }
            if (n->parent < 0)
                children_remove(t, i);
            n->object[0] = 0;
            n->read = n->expand = n->evaluate = n->evaluate_explicit = n->failed = false;
            if (!identity) {
                n->baseline_ok = false;
            } else if (new_stop) {
                n->baseline_ok = n->canonical_ok && n->sampled.stop == v->generation.stop;
                if (n->baseline_ok)
                    memcpy(n->baseline, n->canonical, sizeof(n->baseline));
            }
            n->row.fresh = n->row.changed = n->row.format_pending = false;
            if (!identity) {
                n->canonical_ok = false;
                n->row.type[0] = 0;
            }
        }
        t->error[0]    = 0;
        t->names_ready = j == TB_VARIABLE_WATCHES;
        t->names_failed = false;
        order(t);
    }

    v->generation = s->generation;
    v->frame      = s->selected.level;
    (void)snprintf(v->thread, sizeof(v->thread), "%s", s->selected_thread);
    (void)snprintf(v->function, sizeof(v->function), "%s", s->selected.function);
    ++v->revision;
}


void tb_variables_pump(TbVariables_t *v)
{
    Tree_t *native_tree = &v->trees[TB_VARIABLE_WATCHES];
    for (size_t i = 0; i < TB_VARIABLE_NODES; ++i) {
        Node_t *node = &native_tree->nodes[i];
        if (!node->used || !node->native)
            continue;
        if (tb_native_watch_inflight(node->native) || (!v->waiting && !tb_gdb_pending(v->gdb)))
            tb_native_watch_pump(node->native);
        native_sync(v, node);
    }
    if (v->edit_complete) {
        v->edit_complete = false;
        tb_context_write_finish(v->context, VAR_EDIT_ASSIGN,
                                v->edit_state != TB_VARIABLE_EDIT_UNCERTAIN ? TB_WRITE_ACKNOWLEDGED
                                : v->edit_unresolved                        ? TB_WRITE_UNRESOLVED
                                                                            : TB_WRITE_UNCERTAIN);
    }

    TbGdbState_e state = tb_gdb_state(v->gdb);

    /* Pending replies must not keep an old sample marked fresh after resume
     * or a context change. Keep object identities until completion so stale
     * create replies can still be retired correctly. */
    if (state == TB_GDB_RUNNING || !same(v->generation, tb_gdb_generation(v->gdb))) {
        bool changed = false;

        for (int j = 0; j < TB_VARIABLE_VIEWS; ++j) {
            for (int i = 0; i < TB_VARIABLE_NODES; ++i) {
                TbVariable_t *row = &v->trees[j].nodes[i].row;

                if (row->fresh) {
                    row->fresh = false;
                    changed = true;
                }
            }
        }
        if (changed)
            ++v->revision;
    }

    if (v->waiting || native_busy(v))
        return;

    if (state == TB_GDB_RUNNING || !same(v->generation, tb_gdb_generation(v->gdb))) {
        for (size_t i = 0; i < v->owned_count; ++i)
            v->owned[i].retired = true;
        for (int j = 0; j < TB_VARIABLE_VIEWS; ++j) {
            for (int i = 0; i < TB_VARIABLE_NODES; ++i) {
                Node_t *n    = &v->trees[j].nodes[i];
                n->object[0] = 0;
                n->read = n->expand = n->evaluate = false;
            }
        }
    }

    const TbContextSnapshot_t *s = tb_context_snapshot(v->context);

    if (state == TB_GDB_STOPPED && s->ready && !s->stale && !same(v->generation, s->generation))
        invalidate(v, s);
    if (state != TB_GDB_READY && state != TB_GDB_RUNNING && state != TB_GDB_STOPPED)
        return;

    if (v->cleanup_failed) {
        for (int j = 0; j < TB_VARIABLE_VIEWS; ++j) {
            (void)snprintf(v->trees[j].error, sizeof(v->trees[j].error),
                           "Variable cleanup failed; Read retries, session exit releases all objects.");
        }
        return;
    }

    for (size_t i = 0; i < v->owned_count; ++i) {
        if (!v->owned[i].retired)
            continue;

        const char *args[] = {v->owned[i].name};
        v->deletion = i;
        (void)request(v, VAR_DELETE, "-var-delete", args, 1, TB_GDB_SESSION);
        return;
    }

    if (*v->prune) {
        const char *args[] = {"-c", v->prune};
        (void)request(v, VAR_PRUNE, "-var-delete", args, 2, TB_GDB_SESSION);
        return;
    }

    if (!stopped(v))
        return;

    if (v->edit_state == TB_VARIABLE_EDIT_PROBING || v->edit_phase == VAR_EDIT_ASSIGN) {
        Node_t     *n     = &v->trees[v->edit_view].nodes[v->edit_node];
        char        expression[640];
        const char *args[4];
        size_t      count = 0;

        if (v->edit_phase == VAR_EDIT_ATTRIBUTES) {
            args[0] = n->object;
            count = 1;
            (void)request(v, VAR_EDIT_ATTRIBUTES, "-var-show-attributes", args, count, TB_GDB_CONTEXT);
        } else if (v->edit_phase == VAR_EDIT_PATH) {
            args[0] = n->object;
            count = 1;
            (void)request(v, VAR_EDIT_PATH, "-var-info-path-expression", args, count, TB_GDB_CONTEXT);
        } else if (v->edit_phase == VAR_EDIT_ADDRESS) {
            (void)snprintf(expression, sizeof(expression), "(unsigned long long)&(%s)", v->edit_path);
            args[0] = "--language";
            args[1] = "c";
            args[2] = expression;
            count = 3;
            (void)request(v, VAR_EDIT_ADDRESS, "-data-evaluate-expression", args, count, TB_GDB_CONTEXT);
        } else if (v->edit_phase == VAR_EDIT_SIZE) {
            (void)snprintf(expression, sizeof(expression), "sizeof(%s)", v->edit_path);
            args[0] = "--language";
            args[1] = "c";
            args[2] = expression;
            count = 3;
            (void)request(v, VAR_EDIT_SIZE, "-data-evaluate-expression", args, count, TB_GDB_CONTEXT);
        } else if (v->edit_phase == VAR_EDIT_ASSIGN) {
            if (!n->used || !n->row.fresh || strcmp(n->object, v->edit_object) != 0 ||
                strcmp(n->key, v->edit_key) != 0 || !v->octets || v->edit_regions_epoch != v->regions_epoch ||
                !same(v->edit_generation, v->generation) ||
                !writable_destination(v, v->edit_address, v->edit_bytes)) {
                v->edit_phase = 0;
                v->edit_state = TB_VARIABLE_EDIT_NONE;
                (void)snprintf(v->edit_error, sizeof(v->edit_error),
                               "Write destination or context changed; review a new edit.");
                ++v->revision;
                return;
            }
            if (tb_context_write_blocked(v->context)) {
                v->edit_phase = 0;
                v->edit_state = TB_VARIABLE_EDIT_NONE;
                (void)snprintf(v->edit_error, sizeof(v->edit_error),
                               "Another write requires explicit reconciliation first.");
                ++v->revision;
                return;
            }
            if (!tb_context_write_begin(v->context, VAR_EDIT_ASSIGN))
                return;

            args[0] = v->edit_object;
            args[1] = v->edit_value;
            count = 2;
            if (!request(v, VAR_EDIT_ASSIGN, "-var-assign", args, count, TB_GDB_CONTEXT)) {
                tb_context_write_finish(v->context, VAR_EDIT_ASSIGN, TB_WRITE_ACKNOWLEDGED);
                v->edit_phase = 0;
                v->edit_state = TB_VARIABLE_EDIT_NONE;
                (void)snprintf(v->edit_error, sizeof(v->edit_error),
                               "Write request rejected; no automatic retry.");
                ++v->revision;
            } else {
                v->edit_dispatched = true;
            }
        }
        return;
    }

    char frame[16];

    (void)snprintf(frame, sizeof(frame), "%d", v->frame);
    if (v->trees[0].visible && !v->trees[0].names_ready && !v->trees[0].names_failed) {
        const char *args[] = {"--thread", v->thread, "--frame", frame, "--no-frame-filters", "--no-values"};
        v->view = 0;
        v->node = 0;
        (void)request(v, VAR_NAMES, "-stack-list-variables", args, 6, TB_GDB_CONTEXT);
        return;
    }

    for (int j = 0; j < TB_VARIABLE_VIEWS; ++j) {
        Tree_t *t = &v->trees[j];

        if (!t->visible)
            continue;

        for (size_t row = 0; row < t->count; ++row) {
            int     i = t->order[row];
            Node_t *n = &t->nodes[i];

            if (n->native)
                continue;
            if ((!n->wanted && !n->read && !n->expand && !n->evaluate) || n->failed)
                continue;

            if (n->parent < 0 && !tb_memory_expression(n->expression)) {
                (void)snprintf(n->row.value, sizeof(n->row.value), "Unsupported saved expression");
                continue;
            }
            v->view = j;
            v->node = i;
            if (!*n->object && n->parent < 0 && !n->row.fresh && allowed(v, n, TB_VARIABLE_CREATE, n->read)) {
                if (v->owned_count == OWNED_MAX) {
                    (void)snprintf(t->error, sizeof(t->error), "Variable-object ownership limit reached.");
                    return;
                }

                char id[64];
                (void)snprintf(id, sizeof(id), "tbv%llu", (unsigned long long)++v->serial);
                const char *args[] = {
                    "--thread", v->thread, "--frame", frame,
                    "--language", "c", id, "*", n->expression
                };

                if (request(v, VAR_CREATE, "-var-create", args, 9, TB_GDB_CONTEXT)) {
                    (void)snprintf(n->object, sizeof(n->object), "%s", id);
                    memset(&v->owned[v->owned_count], 0, sizeof(v->owned[v->owned_count]));
                    v->owned[v->owned_count].possible = true;
                    (void)snprintf(v->owned[v->owned_count++].name, sizeof(v->owned[0].name), "%s", id);
                }
                return;
            }
            if (!*n->object || !n->row.fresh)
                continue;

            if (n->evaluate && allowed(v, n, TB_VARIABLE_EVALUATE, n->evaluate_explicit)) {
                static const char *const formats[] = {"natural", "hexadecimal", "decimal", "octal", "binary"};
                const char *args[] = {"-f", formats[n->row.format], n->object};
                (void)request(v, VAR_FORMAT, "-var-evaluate-expression", args, 3, TB_GDB_CONTEXT);
                return;
            }
            if (n->expand && n->row.children && n->row.depth < TB_VARIABLE_DEPTH &&
                allowed(v, n, TB_VARIABLE_EXPAND, true)) {
                char first[16], end[16];
                unsigned upper = n->row.first > UINT_MAX - TB_VARIABLE_CHILDREN
                                     ? UINT_MAX
                                     : n->row.first + TB_VARIABLE_CHILDREN;

                if (upper > n->row.children)
                    upper = n->row.children;
                (void)snprintf(first, sizeof(first), "%u", n->row.first);
                (void)snprintf(end, sizeof(end), "%u", upper);
                const char *args[] = {"--all-values", n->object, first, end};
                (void)request(v, VAR_CHILDREN, "-var-list-children", args, 4, TB_GDB_CONTEXT);
                return;
            }
            if (n->expand && (!n->row.children || n->row.depth >= TB_VARIABLE_DEPTH)) {
                n->expand = false;
                ++v->revision;
            }
        }
    }
}


TbSymbolPreparedFact_t *tb_variables_native_fact(TbVariables_t *variables, size_t row,
    TbWatchDefinition_t *definition)
{
    Node_t *node = at(variables, TB_VARIABLE_WATCHES, row);
    if (!node || !node->native || !definition)
        return NULL;
    TbSymbolPreparedFact_t *fact = tb_native_watch_fact(node->native);
    TbSymbolPreparedView_t selection;
    if (!fact || !tb_symbol_prepared_view(fact, &selection)) {
        tb_symbol_prepared_release(fact);
        return NULL;
    }
    *definition = (TbWatchDefinition_t) {
        .identity = node->identity,
        .kind     = TB_WATCH_NATIVE,
        .record   = selection.location.record
    };
    (void)snprintf(definition->label, sizeof(definition->label), "%s", node->row.name);

    return fact;
}


TbSymbolPreparedFact_t *tb_variables_native_definition(TbVariables_t *variables, uint64_t identity)
{
    if (!variables || !identity)
        return NULL;
    Tree_t *tree = &variables->trees[TB_VARIABLE_WATCHES];
    for (size_t i = 0; i < TB_VARIABLE_NODES; ++i) {
        Node_t *node = &tree->nodes[i];
        if (node->used && node->parent < 0 && node->identity == identity && node->native)
            return tb_native_watch_fact(node->native);
    }
    return NULL;
}
