#include "gdb/mi.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    const char  *data;
    size_t       length;
    size_t       at;
    size_t       values;
    TbMiError_t  error;
} Parse_t;

static void fail(Parse_t *parse, TbMiStatus_e code, size_t offset, const char *message)
{
    if (parse->error.code == TB_MI_OK) {
        parse->error = (TbMiError_t) {
            code,
            offset,
            message
        };
    }
}


static bool digit(unsigned char c)
{
    return c >= '0' && c <= '9';
}


static bool word(unsigned char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || digit(c) || c == '_' || c == '-' || c == '.';
}


static int hex_digit(unsigned char c)
{
    if (digit(c))
        return c - '0';

    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;

    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;

    return -1;
}


static char *copy(Parse_t *parse, size_t start, size_t length)
{
    char *text = malloc(length + 1);
    if (text == NULL) {
        fail(parse, TB_MI_NOMEM, start, "out of memory");
        return NULL;
    }

    memcpy(text, parse->data + start, length);
    text[length] = '\0';

    return text;
}


static char *identifier(Parse_t *parse)
{
    size_t start = parse->at;
    while (parse->at < parse->length && word((unsigned char)parse->data[parse->at]))
        ++parse->at;

    if (start == parse->at) {
        fail(parse, TB_MI_INVALID, start, "expected a field name or record class");
        return NULL;
    }

    return copy(parse, start, parse->at - start);
}


static bool take(Parse_t *parse, char character)
{
    if (parse->at < parse->length && parse->data[parse->at] == character) {
        ++parse->at;
        return true;
    }

    return false;
}


static bool quoted(Parse_t *parse, TbMiString_t *string)
{
    if (!take(parse, '"')) {
        fail(parse, TB_MI_INVALID, parse->at, "expected a quoted string");
        return false;
    }

    size_t start = parse->at, end = start;
    /* Scan only this string before allocating: allocating all remaining input
     * for every field would multiply memory use for large records. */
    while (end < parse->length && parse->data[end] != '"') {
        unsigned char c = (unsigned char)parse->data[end++];
        if (c < 32) {
            fail(parse, TB_MI_INVALID, end - 1, "unescaped control byte in string");
            return false;
        }
        if (c == '\\' && end < parse->length)
            ++end;
    }

    if (end == parse->length) {
        fail(parse, TB_MI_INVALID, end, "unterminated quoted string");
        return false;
    }

    char *decoded = string ? malloc(end - start + 1) : NULL;
    if (string && decoded == NULL) {
        fail(parse, TB_MI_NOMEM, start, "out of memory");
        return false;
    }

    size_t used = 0;
    for (size_t i = start; i < end; ++i) {
        unsigned char c = (unsigned char)parse->data[i];
        if (c == '\\') {
            size_t escape = i++;
            c = (unsigned char)parse->data[i];
            switch (c) {
            case 'a':
                c = '\a';
                break;
            case 'b':
                c = '\b';
                break;
            case 'e':
                c = 27;
                break; /* GDB/GNU escape. */
            case 'f':
                c = '\f';
                break;
            case 'n':
                c = '\n';
                break;
            case 'r':
                c = '\r';
                break;
            case 't':
                c = '\t';
                break;
            case 'v':
                c = '\v';
                break;
            case '\\':
            case '"':
            case '\'':
            case '?':
                break;
            default: {
                unsigned value = 0;
                if (c >= '0' && c <= '7') {
                    value = (unsigned)(c - '0');
                    for (int count = 1;
                         count < 3 && i + 1 < end && parse->data[i + 1] >= '0' && parse->data[i + 1] <= '7';
                         ++count) {
                        value = value * 8 + (unsigned)(parse->data[++i] - '0');
                    }
                } else if (c == 'x') {
                    if (i + 1 == end || hex_digit((unsigned char)parse->data[i + 1]) < 0)
                        fail(parse, TB_MI_INVALID, escape, "hex escape requires digits");
                    while (i + 1 < end && hex_digit((unsigned char)parse->data[i + 1]) >= 0) {
                        unsigned next = (unsigned)hex_digit((unsigned char)parse->data[++i]);
                        if (value > (255U - next) / 16U) {
                            fail(parse, TB_MI_INVALID, escape, "escape exceeds one byte");
                            break;
                        }
                        value = value * 16U + next;
                    }
                } else {
                    fail(parse, TB_MI_INVALID, escape, "unknown string escape");
                }
                if (value > 255U)
                    fail(parse, TB_MI_INVALID, escape, "escape exceeds one byte");
                c = (unsigned char)value;
                break;
            }
            }
        }
        if (parse->error.code != TB_MI_OK) {
            free(decoded);
            return false;
        }
        if (decoded)
            decoded[used] = (char)c;
        ++used;
    }

    if (string) {
        decoded[used] = '\0';
        *string = (TbMiString_t) {
            .data   = decoded,
            .length = used
        };
    }

    parse->at = end + 1;

    return true;
}


