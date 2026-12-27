/* Copyright (c) 2026 bhgv
 * EN: Check the FLV AVC envelope without using copyrighted or binary fixtures.
 * RU: Проверить оболочку FLV AVC без защищённых или бинарных тестовых файлов.
 */
#include "../src/standard/connection/flv_avc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* EN: These are structural test records, not decodable H.264 pictures.
 * RU: Это структурные тестовые записи, а не декодируемые кадры H.264. */
static const unsigned char configuration[] = {
    1, 66, 0, 30, 0xff, 0xe1, 0, 2, 0x67, 0x00, 1, 0, 2, 0x68, 0x00
};
static const unsigned char high_configuration[] = {
    1, 100, 0, 40, 0xfd, 0xe1, 0, 2, 0x67, 0, 1, 0, 2, 0x68, 0,
    0xfd, 0xf8, 0xf8, 1, 0, 2, 0x6d, 0
};
static const unsigned char access_unit[] = {0, 0, 0, 2, 0x09, 0xf0, 0, 0, 0, 2, 0x65, 0};
static const unsigned char access_one[] = {1, 0x61};
static const unsigned char access_two[] = {0, 1, 0x65};

static void check(int ok, const char *description)
{
    if (!ok)
    {
        fprintf(stderr, "%s\n", description);
        exit(EXIT_FAILURE);
    }
}


/* EN: Signed composition offsets include the whole 24-bit range.
 * RU: Знаковые смещения композиции покрывают весь диапазон 24 бита. */
static void headers(void)
{
    FVM_FLVAVCPacket packet;
    unsigned char input[] = {1, 0x80, 0, 0, 0x22};
    check(fvm_flv_avc_packet(input, sizeof(input), &packet) == FVM_OK &&
        packet.kind == FVM_FLV_AVC_ACCESS_UNIT && packet.composition_ms == -8388608L &&
        packet.data == input + 4 && packet.size == 1, "negative composition");
    input[1] = 0x7f;
    input[2] = input[3] = 0xff;
    check(fvm_flv_avc_packet(input, sizeof(input), &packet) == FVM_OK &&
        packet.composition_ms == 8388607L, "positive composition");
    input[0] = 0;
    check(fvm_flv_avc_packet(input, sizeof(input), &packet) == FVM_INVALID_ARGUMENT &&
        packet.kind == FVM_FLV_AVC_ACCESS_UNIT, "configuration composition must be zero");
    input[0] = 2;
    input[1] = input[2] = input[3] = 0;
    check(fvm_flv_avc_packet(input, sizeof(input), &packet) == FVM_INVALID_ARGUMENT,
        "EOS has no payload");
    check(fvm_flv_avc_packet(input, 4, &packet) == FVM_OK &&
        packet.kind == FVM_FLV_AVC_END && packet.size == 0, "valid EOS");
    input[0] = 1;
    check(fvm_flv_avc_packet(input, 4, &packet) == FVM_INVALID_ARGUMENT, "empty access unit");
    input[0] = 3;
    check(fvm_flv_avc_packet(input, sizeof(input), &packet) == FVM_INVALID_ARGUMENT, "unknown packet kind");
}


/* EN: Counted NAL bytes and the extended config cannot run beyond the input.
 * RU: Счётные байты NAL и расширенная конфигурация не выходят за пределы ввода. */
static void configurations(void)
{
    unsigned char broken[sizeof(configuration)];
    unsigned int prefix = 0;
    size_t i;
    check(fvm_flv_avc_configuration(configuration, sizeof(configuration), &prefix) == FVM_OK &&
        prefix == 4, "four-byte NAL length");
    check(fvm_flv_avc_configuration(high_configuration, sizeof(high_configuration), &prefix) == FVM_OK &&
        prefix == 2, "high profile extension");
    for (i = 0; i < sizeof(configuration); ++i)
    {
        check(fvm_flv_avc_configuration(configuration, i, &prefix) == FVM_INVALID_ARGUMENT &&
            prefix == 2, "truncate every byte without changing output");
    }
    memcpy(broken, configuration, sizeof(broken));
    broken[4] = 0xfe;
    check(fvm_flv_avc_configuration(broken, sizeof(broken), &prefix) == FVM_INVALID_ARGUMENT,
        "reserved three-byte NAL length");
    broken[4] = 0xfc;
    check(fvm_flv_avc_configuration(broken, sizeof(broken), &prefix) == FVM_OK &&
        prefix == 1, "one-byte NAL length");
    broken[8] = 0x68;
    check(fvm_flv_avc_configuration(broken, sizeof(broken), &prefix) == FVM_INVALID_ARGUMENT,
        "wrong SPS NAL type");
    memcpy(broken, configuration, sizeof(broken));
    broken[6] = 0xff;
    check(fvm_flv_avc_configuration(broken, sizeof(broken), &prefix) == FVM_INVALID_ARGUMENT,
        "SPS length beyond configuration");
}


/* EN: Reject truncated envelopes, oversized lengths and forbidden NAL headers.
 * RU: Отклонить обрезанные пакеты, чрезмерную длину и запрещённые заголовки NAL. */
static void units(void)
{
    unsigned char bad[sizeof(access_unit)];
    int idr = -1;
    check(fvm_flv_avc_access_unit(access_unit, sizeof(access_unit), 4, &idr) == FVM_OK &&
        idr == 1, "IDR follows AUD");
    check(fvm_flv_avc_access_unit(access_one, sizeof(access_one), 1, &idr) == FVM_OK &&
        idr == 0, "non-IDR");
    check(fvm_flv_avc_access_unit(access_two, sizeof(access_two), 2, &idr) == FVM_OK &&
        idr == 1, "two-byte prefix");
    check(fvm_flv_avc_access_unit(access_unit, sizeof(access_unit) - 1, 4, &idr) == FVM_INVALID_ARGUMENT &&
        idr == 1, "truncated second NAL");
    memcpy(bad, access_unit, sizeof(bad));
    bad[0] = 0xff;
    check(fvm_flv_avc_access_unit(bad, sizeof(bad), 4, &idr) == FVM_INVALID_ARGUMENT, "overflowing NAL");
    memcpy(bad, access_unit, sizeof(bad));
    bad[4] = 0x89;
    check(fvm_flv_avc_access_unit(bad, sizeof(bad), 4, &idr) == FVM_INVALID_ARGUMENT,
        "forbidden NAL header");
    bad[4] = 0;
    check(fvm_flv_avc_access_unit(bad, sizeof(bad), 4, &idr) == FVM_INVALID_ARGUMENT,
        "unspecified NAL type");
    bad[4] = 9;
    bad[3] = 0;
    check(fvm_flv_avc_access_unit(bad, sizeof(bad), 4, &idr) == FVM_INVALID_ARGUMENT,
        "zero NAL length");
}


int main(void)
{
    headers();
    configurations();
    units();
    puts("PASS FLV AVC envelopes and signed composition offsets");
    return EXIT_SUCCESS;
}
