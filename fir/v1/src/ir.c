/* Copyright (c) 2026 bhgv
 * EN: Share canonical FIR spellings between the verifier, printer and Coco/R parser.
 * RU: Согласовывать имена FIR в проверке, печати и парсере Coco/R.
 */
#include "builder.h"
#include "fir_abc_display.h"
#include "fir_abc_names.h"
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <inttypes.h>
#include <stdlib.h>


/* Shared bounded UTF-8 validator from fir1_io; no parser or VM state is acquired. */
extern int fir_utf8(const unsigned char *, size_t);


/* Format a bounded verifier diagnostic and return failure. */
static int fail(char *error, size_t cap, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vsnprintf(error, cap, format, args);
    va_end(args);
    return 0;
}


/* Public IR spelling has the same bounded ASCII grammar as .fir input. */
static int symbol_name(const char *text, char prefix)
{
    size_t i;
    if (!memchr(text, 0, FIR_TEXT) || text[0] != prefix || !text[1])
    {
        return 0;
    }
    for (i = 1; text[i]; ++i)
    {
        unsigned ch = (unsigned char)text[i];
        if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '_' ||
              (i > 1 && ((ch >= '0' && ch <= '9') || ch == '.'))))
        {
            return 0;
        }
    }
    return 1;
}

static const char *const types[] = {
    "void",      "i32",         "f64",        "bool",      "string",    "any",       "channel",     "i64",
    "table.big", "table.slot",  "big.range",  "keys",      "table.key", "bool.slot", "table.range", "string.range",
    "i64.slot",  "string.cell", "table.cell", "keys.cell", "key.cell",  "i32.slot",  "f64.slot", "as.args", "as.slot"};


/* EN: Return the canonical spelling of a checked FIR type.
 * RU: Вернуть каноническое имя проверенного типа FIR. */
const char *fir_type_spelling(FirType type)
{
    return types[type];
}


static const char *const ops[] = {"const.i32",
                                  "const.f64",
                                  "const.bool",
                                  "const.string",
                                  "copy",
                                  "i32.add.wrap",
                                  "i32.sub.wrap",
                                  "i32.mul.wrap",
                                  "i32.lt.signed",
                                  "i32.eq",
                                  "f64.add",
                                  "f64.sub",
                                  "f64.mul",
                                  "f64.div",
                                  "as.add",
                                  "as.to_number",
                                  "limbo.chan_create",
                                  "limbo.chan_recv",
                                  "trace",
                                  "limbo.chan_send",
                                  "limbo.chan_close",
                                  "if",
                                  "jump",
                                  "return",
                                  "const.i64",
                                  "table.new",
                                  "table.index",
                                  "table.load",
                                  "table.store",
                                  "table.len",
                                  "range.big",
                                  "table.slice",
                                  "table.keys",
                                  "keys.len",
                                  "keys.at",
                                  "value.type",
                                  "value.big",
                                  "value.text",
                                  "big.add",
                                  "big.sub",
                                  "big.mul",
                                  "big.neg",
                                  "big.div",
                                  "big.mod",
                                  "big.and",
                                  "big.or",
                                  "big.xor",
                                  "big.not",
                                  "big.lt.signed",
                                  "big.eq",
                                  "value.int",
                                  "big.shl",
                                  "big.shr",
                                  "table.count",
                                  "table.has",
                                  "table.delete",
                                  "bool.local",
                                  "bool.store",
                                  "bool.load",
                                  "string.len",
                                  "string.at",
                                  "string.slice",
                                  "i32.div.signed",
                                  "i32.mod.signed",
                                  "string.concat",
                                  "string.eq",
                                  "i32.shl.checked",
                                  "i32.shr.checked",
                                  "string.lt",
                                  "table.range",
                                  "table.splice",
                                  "string.range",
                                  "string.splice",
                                  "string.char.range",
                                  "rune.text",
                                  "table.lock",
                                  "table.unlock",
                                  "big.local",
                                  "big.load",
                                  "big.store",
                                  "ref.local",
                                  "ref.load",
                                  "ref.store",
                                  "ref.nil",
                                  "as.global_get",
                                  "as.global_set",
                                  "as.member_set",
                                  "i32.and",
                                  "i32.or",
                                  "i32.xor",
                                  "bool.not",
                                  "bool.eq",
                                  "f64.eq",
                                  "f64.lt",
                                  "f64.le",
                                  "i32.local",
                                  "i32.store",
                                  "i32.load",
                                  "f64.local",
                                  "f64.store",
                                  "f64.load",
                                  "as.member_call",
                                  "as.to_boolean",
                                  "as.arg",
                                  "as.member_call_args",
                                  "as.member_get",
                                  "as.member_put",
                                  "as.local_set",
                                  "as.worker",
                                  "as.mod",
                                  "as.bitand",
                                  "as.bitor",
                                  "as.bitxor",
                                  "as.shl",
                                  "as.shr",
                                  "as.ushr",
                                  "as.construct",
                                  "as.local",
                                  "as.store",
                                  "as.load",
                                  "as.lt",
                                  "as.gt",
                                  "as.le",
                                  "as.ge",
                                  "as.eq",
                                  "as.strict_eq",
                                  "abc.param",
                                  "abc.call",
                                  "abc.get",
                                  "abc.set",
                                  "abc.invoke",
                                  "abc.function",
                                  "abc.method",
                                  "abc.bound",
                                  "abc.call_void",
                                  "abc.coerce",
                                  "abc.nullish",
                                  "abc.as_type",
                                  "abc.is_type",
                                  "abc.static_get",
                                  "abc.static_set",
                                  "abc.static_call",
                                  "abc.static_void",
                                  "abc.debug_local",
                                  "abc.in",
                                  "abc.instanceof",
                                  "abc.is_type_late",
                                  "abc.as_type_late",
                                  "abc.array_literal",
                                  "abc.object_literal",
                                  "abc.hasnext2",
                                  "abc.nextname",
                                  "abc.nextvalue",
                                  "abc.throw",
                                  "abc.try",
                                  "abc.catch", "abc.local_ref", "abc.typed_local_ref", "abc.apply",
                                  "abc.task_closure", "abc.task_captures", "abc.capture_ref", "abc.apply_type"};


/* Map a private retained-cell type to its exact source payload type.
 * cell is a copied enum; return T_VOID for unsupported/noncell types. No owner,
 * allocation or mutable state is accessed; verification remains serial. */

#include "ir_lease_verify.inc"
#include "ir_verify.inc"
#include "ir_io.inc"