static void values_free(TbMiValue_t *value)
{
    while (value != NULL) {
        TbMiValue_t *next = value->next;
        values_free(value->children); /* Construction bounds recursion to 64. */
        free(value->name);
        free(value->string.data);
        free(value);
        value = next;
    }
}


void tb_mi_record_free(TbMiRecord_t *record)
{
    if (record == NULL)
        return;

    free(record->token);
    free(record->klass);
    free(record->stream.data);
    values_free(record->results);
    free(record);
}


const TbMiValue_t *tb_mi_find(const TbMiValue_t *values, const char *name)
{
    if (name == NULL)
        return NULL;

    for (; values != NULL; values = values->next) {
        if (values->name != NULL && strcmp(values->name, name) == 0)
            return values;
    }

    return NULL;
}


static TbMiValue_t *value_parse(Parse_t *parse, size_t depth, bool script);

static TbMiValue_t *entry_parse(Parse_t *parse, bool named, size_t depth)
{
    char *name = NULL;
    if (named) {
        name = identifier(parse);
        if (name == NULL)
            return NULL;

        if (!take(parse, '=')) {
            fail(parse, TB_MI_INVALID, parse->at, "expected '=' after field name");
            free(name);
            return NULL;
        }
    }

    TbMiValue_t *value = value_parse(parse, depth, name && strcmp(name, "script") == 0);
    if (value == NULL) {
        free(name);
    } else {
        value->name = name;
    }

    return value;
}


static TbMiValue_t *value_parse(Parse_t *parse, size_t depth, bool script)
{
    if (parse->values == TB_MI_MAX_VALUES) {
        fail(parse, TB_MI_LIMIT, parse->at, "record exceeds value-count limit");
        return NULL;
    }
    if (parse->at == parse->length) {
        fail(parse, TB_MI_INVALID, parse->at, "expected a value");
        return NULL;
    }

    char marker = parse->data[parse->at];
    if (marker != '"' && marker != '{' && marker != '[') {
        fail(parse, TB_MI_INVALID, parse->at, "expected string, tuple or list");
        return NULL;
    }
    if (marker != '"' && depth == TB_MI_MAX_DEPTH) {
        fail(parse, TB_MI_LIMIT, parse->at, "record exceeds nesting limit");
        return NULL;
    }

    TbMiValue_t *value = calloc(1, sizeof(*value));
    if (value == NULL) {
        fail(parse, TB_MI_NOMEM, parse->at, "out of memory");
        return NULL;
    }

    ++parse->values;
    value->type = marker == '"' ? TB_MI_STRING : marker == '{' ? TB_MI_TUPLE : TB_MI_LIST;
    if (marker == '"') {
        if (quoted(parse, &value->string))
            return value;
    } else {
        ++parse->at;
        char close = marker == '{' ? '}' : ']';
        if (take(parse, close))
            return value;

        /* MI lists contain either values or results, never a mixture. Tuples
         * contain results. GDB emits breakpoint script={"command",...} as
         * an extension; accept only strings there, retaining the whole field.
         * Empty containers retain their tuple/list kind. */
        bool script_values =
            script && marker == '{' && parse->at < parse->length && parse->data[parse->at] == '"';
        bool          named = (marker == '{' && !script_values) ||
                              (parse->at < parse->length && parse->data[parse->at] != '"' &&
                               parse->data[parse->at] != '{' && parse->data[parse->at] != '[');
        TbMiValue_t **tail  = &value->children;
        while (true) {
            TbMiValue_t *child = entry_parse(parse, named, depth + 1);
            if (child == NULL)
                break;

            if (script_values && child->type != TB_MI_STRING) {
                values_free(child);
                fail(parse, TB_MI_INVALID, parse->at, "expected breakpoint command string");
                break;
            }
            *tail = child;
            tail  = &child->next;
            if (take(parse, close))
                return value;

            if (!take(parse, ',')) {
                fail(parse, TB_MI_INVALID, parse->at, "expected comma or container end");
                break;
            }
        }
    }

    values_free(value);

    return NULL;
}


