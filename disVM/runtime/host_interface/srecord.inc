/* Copyright (c) 2026 bhgv
 * EN: Hand the shared alloc-free S-record codec an owner-local Limbo byte array.
 * RU: Передать общему кодеку S-записей байтовый массив владельца Limbo.
 */
#include "flashvm/sunified.h"

#define NAMED_WIRE_MAX 65536U /* Counted named-port frame quota. */
#define METADATA_FIELDS 5U    /* UInt32 fields: wire size, L, body size, tag, CRC. */
#define METADATA_SIZE (METADATA_FIELDS * 4U + 2U) /* Fields followed by CRC width and CRC5. */


/* [GC:] EN: Replace the rooted return slot with a freshly allocated owner-local array.
 * RU: Передать новый массив владельца в корневой результирующий слот. */
static void return_bytes(Array **slot, Array *value)
{
    Array *old = dvm_sys_owner(slot);
    memmove(slot, &value, sizeof(value));
    destroy(old);
}


/* [GC:] EN: Measure then pack body and tag directly into a new bounded byte array.
 * RU: Измерить и записать тело и тег прямо в новый ограниченный массив байтов. */
void Unibus_srecordpack(void *frame)
{
    F_Unibus_srecordpack call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Unibus_srecordpack, ret), sizeof(*call.ret));
    size_t length = call.body == H ? 0 : (size_t)call.body->len;
    const void *input = length ? call.body->data : NULL;
    size_t size;
    if (call.tag < 0 || (uvlong)call.tag > FVM_SRECORD_U32 ||
        fvm_sunified_write((unsigned long)call.tag, input, length, NULL, 0, &size) != FVM_S_OK ||
        size > NAMED_WIRE_MAX)
    {
        error("invalid S-record body");
    }
    Array *result = H2D(Array *, heaparray(&Tbyte, (int)size));
    if (fvm_sunified_write((unsigned long)call.tag, input, length, result->data, size, &size) != FVM_S_OK)
    {
        destroy(result);
        error("cannot pack S-record");
    }
    return_bytes(call.ret, result);
}


/* [GC:] EN: Read one record at offset, including when another record follows it.
 * Publish the verified numeric metadata in a fixed internal byte-array layout.
 * RU: Проверить одну запись с offset и вернуть её числовые метаданные. */
void Unibus_srecordinfo(void *frame)
{
    F_Unibus_srecordinfo call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Unibus_srecordinfo, ret), sizeof(*call.ret));
    FVM_SUnified view;
    if (call.wire == H || call.offset < 0 || call.offset >= call.wire->len ||
        fvm_sunified_read(call.wire->data + call.offset, (size_t)(call.wire->len - call.offset),
            NAMED_WIRE_MAX, &view) != FVM_S_OK || view.size > NAMED_WIRE_MAX)
    {
        error("invalid S-record");
    }
    const unsigned long numbers[METADATA_FIELDS] = {view.size, view.length, view.body_size, view.tag, view.crc};
    Array *result = H2D(Array *, heaparray(&Tbyte, METADATA_SIZE));
    for (unsigned i = 0; i < METADATA_FIELDS; ++i)
    {
        for (unsigned j = 0; j < 4; ++j)
        {
            result->data[4U * i + j] = (unsigned char)(numbers[i] >> (8U * (3U - j)));
        }
    }
    result->data[METADATA_SIZE - 2] = (unsigned char)view.crc_width;
    result->data[METADATA_SIZE - 1] = (unsigned char)view.crc5;
    return_bytes(call.ret, result);
}
