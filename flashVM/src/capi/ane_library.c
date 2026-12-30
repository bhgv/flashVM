/* Copyright (c) 2026 bhgv
 * EN: Bind an ANE library to the descriptor in the same archive. No native
 * loader, filesystem access or ActionScript execution occurs during inspection.
 * RU: Сверка библиотеки ANE с дескриптором из того же архива. При проверке
 * нет загрузки нативного кода, доступа к файлам или исполнения ActionScript.
 */
#include "ane_archive_private.h"
#include "ane_binary_private.h"
#include "ane_xml_private.h"
#include <stdlib.h>
#include <string.h>

static const char prefix[] = "META-INF/ANE/";  /* Archive root / Корень архива. */
static const char script[] = "library.swf";    /* AS library / Библиотека AS. */


/* EN: Accept only bounded portable selector bytes from the host.
 * RU: Проверить длину и переносимые символы селектора хоста. */
static int selector(FVM_ANESpan span)
{
    return span.data && span.size <= FVM_ANE_DESCRIPTOR_LIMIT && fvm_ane_token(span);
}


/* EN: Locate exactly the requested kind for the selected platform in archive
 * of size bytes. Both path components originate from validated XML. On success
 * member owns optional scratch, bounded by capacity and ZIP budgets.
 * RU: Найти запрошенный вид библиотеки платформы в архиве длиной size.
 * Оба компонента пути получены из проверенного XML. При успехе member владеет
 * временным буфером в пределах capacity и бюджетов ZIP. */
static FVM_Result locate(const void *archive, size_t size, const FVM_ANEInfo *selected,
    FVM_ANELibraryKind kind, size_t capacity, ANE_Member *member)
{
    FVM_ANESpan file;
    FVM_Result result;
    size_t base = sizeof(prefix) - 1;
    size_t length;
    char *path;
    if (kind == FVM_ANE_NATIVE)
    {
        if (selected->deployment != FVM_ANE_APPLICATION || !selected->native_library.data ||
            fvm_ane_span_is(selected->platform, "default") ||
            fvm_ane_span_is(selected->native_library, script))
        {
            return FVM_UNSUPPORTED;
        }
        file = selected->native_library;
    }
    else
    {
        file.data = script;
        file.size = sizeof(script) - 1;
    }
    if (selected->platform.size > ANE_ZIP_NAME_LIMIT - base - 1 ||
        file.size > ANE_ZIP_NAME_LIMIT - base - 1 - selected->platform.size)
    {
        return FVM_ERROR;
    }
    length = base + selected->platform.size + 1 + file.size;
    path = (char *)malloc(length + 1);
    if (!path)
    {
        return FVM_OUT_OF_MEMORY;
    }
    memcpy(path, prefix, base);
    memcpy(path + base, selected->platform.data, selected->platform.size);
    path[base + selected->platform.size] = '/';
    memcpy(path + length - file.size, file.data, file.size);
    path[length] = 0;
    result = fvm_ane_member(archive, size, path, capacity, member);
    free(path);
    return result;
}


/* EN: Read descriptor and library from a single borrowed archive. Match the
 * requested ID, platform and kind, reject overlapping records and run the
 * matching image check before changing output or written. See ane.h.
 * RU: Прочитать дескриптор и библиотеку из одного заимствованного архива.
 * Сверить ID, платформу и вид, исключить пересечение записей и проверить
 * формат до изменения output или written. См. ane.h. */
FVM_Result fvm_ane_read_library(const void *archive, size_t archive_size,
    FVM_ANESpan extension_id, FVM_ANESpan platform, FVM_ANELibraryKind kind,
    void *output, size_t capacity, size_t *written)
{
    ANE_Member xml;
    ANE_Member library;
    FVM_ANEInfo selected;
    FVM_Result result;
    if (!archive || !output || !written || !capacity ||
        (kind != FVM_ANE_ACTIONSCRIPT && kind != FVM_ANE_NATIVE) ||
        !selector(extension_id) || !selector(platform))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_ane_member(archive, archive_size, NULL, FVM_ANE_DESCRIPTOR_LIMIT, &xml);
    if (result != FVM_OK)
    {
        return result;
    }
    selected.struct_size = sizeof(selected);
    result = fvm_ane_select_platform((const char *)xml.data, xml.size,
        platform.data, platform.size, &selected);
    if (result == FVM_OK && (selected.id.size != extension_id.size ||
        memcmp(selected.id.data, extension_id.data, extension_id.size)))
    {
        result = FVM_NOT_FOUND;
    }
    if (result == FVM_OK)
    {
        result = locate(archive, archive_size, &selected, kind, capacity, &library);
    }
    if (result == FVM_OK)
    {
        if (xml.begin < library.end && library.begin < xml.end)
        {
            result = FVM_ERROR;
        }
        else if (kind == FVM_ANE_NATIVE)
        {
            result = fvm_ane_check_binary(library.data, library.size, selected.platform);
        }
        else
        {
            result = fvm_ane_check_swf(library.data, library.size);
        }
        if (result == FVM_OK)
        {
            memmove(output, library.data, library.size);
            *written = library.size;
        }
        free(library.scratch);
    }
    free(xml.scratch);
    return result;
}