static void trailing_space(Parse_t *parse)
{
    while (parse->at < parse->length && (parse->data[parse->at] == ' ' || parse->data[parse->at] == '\t'))
        ++parse->at;
}


static void record_parse(Parse_t *parse, TbMiRecord_t *record)
{
    if (parse->length >= 5 && memcmp(parse->data, "(gdb)", 5) == 0) {
        record->kind = TB_MI_PROMPT;
        parse->at    = 5;
        trailing_space(parse);
        return;
    }
    while (parse->at < parse->length && digit((unsigned char)parse->data[parse->at]))
        ++parse->at;
    if (parse->at != 0) {
        record->token = copy(parse, 0, parse->at);
        if (record->token == NULL)
            return;
    }
    if (parse->at == parse->length) {
        fail(parse, TB_MI_INVALID, parse->at, "expected MI record prefix");
        return;
    }
    size_t prefix_at = parse->at;
    char   prefix    = parse->data[parse->at++];
    switch (prefix) {
    case '^':
        record->kind = TB_MI_RESULT;
        break;
    case '*':
        record->kind = TB_MI_EXEC;
        break;
    case '+':
        record->kind = TB_MI_STATUS;
        break;
    case '=':
        record->kind = TB_MI_NOTIFY;
        break;
    case '~':
        record->kind = TB_MI_CONSOLE;
        break;
    case '@':
        record->kind = TB_MI_TARGET;
        break;
    case '&':
        record->kind = TB_MI_LOG;
        break;
    default:
        fail(parse, TB_MI_INVALID, prefix_at, "unknown MI record prefix");
        return;
    }
    if (prefix == '~' || prefix == '@' || prefix == '&') {
        if (record->token != NULL) {
            fail(parse, TB_MI_INVALID, prefix_at, "stream record cannot have a token");
            return;
        }
        if (parse->at < parse->length && parse->data[parse->at] == '"') {
            (void)quoted(parse, &record->stream);
            trailing_space(parse);
        } else {
            /* The stream-record documentation also permits raw text, with an
             * implicit newline. Keep its trailing spaces and bytes verbatim. */
            size_t  length = parse->length - parse->at;
            char   *text   = malloc(length + 2);
            if (text == NULL) {
                fail(parse, TB_MI_NOMEM, parse->at, "out of memory");
                return;
            }
            memcpy(text, parse->data + parse->at, length);
            text[length] = '\n';
            text[length + 1] = '\0';
            record->stream   = (TbMiString_t) {
                text,
                length + 1
            };

            parse->at = parse->length;
        }
        return;
    }

    record->klass = identifier(parse);
    if (record->klass == NULL)
        return;

    TbMiValue_t **tail = &record->results;
    while (take(parse, ',')) {
        TbMiValue_t *value = entry_parse(parse, true, 0);
        if (value == NULL)
            return;

        *tail = value;
        tail  = &value->next;
    }

    trailing_space(parse);
}


