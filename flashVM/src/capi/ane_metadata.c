/* Copyright (c) 2026 bhgv
 * EN: Select exact platform metadata in the supported AIR extension descriptor
 * subset. This is inspection only; no ABI decision, library lookup or execution.
 * RU: Выбрать метаданные точной платформы в подмножестве дескриптора AIR.
 * Только проверка; нет решения об ABI, поиска или исполнения библиотек.
 */
#include "ane_xml_private.h"
#include "fre_verified.h"
#include <string.h>

static const char ns_prefix[] = "http://ns.adobe.com/air/extension/"; /* Adobe descriptor namespace / Пространство имён. */


/* EN: Read a literal nonempty scalar element named tag; preserve no text
 * normalization other than edge XML spacing. Caller validates token type.
 * RU: Прочитать непустой литерал элемента tag; нормализуются только крайние
 * пробелы XML. Тип токена проверяет вызывающий. */
static int scalar(ANE_XML *xml, const char *tag, FVM_ANESpan *value)
{
    int empty;
    return fvm_ane_xml_open(xml, tag, NULL, NULL, &empty) && !empty &&
        fvm_ane_xml_text(xml, value) && value->size &&
        fvm_ane_xml_close(xml, tag);
}


/* EN: Keep the literal or first nonempty translation in document order.
 * Validate the entire list even after choosing a value.
 * RU: Сохранить литерал или первый непустой перевод в порядке документа.
 * Проверить весь список даже после выбора значения. */
static int display(ANE_XML *xml, const char *tag, FVM_ANESpan *chosen)
{
    FVM_ANESpan text;
    FVM_ANESpan lang;
    int empty;
    if (!fvm_ane_xml_open(xml, tag, NULL, NULL, &empty))
    {
        return 0;
    }
    if (empty)
    {
        return 1;
    }
    if (!fvm_ane_xml_skip(xml))
    {
        return 0;
    }
    if (!fvm_ane_xml_starts(xml, "<text"))
    {
        return fvm_ane_xml_text(xml, chosen) && fvm_ane_xml_close(xml, tag);
    }
    while (fvm_ane_xml_starts(xml, "<text"))
    {
        if (!fvm_ane_xml_open(xml, "text", "xml:lang", &lang, &empty) ||
            !fvm_ane_token(lang))
        {
            return 0;
        }
        if (!empty && (!fvm_ane_xml_text(xml, &text) || !fvm_ane_xml_close(xml, "text")))
        {
            return 0;
        }
        if (!empty && text.size && !chosen->size)
        {
            *chosen = text;
        }
        if (!fvm_ane_xml_skip(xml))
        {
            return 0;
        }
    }
    return fvm_ane_xml_close(xml, tag);
}


/* EN: Consume one applicationDeployment with optional unique literal native
 * fields. The default must not declare native code. Missing non-default fields
 * are retained as absent, not assumed callable.
 * RU: Прочитать applicationDeployment с необязательными уникальными полями.
 * default не объявляет нативный код. У прочих отсутствие полей сохраняется,
 * возможность вызова не предполагается. */
static int application(ANE_XML *xml, FVM_ANEInfo *entry)
{
    int empty;
    entry->deployment = FVM_ANE_APPLICATION;
    if (!fvm_ane_xml_open(xml, "applicationDeployment", NULL, NULL, &empty))
    {
        return 0;
    }
    if (empty)
    {
        return 1;
    }
    for (;;)
    {
        if (!fvm_ane_xml_skip(xml))
        {
            return 0;
        }
        if (fvm_ane_xml_starts(xml, "</applicationDeployment"))
        {
            break;
        }
        if (fvm_ane_xml_starts(xml, "<nativeLibrary"))
        {
            if (entry->native_library.data ||
                !scalar(xml, "nativeLibrary", &entry->native_library) ||
                !fvm_ane_token(entry->native_library))
            {
                return 0;
            }
        }
        else if (fvm_ane_xml_starts(xml, "<initializer"))
        {
            if (entry->initializer.data || !scalar(xml, "initializer", &entry->initializer) ||
                !fvm_ane_token(entry->initializer))
            {
                return 0;
            }
        }
        else if (fvm_ane_xml_starts(xml, "<finalizer"))
        {
            if (entry->finalizer.data || !scalar(xml, "finalizer", &entry->finalizer) ||
                !fvm_ane_token(entry->finalizer))
            {
                return 0;
            }
        }
        else
        {
            return 0;
        }
    }
    if (fvm_ane_span_is(entry->platform, "default") &&
        (entry->native_library.data || entry->initializer.data || entry->finalizer.data))
    {
        return 0;
    }
    return fvm_ane_xml_close(xml, "applicationDeployment");
}


