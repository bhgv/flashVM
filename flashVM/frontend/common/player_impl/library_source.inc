/* Copyright (c) 2026 bhgv
 * EN: Resolve authored SWF libraries through the desktop session loader.
 * RU: Загрузка авторских библиотек SWF через источник сеанса плеера.
 */


/* EN: Own the source bytes and origin returned to a synchronous SWF import.
 * RU: Владеть байтами и путём, переданными синхронному импорту SWF. */
typedef struct FVM_DesktopLibrarySource
{
    unsigned char *bytes;                         /* Owned file or transport buffer. */
    char location[FVM_DESKTOP_MAX_LOCATION + 1];  /* Canonical origin for the next library. */
} FVM_DesktopLibrarySource;


/* EN: Release the library lease borrowed by the importer. / RU: Освободить библиотеку после импорта. */
static void release_swf_library(void *raw)
{
    FVM_DesktopLibrarySource *source = (FVM_DesktopLibrarySource *)raw;
    free(source->bytes);
    free(source);
}


/* EN: Read reference relative to base under the session's configured fetch
 * policy and load count. out borrows source ownership until its cleanup runs.
 * RU: Прочитать reference относительно base с политикой и лимитом загрузок
 * сеанса. out заимствует источник до вызова его функции освобождения. */
static FVM_Result read_swf_library(const char *base, const char *reference, FVM_SWFLibrarySource *out, void *raw)
{
    FVM_DesktopNavigation *navigation = (FVM_DesktopNavigation *)raw;
    FVM_DesktopLibrarySource *source;
    size_t size = 0;
    FVM_Result result = FVM_OK;
    if (!navigation->remaining)
    {
        return FVM_UNSUPPORTED;
    }
    --navigation->remaining;
    source = (FVM_DesktopLibrarySource *)calloc(1, sizeof(*source));
    if (!source)
    {
        return FVM_OUT_OF_MEMORY;
    }
    out->release = release_swf_library;
    out->release_userdata = source;
    if (navigation->managed || strstr(base, "://") || strstr(reference, "://"))
    {
        FVM_DesktopDownload download;
        memset(&download, 0, sizeof(download));
        if (navigation->managed)
        {
            result = navigation->managed->fetch(FVM_DESKTOP_FETCH_CODE, reference, base, collect_movie, &download,
                source->location, sizeof(source->location), navigation->managed->userdata);
        }
        else
        {
            result = navigation->policy->fetch ? navigation->policy->fetch(reference, base, collect_movie,
                &download, source->location, sizeof(source->location), navigation->policy->userdata) : FVM_UNSUPPORTED;
        }
        if (download.status != FVM_OK)
        {
            result = download.status;
        }
        source->bytes = download.bytes;
        size = download.size;
    }
    else if (local_location(reference, base, source->location))
    {
        source->bytes = read_movie(source->location, &size);
        if (!source->bytes)
        {
            result = FVM_NOT_FOUND;
        }
    }
    else
    {
        result = FVM_INVALID_ARGUMENT;
    }
    if (result == FVM_OK && (!size || !memchr(source->location, 0, sizeof(source->location)) || !source->location[0]))
    {
        result = FVM_INVALID_ARGUMENT;
    }
    out->bytes = source->bytes;
    out->size = size;
    out->location = source->location;
    return result;
}
