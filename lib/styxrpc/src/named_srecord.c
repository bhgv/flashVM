/* Copyright (c) 2026 bhgv
 * EN: Validate named S-records and resolve built-in schema names for inspection.
 * RU: Проверять именованные S-записи и определять встроенные имена схем для просмотра.
 */
#include "styxrpc/named_srecord.h"
#include "styxrpc/named_cell.h"


/* EN: Walk the explicit sequence schema, bounding nested depth.
 * RU: Проверить явную схему последовательности с ограничением глубины. */
static int sequence_ok(const FVM_SUnified *view, unsigned depth)
{
    for (size_t offset = 0; offset < view->body_size;)
    {
        FVM_SUnified child;
        if (fvm_sunified_read(view->body + offset, view->body_size - offset,
            STYXRPC_NAMED_MAX, &child) != FVM_S_OK || !child.tag)
        {
            return 0;
        }
        if (child.tag == STYXRPC_SRECORD_SEQUENCE &&
            (depth == STYXRPC_SRECORD_DEPTH || !sequence_ok(&child, depth + 1)))
        {
            return 0;
        }
        offset += child.size;
    }
    return 1;
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
int styxrpc_named_srecord_read(const void *frame, size_t size, FVM_SUnified *view)
{
    FVM_SUnified next;
    if (!view || size > STYXRPC_NAMED_MAX ||
        fvm_sunified_read(frame, size, STYXRPC_NAMED_MAX, &next) != FVM_S_OK ||
        next.size != size || !next.tag ||
        (next.tag == STYXRPC_SRECORD_SEQUENCE && !sequence_ok(&next, 1)))
    {
        return 0;
    }
    *view = next;
    return 1;
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
const char *styxrpc_named_srecord_name(unsigned long tag)
{
    static const char *const names[] = {NULL, "Graph", "IntRef", "Number", "String", "Boolean",
        "null", "undefined", "CellRef", "ModuleRef", "Vector", "Structure", "SRecordData", "SRecordSequence"};
    return tag < sizeof(names) / sizeof(*names) ? names[tag] : NULL;
}