/* EN: Read one complete platform entry; exactly one deployment is required.
 * RU: Прочитать полную запись платформы; требуется ровно один способ развёртывания. */
static int platform_entry(ANE_XML *xml, FVM_ANEInfo *entry)
{
    int empty;
    memset(entry, 0, sizeof(*entry));
    if (!fvm_ane_xml_open(xml, "platform", "name", &entry->platform, &empty) ||
        empty || !fvm_ane_token(entry->platform) || !fvm_ane_xml_skip(xml))
    {
        return 0;
    }
    if (fvm_ane_xml_starts(xml, "<applicationDeployment"))
    {
        if (!application(xml, entry))
        {
            return 0;
        }
    }
    else if (fvm_ane_xml_starts(xml, "<deviceDeployment"))
    {
        entry->deployment = FVM_ANE_DEVICE;
        if (fvm_ane_span_is(entry->platform, "default") ||
            !fvm_ane_xml_open(xml, "deviceDeployment", NULL, NULL, &empty) ||
            (!empty && !fvm_ane_xml_close(xml, "deviceDeployment")))
        {
            return 0;
        }
    }
    else
    {
        return 0;
    }
    return fvm_ane_xml_close(xml, "platform");
}


/* EN: Compare counted slices without normalization.
 * RU: Сравнить срезы без нормализации. */
static int same(FVM_ANESpan first, FVM_ANESpan second)
{
    return first.size == second.size &&
        (!first.size || memcmp(first.data, second.data, first.size) == 0);
}


/* EN: Validate all platform entries and reject duplicate exact names. Select
 * requested only after complete traversal. Keep at most the documented count
 * of borrowed names on stack, no allocation.
 * RU: Проверить все записи и отвергнуть повтор точного имени. Выбрать requested
 * после полного обхода. На стеке не больше объявленного числа имён, без аллокаций. */
static int platforms(ANE_XML *xml, FVM_ANESpan requested, FVM_ANEInfo *selected)
{
    FVM_ANESpan names[FVM_ANE_PLATFORM_LIMIT];
    size_t count = 0;
    int empty;
    if (!fvm_ane_xml_open(xml, "platforms", NULL, NULL, &empty) || empty)
    {
        return 0;
    }
    while (fvm_ane_xml_skip(xml) && fvm_ane_xml_starts(xml, "<platform"))
    {
        FVM_ANEInfo entry;
        size_t i;
        if (count == FVM_ANE_PLATFORM_LIMIT || !platform_entry(xml, &entry))
        {
            return 0;
        }
        for (i = 0; i < count; ++i)
        {
            if (same(names[i], entry.platform))
            {
                return 0;
            }
        }
        names[count++] = entry.platform;
        if (same(requested, entry.platform))
        {
            *selected = entry;
        }
    }
    return count && fvm_ane_xml_close(xml, "platforms");
}


/* EN: Validate the descriptor namespace and borrow its numeric version suffix.
 * RU: Проверить пространство имён дескриптора и заимствовать числовую версию. */
static int namespace_version(FVM_ANESpan *span)
{
    size_t length = sizeof(ns_prefix) - 1;
    if (span->size <= length || memcmp(span->data, ns_prefix, length))
    {
        return 0;
    }
    span->data += length;
    span->size -= length;
    return fvm_ane_version(*span);
}


/* EN: Validate the supported complete XML structure; exact platform lookup
 * precedes no native work. Inputs/results obey ane.h.
 * RU: Проверить полную поддерживаемую структуру XML; поиск платформы не
 * запускает нативный код. Входы и выходы соответствуют ane.h. */