TbMiStatus_e tb_mi_parse(const char *data, size_t length, TbMiRecord_t **record, TbMiError_t *error)
{
    Parse_t parse = {
        .data   = data,
        .length = length,
        .error  = {
            TB_MI_OK,
            0,
            "no error"
        }
    };

    if (record != NULL)
        *record = NULL;

    if (record == NULL || data == NULL) {
        fail(&parse, TB_MI_INVALID, 0, "invalid parser arguments");
    } else if (length > TB_MI_MAX_RECORD_BYTES) {
        fail(&parse, TB_MI_LIMIT, TB_MI_MAX_RECORD_BYTES, "record exceeds byte limit");
    } else {
        const char *bad = memchr(data, '\0', length);
        if (bad == NULL)
            bad = memchr(data, '\r', length);
        if (bad == NULL)
            bad = memchr(data, '\n', length);
        if (bad != NULL) {
            fail(&parse, TB_MI_INVALID, (size_t)(bad - data), "raw NUL or record delimiter");
        } else {
            TbMiRecord_t *parsed = calloc(1, sizeof(*parsed));
            if (parsed == NULL) {
                fail(&parse, TB_MI_NOMEM, 0, "out of memory");
            } else {
                record_parse(&parse, parsed);
                if (parse.error.code == TB_MI_OK && parse.at != length)
                    fail(&parse, TB_MI_INVALID, parse.at, "unexpected trailing bytes");
                if (parse.error.code == TB_MI_OK) {
                    *record = parsed;
                } else {
                    tb_mi_record_free(parsed);
                }
            }
        }
    }

    if (error != NULL)
        *error = parse.error;

    return parse.error.code;
}


/* A separate grammar walk consumes no names, strings or value nodes. The
 * ordinary parser remains authoritative for deliverable trees. A valid bounded
 * rejection proves framing only and never exposes an interpreted prefix. */
static bool validate_value(Parse_t *parse, size_t depth, bool script);

static bool validate_entry(Parse_t *parse, bool named, size_t depth)
{
    bool script = false;
    if (named) {
        size_t start = parse->at;
        while (parse->at < parse->length && word((unsigned char)parse->data[parse->at]))
            ++parse->at;

        if (start == parse->at || !take(parse, '=')) {
            fail(parse, TB_MI_INVALID, parse->at, "expected result name and '='");
            return false;
        }
        script = parse->at - start == 7 && memcmp(parse->data + start, "script=", 7) == 0;
    }

    return validate_value(parse, depth, script);
}


static bool validate_value(Parse_t *parse, size_t depth, bool script)
{
    if (parse->values == TB_MI_REJECTION_VALUES) {
        fail(parse, TB_MI_LIMIT, parse->at, "rejection exceeds value-count limit");
        return false;
    }
    if (parse->at == parse->length) {
        fail(parse, TB_MI_INVALID, parse->at, "expected a value");
        return false;
    }

    char marker = parse->data[parse->at];
    if (marker != '"' && marker != '{' && marker != '[') {
        fail(parse, TB_MI_INVALID, parse->at, "expected string, tuple or list");
        return false;
    }
    if (marker != '"' && depth == TB_MI_MAX_DEPTH) {
        fail(parse, TB_MI_LIMIT, parse->at, "record exceeds nesting limit");
        return false;
    }

    ++parse->values;
    if (marker == '"')
        return quoted(parse, NULL);

    ++parse->at;
    char close = marker == '{' ? '}' : ']';
    if (take(parse, close))
        return true;

    bool script_values = script && marker == '{' && parse->at < parse->length &&
                         parse->data[parse->at] == '"';
    bool named = (marker == '{' && !script_values) ||
                 (parse->at < parse->length && parse->data[parse->at] != '"' &&
                  parse->data[parse->at] != '{' && parse->data[parse->at] != '[');
    while (true) {
        if (script_values && (parse->at == parse->length || parse->data[parse->at] != '"')) {
            fail(parse, TB_MI_INVALID, parse->at, "expected breakpoint command string");
            return false;
        }
        if (!validate_entry(parse, named, depth + 1))
            return false;
        if (take(parse, close))
            return true;
        if (!take(parse, ',')) {
            fail(parse, TB_MI_INVALID, parse->at, "expected comma or container end");
            return false;
        }
    }
}


