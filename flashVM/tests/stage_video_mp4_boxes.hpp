/* Copyright (c) 2026 bhgv
 * [GC:] EN: Generate moov boxes with versioned matrices and Spatial Media v1.
 * RU: Сгенерировать блоки moov с матрицами разных версий и Spatial Media v1.
 */
#ifndef FVM_TEST_STAGE_VIDEO_MP4_BOXES_HPP
#define FVM_TEST_STAGE_VIDEO_MP4_BOXES_HPP /* Test fixture / Тестовые данные. */

namespace mp4_fixture
{
using stage_video_fixture::big;
const char xml[] = "<p>360\xc2\xb0</p>"; /* Counted UTF-8 / Текст UTF-8. */


/* EN: Append a child with optional extended size to out from type and body.
 * RU: Записать в out блок type с телом body и, по флагу large, расширенным размером. */
void box(Bytes &out, const char *type, const Bytes &body, bool large = false)
{
    big(out, large ? 1 : body.size() + 8, 4);
    for (size_t i = 0; i < 4; ++i)
    {
        out.push_back(type[i]);
    }
    if (large)
    {
        big(out, 0, 4);
        big(out, body.size() + 16, 4);
    }
    for (size_t i = 0; i < body.size(); ++i)
    {
        out.push_back(body[i]);
    }
}


/* EN: Create a v0 movie or v1 track matrix. Test signed fields and translation.
 * RU: Создать матрицу файла v0 или дорожки v1 с переносом и знаковыми полями. */
Bytes header_box(bool track)
{
    Bytes result(track ? 52 : 36);
    result[0] = track ? 1 : 0;
    big(result, track ? 0 : 0xffff0000UL, 4);
    big(result, track ? 0xffff0000UL : 0, 4);
    big(result, 0, 4);
    big(result, track ? 65536 : 0, 4);
    big(result, track ? 0 : 0xffff0000UL, 4);
    big(result, 0, 4);
    big(result, 0xfffe8000UL, 4);
    big(result, 0, 4);
    big(result, 0x40000000UL, 4);
    result.resize(result.size() + (track ? 8 : 28));
    return result;
}


/* EN: Mix an audio track and a video track with n UUIDs. Optionally add
 * another video, malformed UTF-8 or an excessive number of empty boxes.
 * RU: Смешать звук и видео с n UUID. При необходимости добавить второе видео,
 * неверный UTF-8 или слишком много пустых блоков. */
Bytes source(unsigned n, bool duplicate = false, bool broken = false, bool excess = false)
{
    const unsigned char id[] = {255,204,130,99,248,85,74,147,136,20,88,122,2,82,31,221};
    Bytes moov, result;
    box(moov, "mvhd", header_box(false));
    for (unsigned i = 0; i < (duplicate ? 3U : 2U); ++i)
    {
        Bytes hdlr(8), mdia, trak, uuid;
        big(hdlr, i ? 0x76696465UL : 0x736f756eUL, 4);
        hdlr.resize(24);
        box(mdia, "hdlr", hdlr);
        box(trak, "tkhd", header_box(true));
        uuid.assign(id, id + sizeof(id));
        for (size_t k = 0; k < sizeof(xml) - 1; ++k)
        {
            uuid.push_back(static_cast<unsigned char>(xml[k]));
        }
        if (broken || !i)
        {
            uuid[16] = 0xff;
        }
        for (unsigned k = 0; k < n; ++k)
        {
            box(trak, "uuid", uuid, !k);
            uuid[19] = '4';
        }
        uuid[0] = 0;
        box(trak, "uuid", uuid);
        box(trak, "mdia", mdia);
        box(moov, "trak", trak);
    }
    if (excess)
    {
        for (unsigned i = 0; i < 4096; ++i)
        {
            box(moov, "free", Bytes());
        }
    }
    box(result, "moov", moov, true);
    return result;
}
}
#endif
