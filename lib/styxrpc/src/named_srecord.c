/* Copyright (c) 2026 bhgv
 * EN: Validate named S-records and resolve built-in schema names for inspection.
 * RU: Проверять именованные S-записи и определять встроенные имена схем для просмотра.
 */
#include "styxrpc/named_srecord.h"
#include "styxrpc/named_cell.h"


/* EN: Check the body width of each exact integer schema.
 * RU: Проверить ширину тела у каждой точной целочисленной схемы. */
static int integer_body_ok(const FVM_SUnified *view)
{
    switch (view->tag)
    {
    case STYXRPC_SRECORD_INT32:
        return view->body_size == 4;
    case STYXRPC_SRECORD_BYTE:
        return view->body_size == 1;
    case STYXRPC_SRECORD_INT64:
        return view->body_size == 8;
    default:
        return 1;
    }
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
int styxrpc_named_srecord_has_children(unsigned long tag)
{
    return tag >= STYXRPC_SRECORD_SEQUENCE && tag <= STYXRPC_SRECORD_STRUCTURE;
}


/* EN: Check each child's placement and the previous typed field limits.
 * RU: Проверить место дочерней записи и существующие пределы типизированных полей. */
static int child_ok(unsigned long outer, size_t index, unsigned long tag)
{
    if (outer == STYXRPC_SRECORD_VECTOR)
    {
        return index < STYXRPC_NAMED_VECTOR_SLOTS &&
            (tag == STYXRPC_NAMED_VALUE || (tag >= STYXRPC_NAMED_NUMBER && tag <= STYXRPC_NAMED_CELL_REF));
    }
    if (outer == STYXRPC_SRECORD_STRUCTURE)
    {
        if (index > 2U * STYXRPC_NAMED_ATTACHMENTS)
        {
            return 0;
        }
        if (!index)
        {
            return tag == STYXRPC_NAMED_VALUE;
        }
        return (index & 1U) ? tag == STYXRPC_SRECORD_PATH :
            (tag == STYXRPC_NAMED_CELL_REF || tag == STYXRPC_NAMED_MODULE_REF);
    }
    return tag != 0;
}


/* EN: Check all child CRCs and container geometry within the nesting limit.
 * RU: Проверить CRC всех детей и геометрию контейнера в пределах глубины. */
static int children_ok(const FVM_SUnified *view, unsigned depth, int containers)
{
    size_t count = 0;
    for (size_t offset = 0; offset < view->body_size; ++count)
    {
        FVM_SUnified child;
        if (fvm_sunified_read(view->body + offset, view->body_size - offset,
            STYXRPC_NAMED_MAX, &child) != FVM_S_OK || !child_ok(view->tag, count, child.tag) ||
            !integer_body_ok(&child))
        {
            return 0;
        }
        if ((child.tag == STYXRPC_SRECORD_SEQUENCE ||
            (containers && styxrpc_named_srecord_has_children(child.tag))) &&
            (depth == STYXRPC_SRECORD_DEPTH || !children_ok(&child, depth + 1U, containers)))
        {
            return 0;
        }
        offset += child.size;
    }
    if (view->tag == STYXRPC_SRECORD_STRUCTURE)
    {
        return count >= 3U && (count & 1U);
    }
    return view->tag == STYXRPC_SRECORD_SEQUENCE || count != 0;
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
int styxrpc_named_srecord_read_profile(const void *frame, size_t size, int containers, FVM_SUnified *view)
{
    FVM_SUnified next;
    if (!view || size > STYXRPC_NAMED_MAX ||
        fvm_sunified_read(frame, size, STYXRPC_NAMED_MAX, &next) != FVM_S_OK ||
        next.size != size || !next.tag || !integer_body_ok(&next) ||
        ((next.tag == STYXRPC_SRECORD_SEQUENCE || (containers && styxrpc_named_srecord_has_children(next.tag))) &&
            !children_ok(&next, 1, containers)))
    {
        return 0;
    }
    *view = next;
    return 1;
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
int styxrpc_named_srecord_read(const void *frame, size_t size, FVM_SUnified *view)
{
    return styxrpc_named_srecord_read_profile(frame, size, 1, view);
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
const char *styxrpc_named_srecord_name(unsigned long tag)
{
    static const char *const names[] = {NULL, "Graph", "IntRef", "Number", "String", "Boolean",
        "null", "undefined", "CellRef", "ModuleRef", "Vector", "Structure", "SRecordData", "SRecordSequence",
        "Vector", "Structure", "Path", "CarrierTicket", "Int32", "Byte", "Int64"};
    return tag < sizeof(names) / sizeof(*names) ? names[tag] : NULL;
}


/* EN: Classify a validated frame recursively. A ticket may occur only as the
 * complete carrier packet, never inside a user frame sent to reserve.
 * RU: Классифицировать проверенный кадр рекурсивно. Жетон допустим только
 * в полном пакете носителя, а не внутри резервируемой записи. */
static int carrier_class(const FVM_SUnified *record)
{
    if (record->tag == STYXRPC_SRECORD_TICKET)
    {
        return 0;
    }
    if (record->tag == STYXRPC_NAMED_CELL_REF || record->tag == STYXRPC_NAMED_VECTOR ||
        record->tag == STYXRPC_NAMED_STRUCTURED)
    {
        return 2;
    }
    if (!styxrpc_named_srecord_has_children(record->tag))
    {
        return 1;
    }
    int result = 1;
    FVM_SUnified child;
    for (size_t offset = 0; offset < record->body_size; offset += child.size)
    {
        if (fvm_sunified_read(record->body + offset, record->body_size - offset,
            STYXRPC_NAMED_CARRIER_MAX, &child) != FVM_S_OK)
        {
            return 0;
        }
        int classification = carrier_class(&child);
        if (!classification)
        {
            return 0;
        }
        if (classification > result)
        {
            result = classification;
        }
    }
    return result;
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
int styxrpc_named_carrier_class(const void *frame, size_t size)
{
    FVM_SUnified record;
    return size <= STYXRPC_NAMED_CARRIER_MAX && styxrpc_named_srecord_read(frame, size, &record) ?
        carrier_class(&record) : 0;
}