static bool validate_rejection(const char *data, size_t length, TbMiError_t *error)
{
    Parse_t parse = {
        .data   = data,
        .length = length
    };
    while (parse.at < length && digit((unsigned char)data[parse.at]))
        ++parse.at;

    if (!parse.at || !take(&parse, '^')) {
        fail(&parse, TB_MI_INVALID, parse.at, "rejection requires a correlated result");
    } else {
        size_t start = parse.at;
        while (parse.at < length && word((unsigned char)data[parse.at]))
            ++parse.at;

        size_t bytes = parse.at - start;
        bool completed = (bytes == 4 && memcmp(data + start, "done", 4) == 0) ||
                         (bytes == 5 && memcmp(data + start, "error", 5) == 0);
        if (!completed) {
            fail(&parse, TB_MI_INVALID, start, "rejection requires done/error result class");
        } else {
            while (take(&parse, ',')) {
                if (!validate_entry(&parse, true, 0))
                    break;
            }
            trailing_space(&parse);
            if (parse.at != length)
                fail(&parse, TB_MI_INVALID, parse.at, "unexpected trailing bytes");
        }
    }

    *error = parse.error;
    return parse.error.code == TB_MI_OK;
}


bool tb_mi_parser_recovery(TbMiParser_t *parser, TbMiRecovery_t recovery)
{
    if (!parser || parser->started || parser->failed || parser->halted != TB_MI_OK ||
        !recovery.claim || !recovery.release || !recovery.clock)
        return false;

    parser->recovery = recovery;
    return true;
}


uint64_t tb_mi_parser_deadline(const TbMiParser_t *parser)
{
    if (!parser || !parser->recovery_token)
        return 0;

    return parser->first_ms > UINT64_MAX - TB_MI_REJECTION_MS
        ? UINT64_MAX : parser->first_ms + TB_MI_REJECTION_MS;
}


TbMiStatus_e tb_mi_parser_expire(TbMiParser_t *parser, tb_mi_emit_fn emit, void *context)
{
    if (!parser || !emit)
        return TB_MI_INVALID;
    if (parser->halted != TB_MI_OK)
        return parser->halted;
    if (!parser->recovery_token)
        return TB_MI_OK;

    if (!parser->recovery.clock || !parser->recovery.release) {
        TbMiError_t error = {
            .code    = TB_MI_INVALID,
            .offset  = parser->length,
            .message = "incomplete correlated recovery policy"
        };
        parser->halted = error.code;
        emit(context, NULL, &error);
        return error.code;
    }

    uint64_t now = parser->recovery.clock(parser->recovery.context);
    if (now < parser->first_ms || now >= tb_mi_parser_deadline(parser)) {
        TbMiError_t error = {
            .code    = TB_MI_LIMIT,
            .offset  = parser->length,
            .message = "correlated record exceeded rejection deadline"
        };
        parser->halted = error.code;
        emit(context, NULL, &error);
        return error.code;
    }

    return TB_MI_OK;
}


static void claim_prefix(TbMiParser_t *parser, char next)
{
    if (parser->prefix_done || digit((unsigned char)next))
        return;

    parser->prefix_done = true;
    if (!parser->recovery.claim || !parser->recovery.release || !parser->recovery.clock ||
        next != '^' || !parser->length || parser->length > 20 ||
        parser->buffer[0] == '0')
        return;

    uint64_t token = 0;
    for (size_t i = 0; i < parser->length; ++i) {
        unsigned c = (unsigned)(parser->buffer[i] - '0');
        if (c > 9 || token > (UINT64_MAX - c) / 10)
            return;
        token = token * 10 + c;
    }
    if (parser->recovery.claim(parser->recovery.context, token))
        parser->recovery_token = token;
}


