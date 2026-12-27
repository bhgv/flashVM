/* Copyright (c) 2026 bhgv
 * EN: Parse FLV AVC without retaining borrowed pointers beyond the call.
 * RU: Разбор FLV AVC без сохранения заимствованных указателей после вызова.
 */
#include "flv_avc.h"

#define AVC_HEADER_BYTES 4U
#define AVC_CONFIG_PREFIX 6U
#define AVC_NAL_TYPE_MASK 31U
#define AVC_NAL_FORBIDDEN 128U
#define AVC_SPS 7U
#define AVC_PPS 8U
#define AVC_SPS_EXTENSION 13U
#define AVC_IDR 5U
#define AVC_COMPOSITION_SIGN 0x800000UL /* EN: Signed 24-bit flag. RU: Знак 24 бит. */
#define AVC_COMPOSITION_RANGE 0x1000000L /* EN: Sign extension range. RU: Диапазон знака. */

/* EN: Advance over counted parameter sets without unchecked addition.
 * RU: Пропустить счётные наборы параметров без непроверенного сложения. */
static int parameter_sets(const unsigned char **data, size_t *size, unsigned int count,
                          unsigned int expected_type)
{
    while (count--)
    {
        size_t length;
        if (*size < 2)
        {
            return 0;
        }
        length = ((size_t)(*data)[0] << 8) | (*data)[1];
        *data += 2;
        *size -= 2;
        if (!length || length > *size || ((*data)[0] & AVC_NAL_FORBIDDEN) ||
            ((*data)[0] & AVC_NAL_TYPE_MASK) != expected_type)
        {
            return 0;
        }
        *data += length;
        *size -= length;
    }
    return 1;
}


/* EN: Profiles that can carry the optional extended avcC fields.
 * RU: Профили, допускающие дополнительные поля avcC. */
static int extended_profile(unsigned int profile)
{
    switch (profile)
    {
    case 44: case 83: case 86: case 100: case 110: case 118:
    case 122: case 128: case 134: case 135: case 138: case 139:
    case 144: case 244:
        return 1;
    default:
        return 0;
    }
}


/* EN/RU: See flv_avc.h. / См. flv_avc.h. */
FVM_Result fvm_flv_avc_packet(const unsigned char *data, size_t size, FVM_FLVAVCPacket *out)
{
    FVM_FLVAVCPacket packet;
    unsigned long composition;
    if (!data || !out || size < AVC_HEADER_BYTES || data[0] > FVM_FLV_AVC_END)
    {
        return FVM_INVALID_ARGUMENT;
    }
    composition = ((unsigned long)data[1] << 16) | ((unsigned long)data[2] << 8) | data[3];
    /* EN: Sign-extend a 24-bit field without implementation-defined casts.
     * RU: Расширить знак 24-битного поля без платформенно-зависимых приведений. */
    packet.composition_ms = (composition & AVC_COMPOSITION_SIGN) ?
        (long)composition - AVC_COMPOSITION_RANGE : (long)composition;
    packet.kind = (FVM_FLVAVCPacketKind)data[0];
    packet.data = data + AVC_HEADER_BYTES;
    packet.size = size - AVC_HEADER_BYTES;
    if ((packet.kind == FVM_FLV_AVC_END && packet.size) ||
        (packet.kind != FVM_FLV_AVC_END && !packet.size) ||
        (packet.kind != FVM_FLV_AVC_ACCESS_UNIT && packet.composition_ms))
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = packet;
    return FVM_OK;
}


/* EN/RU: See flv_avc.h. / См. flv_avc.h. */
FVM_Result fvm_flv_avc_configuration(const unsigned char *data, size_t size, unsigned int *nal_length)
{
    unsigned int prefix, profile, count;
    if (!data || !nal_length || size < AVC_CONFIG_PREFIX || data[0] != 1 ||
        (data[4] & 0xfcU) != 0xfcU || (data[5] & 0xe0U) != 0xe0U)
    {
        return FVM_INVALID_ARGUMENT;
    }
    profile = data[1];
    prefix = (data[4] & 3U) + 1U;
    count = data[5] & 31U;
    data += AVC_CONFIG_PREFIX;
    size -= AVC_CONFIG_PREFIX;
    if (prefix == 3 || !count || !parameter_sets(&data, &size, count, AVC_SPS) || !size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    count = *data++;
    --size;
    if (!count || !parameter_sets(&data, &size, count, AVC_PPS))
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* EN: Older muxers omit the optional high-profile extension.
     * RU: Старые мультиплексоры могут опускать необязательное расширение. */
    if (size)
    {
        if (!extended_profile(profile) || size < 4 || (data[0] & 0xfcU) != 0xfcU ||
            (data[1] & 0xf8U) != 0xf8U || (data[2] & 0xf8U) != 0xf8U ||
            (data[1] & 7U) == 7U || (data[2] & 7U) == 7U)
        {
            return FVM_INVALID_ARGUMENT;
        }
        count = data[3];
        data += 4;
        size -= 4;
        if (!parameter_sets(&data, &size, count, AVC_SPS_EXTENSION) || size)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    *nal_length = prefix;
    return FVM_OK;
}


/* EN/RU: See flv_avc.h. / См. flv_avc.h. */
FVM_Result fvm_flv_avc_access_unit(const unsigned char *data, size_t size,
                                   unsigned int nal_length, int *idr)
{
    int independent = 0;
    if (!data || !size || !idr || (nal_length != 1 && nal_length != 2 && nal_length != 4))
    {
        return FVM_INVALID_ARGUMENT;
    }
    while (size)
    {
        unsigned long length = 0;
        unsigned int i, type;
        if (size < nal_length)
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (i = 0; i < nal_length; ++i)
        {
            length = (length << 8) | data[i];
        }
        data += nal_length;
        size -= nal_length;
        if (!length || length > size || (data[0] & AVC_NAL_FORBIDDEN))
        {
            return FVM_INVALID_ARGUMENT;
        }
        type = data[0] & AVC_NAL_TYPE_MASK;
        if (!type || type >= 24U)
        {
            return FVM_INVALID_ARGUMENT;
        }
        independent |= type == AVC_IDR;
        data += (size_t)length;
        size -= (size_t)length;
    }
    *idr = independent;
    return FVM_OK;
}
