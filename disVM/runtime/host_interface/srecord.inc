/* Copyright (c) 2026 bhgv
 * EN: Hand the shared alloc-free S-record codec an owner-local Limbo byte array.
 * RU: Передать общему кодеку S-записей байтовый массив владельца Limbo.
 */
#include "flashvm/sunified.h"
#ifdef DVM_TERMINAL_LAUNCH
#include "styxrpc/named_srecord.h"
#endif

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


#ifdef DVM_TERMINAL_LAUNCH
/* [GC:] EN: Copy a malloc-owned codec result into a rooted Dis array.
 * RU: Скопировать собственный результат кодека в корневой массив Dis. */
static void return_owned_bytes(unsigned char *bytes, size_t size, Array **slot)
{
    if (waserror())
    {
        free(bytes);
        nexterror();
    }
    Array *result = H2D(Array *, heaparray(&Tbyte, (int)size));
    memcpy(result->data, bytes, size);
    poperror();
    free(bytes);
    return_bytes(slot, result);
}
#endif


/* [GC:] EN: Adapt one container through the common SDK codec on the VM owner.
 * RU: Преобразовать один контейнер общим кодеком SDK у владельца VM. */
void Unibus_srecordcontainer(void *frame)
{
#ifdef DVM_TERMINAL_LAUNCH
    F_Unibus_srecordcontainer call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Unibus_srecordcontainer, ret), sizeof(*call.ret));
    if (call.wire == H || (call.pack != 0 && call.pack != 1))
    {
        error("invalid S-record container request");
    }
    unsigned char *bytes;
    size_t size;
    int ok = call.pack ?
        styxrpc_named_srecord_pack_container(call.wire->data, (size_t)call.wire->len, &bytes, &size) :
        styxrpc_named_srecord_unpack_container(call.wire->data, (size_t)call.wire->len, &bytes, &size);
    if (!ok)
    {
        error("invalid S-record container");
    }
    return_owned_bytes(bytes, size, call.ret);
#else
    USED(frame);
    error("S-record container support requires named ports");
#endif
}


/* [GC:] EN: Classify a borrowed carrier packet without I/O.
 * RU: Классифицировать заимствованный пакет носителя без ввода-вывода. */
void Unibus_srecordclass(void *frame)
{
    F_Unibus_srecordclass call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Unibus_srecordclass, ret), sizeof(*call.ret));
#ifdef DVM_TERMINAL_LAUNCH
    WORD classification = call.wire == H ? 0 :
        styxrpc_named_carrier_class(call.wire->data, (size_t)call.wire->len);
#else
    FVM_SUnified view;
    WORD classification = call.wire != H &&
        fvm_sunified_read(call.wire->data, (size_t)call.wire->len, NAMED_WIRE_MAX, &view) == FVM_S_OK &&
        view.size == (size_t)call.wire->len;
#endif
    memmove(call.ret, &classification, sizeof(classification));
}