static TbMiStatus_e emit_line(TbMiParser_t *parser, tb_mi_emit_fn emit, void *context, bool eof)
{
    TbMiError_t error = {0};
    TbMiRecord_t *record = NULL;
    bool rejected = false;
    if (parser->discard) {
        error = (TbMiError_t) {
            .code    = TB_MI_LIMIT,
            .offset  = TB_MI_MAX_RECORD_BYTES,
            .message = "record exceeds byte limit"
        };
    } else if (!parser->length) {
        return TB_MI_OK;
    } else if (eof) {
        error = (TbMiError_t) {
            .code    = TB_MI_TRUNCATED,
            .offset  = parser->length,
            .message = "unterminated record at EOF"
        };
    } else {
        (void)tb_mi_parse(parser->buffer, parser->length, &record, &error);
        if (error.code == TB_MI_LIMIT && parser->recovery_token)
            rejected = validate_rejection(parser->buffer, parser->length, &error);
    }

    if (tb_mi_parser_expire(parser, emit, context) != TB_MI_OK) {
        tb_mi_record_free(record);
        return parser->halted;
    }

    uint64_t token = parser->recovery_token;
    bool fatal = token && error.code != TB_MI_OK;
    parser->length         = 0;
    parser->discard        = false;
    parser->started        = false;
    parser->prefix_done    = false;
    parser->recovery_token = 0;
    parser->failed         = error.code == TB_MI_NOMEM;
    if (fatal)
        parser->halted = error.code;

    if (token && !fatal)
        parser->recovery.release(parser->recovery.context, token, rejected);
    if (!rejected)
        emit(context, record, record ? NULL : &error);

    return parser->failed ? TB_MI_NOMEM : parser->halted;
}


TbMiStatus_e tb_mi_feed(TbMiParser_t *parser, const char *data, size_t length, tb_mi_emit_fn emit,
                        void *context)
{
    if (parser == NULL || emit == NULL || (data == NULL && length != 0))
        return TB_MI_INVALID;

    if (parser->failed)
        return TB_MI_NOMEM;
    if (parser->halted != TB_MI_OK)
        return parser->halted;

    for (size_t i = 0; i < length; ++i) {
        char c = data[i];
        if (parser->skip_lf) {
            parser->skip_lf = false;
            if (c == '\n')
                continue;
        }
        if (c == '\r' || c == '\n') {
            TbMiStatus_e status = emit_line(parser, emit, context, false);
            if (status != TB_MI_OK)
                return status;

            parser->skip_lf = c == '\r';
            continue;
        }
        if (parser->discard)
            continue;

        if (!parser->started) {
            parser->started = true;
            if (parser->recovery.clock)
                parser->first_ms = parser->recovery.clock(parser->recovery.context);
        }
        claim_prefix(parser, c);
        if (tb_mi_parser_expire(parser, emit, context) != TB_MI_OK)
            return parser->halted;

        size_t maximum = parser->recovery_token ? TB_MI_REJECTION_BYTES : TB_MI_MAX_RECORD_BYTES;
        if (parser->recovery_token && parser->length == maximum) {
            TbMiError_t error = {
                .code    = TB_MI_LIMIT,
                .offset  = maximum,
                .message = "record exceeds rejection byte limit"
            };
            parser->halted = error.code;
            emit(context, NULL, &error);
            return error.code;
        }
        if (parser->length == maximum) {
            parser->discard = true;
            parser->length  = 0;
            continue;
        }
        if (parser->length == parser->capacity) {
            size_t capacity = parser->capacity == 0 ? 256 : parser->capacity * 2;
            if (capacity > maximum)
                capacity = maximum;
            char *buffer = realloc(parser->buffer, capacity);
            if (buffer == NULL) {
                TbMiError_t error = {
                    TB_MI_NOMEM,
                    parser->length,
                    "out of memory buffering record"
                };

                parser->failed = true;
                emit(context, NULL, &error);
                return TB_MI_NOMEM;
            }
            parser->buffer   = buffer;
            parser->capacity = capacity;
        }
        parser->buffer[parser->length++] = c;
    }

    return TB_MI_OK;
}


TbMiStatus_e tb_mi_finish(TbMiParser_t *parser, tb_mi_emit_fn emit, void *context)
{
    if (parser == NULL || emit == NULL)
        return TB_MI_INVALID;

    if (parser->failed)
        return TB_MI_NOMEM;
    if (parser->halted != TB_MI_OK)
        return parser->halted;

    TbMiStatus_e status = emit_line(parser, emit, context, true);
    parser->skip_lf = false;

    return status;
}


void tb_mi_parser_destroy(TbMiParser_t *parser)
{
    if (parser != NULL) {
        free(parser->buffer);
        memset(parser, 0, sizeof(*parser));
    }
}