FVM_Result fvm_ane_select_detail(const char *data, size_t size,
    const char *platform, size_t platform_size, FVM_ANEInfo *info, ANE_Display *fields)
{
    ANE_XML xml;
    ANE_Display labels;
    FVM_ANEInfo selected;
    FVM_ANESpan requested;
    FVM_ANESpan ns;
    FVM_ANESpan id;
    FVM_ANESpan version;
    int empty;
    int seen_platforms = 0;
    int seen_name = 0;
    int seen_description = 0;
    int seen_copyright = 0;
    memset(&labels, 0, sizeof(labels));
    if (!data || !platform || !info || info->struct_size != sizeof(*info) ||
        !platform_size || platform_size > FVM_ANE_DESCRIPTOR_LIMIT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    requested.data = platform;
    requested.size = platform_size;
    if (!fvm_ane_token(requested))
    {
        return FVM_INVALID_ARGUMENT;
    }
    memset(&selected, 0, sizeof(selected));
    memset(&id, 0, sizeof(id));
    memset(&version, 0, sizeof(version));
    if (!size || size > FVM_ANE_DESCRIPTOR_LIMIT ||
        !fvm_ane_xml_begin(&xml, data, size) ||
        !fvm_ane_xml_open(&xml, "extension", "xmlns", &ns, &empty) ||
        empty || !namespace_version(&ns))
    {
        return FVM_ERROR;
    }
    for (;;)
    {
        if (!fvm_ane_xml_skip(&xml))
        {
            return FVM_ERROR;
        }
        if (fvm_ane_xml_starts(&xml, "</extension"))
        {
            break;
        }
        if (fvm_ane_xml_starts(&xml, "<id"))
        {
            if (id.data || !scalar(&xml, "id", &id) || !fvm_ane_token(id))
            {
                return FVM_ERROR;
            }
        }
        else if (fvm_ane_xml_starts(&xml, "<versionNumber"))
        {
            if (version.data || !scalar(&xml, "versionNumber", &version) ||
                !fvm_ane_version(version))
            {
                return FVM_ERROR;
            }
        }
        else if (fvm_ane_xml_starts(&xml, "<platforms"))
        {
            if (seen_platforms || !platforms(&xml, requested, &selected))
            {
                return FVM_ERROR;
            }
            seen_platforms = 1;
        }
        else if (fvm_ane_xml_starts(&xml, "<name"))
        {
            if (seen_name || !display(&xml, "name", &labels.name))
            {
                return FVM_ERROR;
            }
            seen_name = 1;
        }
        else if (fvm_ane_xml_starts(&xml, "<description"))
        {
            if (seen_description || !display(&xml, "description", &labels.description))
            {
                return FVM_ERROR;
            }
            seen_description = 1;
        }
        else if (fvm_ane_xml_starts(&xml, "<copyright"))
        {
            if (seen_copyright || !display(&xml, "copyright", &labels.copyright))
            {
                return FVM_ERROR;
            }
            seen_copyright = 1;
        }
        else
        {
            return FVM_ERROR;
        }
    }
    if (!id.data || !version.data || !seen_platforms ||
        !fvm_ane_xml_close(&xml, "extension") || !fvm_ane_xml_skip(&xml) ||
        xml.at != xml.size)
    {
        return FVM_ERROR;
    }
    if (!selected.platform.data)
    {
        return FVM_NOT_FOUND;
    }
    selected.struct_size = sizeof(selected);
    selected.namespace_version = ns;
    selected.id = id;
    selected.version = version;
    if (fields)
    {
        *fields = labels;
    }
    *info = selected;
    return FVM_OK;
}


/* EN/RU: Public selection contract in ane.h / Открытый контракт в ane.h. */
FVM_Result fvm_ane_select_platform(const char *data, size_t size,
    const char *platform, size_t platform_size, FVM_ANEInfo *info)
{
    return fvm_ane_select_detail(data, size, platform, platform_size, info, NULL);
}
