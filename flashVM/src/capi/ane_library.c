/* Copyright (c) 2026 bhgv
 * EN: Bind an ANE library to the descriptor in the same archive. No native
 * loader, filesystem access or ActionScript execution occurs during inspection.
 * RU: Сверка библиотеки ANE с дескриптором из того же архива. При проверке
 * нет загрузки нативного кода, доступа к файлам или исполнения ActionScript.
 */
#include "ane_archive_private.h"
#include "ane_binary_private.h"
#include "ane_xml_private.h"
#include "flashvm/fre.h"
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


/* EN: On success selected borrows the descriptor in xml. Release its
 * scratch after the last use of selected. On failure retain no allocation.
 * RU: При успехе selected заимствует дескриптор из xml. Освободить scratch
 * после работы с selected. При отказе не оставлять выделенной памяти. */
static FVM_Result select_archive(const void *archive, size_t archive_size,
    FVM_ANESpan extension_id, FVM_ANESpan platform, ANE_Member *xml, FVM_ANEInfo *selected)
{
    FVM_Result result;
    result = fvm_ane_member(archive, archive_size, NULL, FVM_ANE_DESCRIPTOR_LIMIT, xml);
    if (result != FVM_OK)
    {
        return result;
    }
    selected->struct_size = sizeof(*selected);
    result = fvm_ane_select_platform((const char *)xml->data, xml->size,
        platform.data, platform.size, selected);
    if (result == FVM_OK && (selected->id.size != extension_id.size ||
        memcmp(selected->id.data, extension_id.data, extension_id.size)))
    {
        result = FVM_NOT_FOUND;
    }
    if (result != FVM_OK)
    {
        free(xml->scratch);
    }
    return result;
}


/* EN: Test whether two validated local ZIP byte ranges intersect.
 * RU: Проверить пересечение двух проверенных локальных записей ZIP. */
static int overlap(const ANE_Member *a, const ANE_Member *b)
{
    return a->begin < b->end && b->begin < a->end;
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
    result = select_archive(archive,archive_size,extension_id,platform,&xml,&selected);
    if (result != FVM_OK)
    {
        return result;
    }
    if (result == FVM_OK)
    {
        result = locate(archive, archive_size, &selected, kind, capacity, &library);
    }
    if (result == FVM_OK)
    {
        if (overlap(&xml,&library))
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


/* EN: Compare counted names. Empty names match only each other.
 * RU: Сравнить имена с длиной. Пустое имя совпадает только с пустым. */
static int matches(FVM_ANESpan actual, FVM_ANESpan expected)
{
    return actual.size == expected.size &&
        (!actual.size || !memcmp(actual.data,expected.data,actual.size));
}


/* EN: Verify the script and native entries from the same platform. Keep
 * only the script range while decompressing the native image. Compare
 * every byte with the host's reference, including any overlay.
 * RU: Проверить обе записи одной платформы. На время распаковки нативного
 * образа сохранить только границы записи скрипта. Сверить с эталоном
 * хоста все байты, включая возможное продолжение после секций. */
static FVM_Result verify_pair(const void *archive, size_t size, const ANE_Member *xml,
    const FVM_ANEInfo *selected, const FVM_FREBinding *binding)
{
    ANE_Member movie;
    ANE_Member image;
    FVM_Result result = locate(archive,size,selected,FVM_ANE_ACTIONSCRIPT,FVM_ANE_LIBRARY_LIMIT,&movie);
    if (result != FVM_OK)
    {
        return result;
    }
    result = overlap(xml,&movie) ? FVM_ERROR : fvm_ane_check_swf(movie.data,movie.size);
    free(movie.scratch);
    if (result != FVM_OK)
    {
        return result;
    }
    result = locate(archive,size,selected,FVM_ANE_NATIVE,binding->image_size,&image);
    if (result != FVM_OK)
    {
        return result;
    }
    if (overlap(xml,&image) || overlap(&movie,&image))
    {
        result = FVM_ERROR;
    }
    else if (image.size != binding->image_size || memcmp(image.data,binding->image,image.size))
    {
        result = FVM_NOT_FOUND;
    }
    else
    {
        result = fvm_ane_check_binary(image.data,image.size,selected->platform);
    }
    free(image.scratch);
    return result;
}


/* [GC:] EN: Validate all borrowed bytes before handing control to the
 * existing owner-thread FRE adapter. Never call a pointer from an archive.
 * RU: До вызова существующего адаптера FRE в потоке владельца проверить
 * все заимствованные байты. Не вызывать указатели из архива. */
static FVM_Result verify_registration(const void *archive, size_t archive_size, const FVM_FREBinding *binding)
{
    ANE_Member xml;
    FVM_ANEInfo selected;
    FVM_Result result;
    if (!archive || !archive_size || !binding ||
        binding->struct_size != sizeof(*binding) || !binding->open || !binding->image ||
        !binding->image_size || binding->image_size > FVM_ANE_LIBRARY_LIMIT ||
        !selector(binding->id) || !selector(binding->version) || !selector(binding->platform) ||
        !selector(binding->library) || !selector(binding->initializer) ||
        (binding->close ? !selector(binding->finalizer) : binding->finalizer.size != 0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = select_archive(archive,archive_size,binding->id,binding->platform,&xml,&selected);
    if (result != FVM_OK)
    {
        return result;
    }
    if (selected.deployment != FVM_ANE_APPLICATION || fvm_ane_span_is(selected.platform,"default"))
    {
        result = FVM_UNSUPPORTED;
    }
    else if (!matches(selected.version,binding->version) ||
        !matches(selected.native_library,binding->library) ||
        !matches(selected.initializer,binding->initializer) ||
        !matches(selected.finalizer,binding->finalizer))
    {
        result = FVM_NOT_FOUND;
    }
    else
    {
        result = verify_pair(archive,archive_size,&xml,&selected,binding);
    }
    free(xml.scratch);
    return result;
}


/* [GC:] EN/RU: Eager entry in fre.h / Немедленный запуск по fre.h. */
FVM_Result fvm_fre_extension_open_ane(FVM_Context *owner, const void *archive,
    size_t archive_size, const FVM_FREBinding *binding, FVM_FREExtension **out)
{
    FVM_Result result;
    if (!owner || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = verify_registration(archive, archive_size, binding);
    return result == FVM_OK ? fvm_fre_extension_open(owner, binding->open, binding->close, out) : result;
}


/* [GC:] EN/RU: Delayed entry in fre.h / Отложенный запуск по fre.h. */
FVM_Result fvm_fre_extension_defer_ane(FVM_Context *owner, const void *archive,
    size_t archive_size, const FVM_FREBinding *binding, size_t guest_limit, FVM_FREExtension **out)
{
    FVM_Result result;
    char identity[FVM_FRE_NAME_LIMIT + 1];
    if (!owner || !out || !guest_limit || !binding || binding->struct_size != sizeof(*binding) ||
        binding->id.size > FVM_FRE_NAME_LIMIT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = verify_registration(archive, archive_size, binding);
    if (result != FVM_OK)
    {
        return result;
    }
    memcpy(identity, binding->id.data, binding->id.size);
    identity[binding->id.size] = 0;
    return fvm_fre_extension_defer(owner, identity, guest_limit, binding->open, binding->close, out);
}
