/* Copyright (c) 2026 bhgv
 * EN: Assemble a one-frame SWF for Player or AIR from already compiled ABC blocks.
 * RU: Собрать однокадровый SWF для Player или AIR из скомпилированных блоков ABC.
 */
#include "internal.h"
#include <stdlib.h>
#include <string.h>

#define SWL_SWF_TAG_END 0U            /* End of the root tag stream. / Конец потока тегов. */
#define SWL_SWF_TAG_SHOW_FRAME 1U     /* Present the root frame. / Показать кадр. */
#define SWL_SWF_TAG_ATTRIBUTES 69U    /* Document flags. / Флаги документа. */
#define SWL_SWF_TAG_SYMBOL_CLASS 76U  /* Character-to-class mapping. / Привязка класса. */
#define SWL_SWF_TAG_DO_ABC 82U        /* Flags, name and ABC body. / Флаги, имя и тело ABC. */


/* EN: Append one block's header and borrowed payload to movie. Check the
 * supported ABC version and lengths before publishing any part of the movie.
 * RU: Добавить заголовок и данные блока в movie. До публикации фильма
 * проверить длину блока и версию ABC. */
static int write_block(Buffer *movie, const SwlAbcBlock *block)
{
    const unsigned char version[] = {16, 0, 46, 0}; /* ABC minor and major words. / Слова версии ABC. */
    const char *name = block->name ? block->name : "";
    size_t length = strlen(name);
    if (!block->data || block->size < sizeof(version) || block->size > SWL_LIMIT ||
        length > SWL_LIMIT - 5U || block->size > SWL_LIMIT - length - 5U ||
        (block->lazy != 0 && block->lazy != 1) || memcmp(block->data, version, sizeof(version)) != 0)
    {
        return 0;
    }
    swl_tag_header(movie, SWL_SWF_TAG_DO_ABC, 4 + length + 1 + block->size);
    swl_dword(movie, (uint32_t)block->lazy);
    swl_bytes(movie, name, length + 1);
    swl_bytes(movie, block->data, block->size);
    return 1;
}


/* EN/RU: See internal.h. / См. internal.h. */
int swl_abc_tags(Buffer *movie, const SwlAbcBlock *blocks, size_t count,
    const char *document_class, char *error, size_t capacity)
{
    const size_t class_length = document_class ? strlen(document_class) : 0;
    if (!blocks || !count || count > SWL_OBJECT_LIMIT ||
        (document_class && (!class_length || class_length > SWL_LIMIT - 5U)))
    {
        return swl_fail(error, capacity, "invalid SWF 9 link options");
    }
    for (size_t i = 0; i < count && !movie->failed; ++i)
    {
        if (!write_block(movie, &blocks[i]))
        {
            return swl_fail(error, capacity, "invalid ABC block or version");
        }
    }
    if (document_class)
    {
        swl_tag_header(movie, SWL_SWF_TAG_SYMBOL_CLASS, 4 + class_length + 1);
        swl_word(movie, 1);
        swl_word(movie, 0);
        swl_bytes(movie, document_class, class_length + 1);
    }
    return 1;
}


/* EN/RU: See swl.h. / См. swl.h. */
int swl_is_air_target(unsigned swf_version)
{
    return swf_version == 44 || swf_version == 50 || swf_version == 51;
}


/* EN: Shared exact target policy for one-frame, timeline and SWC projects.
 * RU: Общий договор точной версии для однокадровых, timeline и SWC-проектов. */
int swl_validate_abc_target(unsigned swf_version, SwlAbcEncoding encoding,
    char *error, size_t capacity)
{
    if (encoding == SWL_ABC_AIR_FWS || encoding == SWL_ABC_AIR_CWS)
    {
        return swl_is_air_target(swf_version) ||
            swl_fail(error, capacity, "invalid AIR SWF target");
    }
    if (swf_version < SWL_ABC_MIN_VERSION || swf_version > SWL_ABC_MAX_VERSION ||
        (encoding != SWL_ABC_FWS && encoding != SWL_ABC_CWS && encoding != SWL_ABC_ZWS) ||
        (encoding == SWL_ABC_ZWS && swf_version < SWL_ZWS_MIN_VERSION))
    {
        return swl_fail(error, capacity, swf_version == 9 ? "invalid SWF 9 link options" : "invalid ABC movie target or options");
    }
    if (encoding == SWL_ABC_ZWS && !swl_zws_available())
    {
        return swl_fail(error, capacity, "ZWS encoder not built (SWL_ENABLE_ZWS)");
    }
    return 1;
}


/* EN/RU: See swl.h. / См. swl.h. */
int swl_link_abc_movie_ex(const SwlOptions *options, const SwlAbcBlock *blocks, size_t count,
    const char *document_class, unsigned swf_version, SwlAbcEncoding encoding,
    SwlWriter writer, void *user, char *error, size_t capacity)
{
    SwlOptions stage;
    if (!writer || !swl_resolve_options(options, &stage))
    {
        return swl_fail(error, capacity, swf_version == 9 ? "invalid SWF 9 link options" : "invalid ABC movie target or options");
    }
    if (!swl_validate_abc_target(swf_version, encoding, error, capacity))
    {
        return 0;
    }
    Buffer movie = {0};
    const unsigned char header[8] = {'F', 'W', 'S', (unsigned char)swf_version};
    const unsigned char attributes[4] = {SWL_SWF_AS3, 0, 0, 0};
    swl_bytes(&movie, header, sizeof(header));
    swl_rect(&movie, stage.width, stage.height);
    swl_word(&movie, stage.frames_per_second << 8);
    swl_word(&movie, 1);
    swl_tag(&movie, SWL_SWF_TAG_ATTRIBUTES, attributes, sizeof(attributes));
    if (!swl_abc_tags(&movie, blocks, count, document_class, error, capacity))
    {
        free(movie.data);
        return 0;
    }
    swl_tag(&movie, SWL_SWF_TAG_SHOW_FRAME, NULL, 0);
    swl_tag(&movie, SWL_SWF_TAG_END, NULL, 0);
    return swl_finish_movie(&movie, encoding, writer, user, error, capacity);
}


/* EN: Preserve the binary and semantic contract of the original SWF9 API.
 * RU: Сохранить бинарный и семантический договор исходного API SWF9. */
int swl_link_abc_movie(const SwlOptions *options, const SwlAbcBlock *blocks, size_t count,
    const char *document_class, int compressed, SwlWriter writer, void *user, char *error, size_t capacity)
{
    if (compressed != 0 && compressed != 1)
    {
        return swl_fail(error, capacity, "invalid SWF 9 link options");
    }
    return swl_link_abc_movie_ex(options, blocks, count, document_class, 9,
        compressed ? SWL_ABC_CWS : SWL_ABC_FWS, writer, user, error, capacity);
}
