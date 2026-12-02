#ifndef THE_BUGGER_MI_H
#define THE_BUGGER_MI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    TB_MI_MAX_RECORD_BYTES = 1024 * 1024,
    TB_MI_MAX_VALUES       = 16384,
    TB_MI_MAX_DEPTH        = 64,
    TB_MI_REJECTION_BYTES  = 8 * 1024 * 1024,
    TB_MI_REJECTION_VALUES = 1048576,
    TB_MI_REJECTION_MS     = 5000
};

typedef enum {
    TB_MI_OK,
    TB_MI_INVALID,
    TB_MI_LIMIT,
    TB_MI_NOMEM,
    TB_MI_TRUNCATED
} TbMiStatus_e;

typedef struct {
    TbMiStatus_e  code;
    size_t        offset;       /* Zero-based byte offset within the record. */
    const char   *message;      /* Static diagnostic; never owned by caller. */
} TbMiError_t;

typedef struct {
    char   *data;               /* NUL-terminated, but may contain embedded NUL. */
    size_t  length;             /* Authoritative decoded byte length. */
} TbMiString_t;

typedef enum {
    TB_MI_STRING,
    TB_MI_TUPLE,
    TB_MI_LIST
} TbMiType_e;

typedef struct tb_mi_value {
    TbMiType_e          type;
    char               *name;   /* NULL for unnamed list/script elements. */
    TbMiString_t        string; /* Only for TB_MI_STRING. */
    struct tb_mi_value *children; /* Ordered tuple/list entries. */
    struct tb_mi_value *next;   /* Duplicate names are preserved. */
} TbMiValue_t;

typedef enum {
    TB_MI_RESULT  = '^',
    TB_MI_EXEC    = '*',
    TB_MI_STATUS  = '+',
    TB_MI_NOTIFY  = '=',
    TB_MI_CONSOLE = '~',
    TB_MI_TARGET  = '@',
    TB_MI_LOG     = '&',
    TB_MI_PROMPT  = '('
} TbMiKind_e;

typedef struct {
    TbMiKind_e    kind;
    char         *token;        /* NULL if absent; digits retained without conversion. */
    char         *klass;        /* NULL for streams/prompts; unknown classes retained. */
    TbMiValue_t  *results;
    TbMiString_t  stream;
} TbMiRecord_t;

/* Parse exactly one record WITHOUT CR/LF. On failure, *record is NULL.
 * The returned tree is independent of input and owned by the caller.
 * error may be NULL. No callbacks, subprocesses, curses, or global state. */
TbMiStatus_e tb_mi_parse(const char *data, size_t length, TbMiRecord_t **record, TbMiError_t *error);
void tb_mi_record_free(TbMiRecord_t *record);

/* Return the first matching sibling; walk next to retain duplicate results. */
const TbMiValue_t *tb_mi_find(const TbMiValue_t *values, const char *name);

/* Explicit controller-owned correlation proof. claim pins one completely sent
 * eligible token; release unpins only after complete valid framing/grammar.
 * rejected means no tree or partial result is delivered. Invalid input leaves
 * proof pinned until channel teardown. Callbacks must not reenter the parser. */
typedef bool (*tb_mi_claim_fn)(void *context, uint64_t token);
typedef void (*tb_mi_release_fn)(void *context, uint64_t token, bool rejected);
typedef uint64_t (*tb_mi_clock_fn)(void *context);

typedef struct {
    tb_mi_claim_fn   claim;
    tb_mi_release_fn release;
    tb_mi_clock_fn   clock;
    void           *context;
} TbMiRecovery_t;

/* Zero-initialize before use. Fields are implementation state; do not modify. */
typedef struct {
    char          *buffer;
    size_t         length;
    size_t         capacity;
    bool           discard;
    bool           skip_lf;
    bool           failed;
    TbMiRecovery_t recovery;
    uint64_t       first_ms;
    uint64_t       recovery_token;
    bool           started;
    bool           prefix_done;
    TbMiStatus_e   halted;
} TbMiParser_t;

/* Configure only an empty initialized parser. Without this opt-in, ordinary
 * framing behavior and limits are unchanged. The recovery buffer alone may
 * grow to 8 MiB; ordinary trees retain their 1 MiB/16384-value/64-depth limits. */
bool tb_mi_parser_recovery(TbMiParser_t *parser, TbMiRecovery_t recovery);

/* Exactly one of record/error is non-NULL. Callback owns a successful record;
 * error is valid only during the call. Do not reenter or destroy this parser
 * from its callback. Buffer input must not alias parser-owned storage. */
typedef void (*tb_mi_emit_fn)(void *context, TbMiRecord_t *record, const TbMiError_t *error);

/* CR, LF and CRLF delimit records. Empty lines are ignored. All complete
 * records/errors are delivered in order. Without explicit recovery proof,
 * malformed/over-limit lines retain ordinary line-framing behavior. Correlated
 * recovery failures halt this parser until destruction; the controller always
 * closes on ordinary parser errors too.
 * OK means all input was consumed, NOT that every emitted record was valid.
 * NOMEM is fatal until destroy/reinitialization; the remainder is not consumed.
 * NULL data is allowed only when length is zero. emit must be non-NULL. */
TbMiStatus_e tb_mi_feed(TbMiParser_t *parser, const char *data, size_t length, tb_mi_emit_fn emit,
                        void *context);

/* At EOF, report an unterminated tail as TRUNCATED (or LIMIT if discarded).
 * This clears framing state and keeps the buffer for reuse. */
TbMiStatus_e tb_mi_finish(TbMiParser_t *parser, tb_mi_emit_fn emit, void *context);

/* Parent supervision checks even while no bytes arrive. Zero means no active
 * eligible record. Expiry is fatal, emits once and never resets on progress. */
uint64_t tb_mi_parser_deadline(const TbMiParser_t *parser);
TbMiStatus_e tb_mi_parser_expire(TbMiParser_t *parser, tb_mi_emit_fn emit, void *context);

/* Free buffering and reset to zero; safe on a zero-initialized parser. */
void tb_mi_parser_destroy(TbMiParser_t *parser);

#endif // THE_BUGGER_MI_H
