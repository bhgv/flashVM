/* Copyright (c) 2026 bhgv
 * EN: Connect user-approved GTK file selection to owner-thread AVM1/AVM2 file services.
 * RU: Связать подтверждённый пользователем выбор файлов GTK со службами AVM1/AVM2.
 */
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L /* Declare lstat and subsecond file timestamps. */
#endif
#include "file_chooser.h"
#include "file_chooser_gtk.h"
#include "file_chooser_swf.h"
#include "file_transfer.h"
#include "flashvm/avm1_file_reference.h"
#include "flashvm/gc.h"
#include "flashvm/utf8.h"
#include <SDL.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define FVM_DESKTOP_FILE_CHOICES 64U       /* Bound one published FileReferenceList. */
#define FVM_DESKTOP_FILE_ORDINAL_BYTES (3U * sizeof(unsigned int) + 1U) /* Decimal index plus terminator. */
#define FVM_FILE_MILLISECONDS_SECOND 1000.0   /* Epoch seconds to Flash Date milliseconds. */
#define FVM_FILE_NANOSECONDS_MILLISECOND 1000000.0 /* Convert the POSIX subsecond timestamp. */


/* [GC:] EN: Own one queued or active transfer and protect its VM receiver.
 * RU: Владеть ожидающей или активной передачей и закреплять её получателя в VM. */
typedef struct FVM_QueuedFile
{
    FVM_FileTransfer job;             /* Native descriptor copies used by the transfer worker. */
    FVM_Object *object;                /* Explicit receiver pin. */
    unsigned long serial;              /* Exact pending request id. */
    struct FVM_QueuedFile *next;      /* Next queued upload in ActionScript request order. */
} FVM_QueuedFile;


/* [GC:] EN: Keep one chooser and pin its receiver until response, cancellation or context close.
 * RU: Хранить один диалог и закреплять получателя до ответа, отмены или конца сеанса. */
struct FVM_DesktopFiles
{
    FVM_Context *context;                 /* Borrowed owner context. */
    FVM_DesktopWindow *window;            /* Borrowed view that grants the gesture. */
    FVM_Object *receiver;                 /* Native pin for one outstanding request. */
    int use_movie;                       /* Isolated SWF instead of GTK / Отдельный SWF вместо GTK. */
    FVM_FileWindow *movie;               /* Owned SWF dialog / Диалог SWF во владении хоста. */
    FVM_GtkNativeDialog *dialog;          /* Owned native chooser until delivery. */
    FVM_GtkUploadDialog *prompt;           /* Owned upload confirmation, or null. */
    unsigned long serial;                 /* Core request ordinal for the receiver. */
    unsigned long token;                  /* Last opaque selection ordinal issued in the context. */
    unsigned int operation;               /* Single or multiple selection. */
    unsigned int filter_count;            /* Initialized copied filter entries. */
    int completed;                        /* The GTK callback staged a final response. */
    int accepted;                         /* That response represented explicit user approval. */
    char browse_source[FVM_DESKTOP_MAX_LOCATION + 1U]; /* Copied source that obtained the file grants. */
    FVM_FileGrant grants[FVM_DESKTOP_FILE_CHOICES]; /* Bounded live descriptors with opaque identities. */
    FVM_DesktopTransferFetch fetch;       /* The installed asset provider's corresponding HTTP worker. */
    FVM_DesktopHTTPPolicy policy;         /* Copied native limits; CA path is borrowed through playback. */
    FVM_QueuedFile *active;               /* Owned active file transfer, or null for a browse. */
    FVM_QueuedFile *first, *last;         /* FIFO of native approved reads and transfers. */
    unsigned int queued;                  /* Pending transfer count, excluding active. */
    int ready;                            /* Consent received and native worker can be launched. */
    int cancelled;                        /* Active native work may still be unwinding cancellation. */
    size_t notified;                      /* Last transferred byte count delivered to script. */
    FVM_FileFilterSpec filters[FVM_FILE_CHOOSER_FILTERS]; /* Small copied filter specifications. */
};


/* EN: Copy a nonempty bounded UTF-8 property without converting values to strings.
 * RU: Скопировать непустое свойство UTF-8 в заданных пределах без преобразования в строку. */
static FVM_Result copy_filter_field(FVM_Context *context, FVM_Object *object, const char *name,
                                    char *buffer, size_t capacity)
{
    FVM_Value value;
    size_t size;
    FVM_Result result = fvm_object_get(context, object, name, &value);
    if (result != FVM_OK)
    {
        return result;
    }
    size = fvm_value_string_size(&value);
    if (!size || size >= capacity || memchr(value.string, 0, size) ||
        fvm_utf8_validate(value.string, size, 0) != FVM_UTF8_OK)
    {
        return FVM_NOT_FOUND;
    }
    memcpy(buffer, value.string, size);
    buffer[size] = 0;
    return FVM_OK;
}


/* [GC:] EN: Copy valid description/extension pairs during request acceptance.
 * RU: Скопировать допустимые пары description и extension при приёме запроса. */
static FVM_Result copy_filters(FVM_DesktopFiles *files, const FVM_Value *input)
{
    unsigned int i, count;
    FVM_Value length;
    FVM_Result result;
    files->filter_count = 0;
    if (!input || input->type != FVM_VALUE_OBJECT)
    {
        return FVM_OK;
    }
    result = fvm_object_get(files->context, input->object, "length", &length);
    if (result != FVM_OK || length.type != FVM_VALUE_NUMBER || !(length.number > 0))
    {
        return result;
    }
    count = length.number < FVM_FILE_CHOOSER_FILTERS ? (unsigned int)length.number : FVM_FILE_CHOOSER_FILTERS;
    for (i = 0; i < count; ++i)
    {
        char index[FVM_DESKTOP_FILE_ORDINAL_BYTES];
        FVM_Value field;
        FVM_FileFilterSpec *filter = files->filters + files->filter_count;
        sprintf(index, "%u", i);
        result = fvm_object_get(files->context, input->object, index, &field);
        if (result == FVM_OK && field.type == FVM_VALUE_OBJECT)
        {
            result = copy_filter_field(files->context, field.object, "description", filter->label,
                sizeof(filter->label));
            if (result == FVM_OK)
            {
                result = copy_filter_field(files->context, field.object, "extension", filter->patterns,
                    sizeof(filter->patterns));
            }
            if (result == FVM_OK)
            {
                ++files->filter_count;
            }
        }
        if (result != FVM_OK && result != FVM_NOT_FOUND)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* EN: Paths from the native and movie adapters have distinct allocators.
 * RU: У нативного диалога и фильма разные способы выделения памяти для путей. */
static FVM_FilePaths *take_paths(FVM_DesktopFiles *files)
{
    return files->use_movie ? fvm_file_window_take(files->movie) : fvm_gtk_files_paths(files->dialog);
}


/* EN: Release paths even after the dialog is gone. RU: Освободить пути и после закрытия диалога. */
static void free_paths(FVM_DesktopFiles *files, FVM_FilePaths *paths)
{
    if (files->use_movie)
    {
        fvm_file_window_free(paths);
    }
    else
    {
        fvm_gtk_files_free_paths(paths);
    }
}


/* EN: Publish a basename only. RU: Отдать сценарию только последнее имя. */
static char *display_name(FVM_DesktopFiles *files, const char *path)
{
    const char *slash = strrchr(path, '/');
    return files->use_movie ? (slash ? strdup(slash + 1) : 0) : fvm_gtk_files_display_name(path);
}


/* EN: Pair with display_name. RU: Освободить имя согласно display_name. */
static void free_name(FVM_DesktopFiles *files, char *name)
{
    if (files->use_movie)
    {
        free(name);
    }
    else
    {
        fvm_gtk_files_free_text(name);
    }
}


/* EN: Detach before invoking any ActionScript notifications.
 * RU: Отсоединить перед уведомлениями ActionScript. */
static void close_dialog(FVM_DesktopFiles *files)
{
    fvm_file_window_close(files->movie);
    files->movie = 0;
    fvm_gtk_files_close(files->dialog);
    files->dialog = 0;
}


/* EN: Both adapters stage a response for the existing transfer loop.
 * RU: Оба адаптера готовят ответ для существующего цикла передач. */
static void poll_dialog(FVM_DesktopFiles *files)
{
    if (files->movie)
    {
        int state = fvm_file_window_poll(files->movie);
        files->completed = state != 0;
        files->accepted = state > 0;
    }
    else if (!files->use_movie)
    {
        fvm_gtk_files_poll();
    }
}


/* [GC:] EN: Discard the pending dialog and pin without calling ActionScript.
 * RU: Освободить диалог и закрепление без вызова ActionScript. */
static void discard(FVM_DesktopFiles *files)
{
    close_dialog(files);
    fvm_gtk_files_close_upload(files->prompt);
    files->prompt = 0;
    if (files->active)
    {
        fvm_file_transfer_close(&files->active->job);
        free(files->active);
        files->active = 0;
    }
    if (files->receiver)
    {
        fvm_gc_unpin(files->context, files->receiver);
        files->receiver = 0;
    }
    files->completed = 0;
    files->accepted = 0;
    files->ready = 0;
    files->cancelled = 0;
    files->notified = 0;
}


#include "file_chooser_requests.inc"


/* EN: Record the GTK result. The playback safe point delivers it after returning from GTK.
 * RU: Записать результат GTK. Плеер доставит его в безопасной точке после выхода из GTK. */
static void response(void *dialog, int status, void *userdata)
{
    FVM_DesktopFiles *files = (FVM_DesktopFiles *)userdata;
    (void)dialog;
    files->completed = 1;
    files->accepted = fvm_gtk_file_chosen(status);
}


/* EN: Populate bounded metadata for a locally selected regular file without reading its contents.
 * RU: Заполнить метаданные выбранного локального обычного файла без чтения содержимого. */
static int metadata(FVM_DesktopFiles *files, const char *path, FVM_AVM1FileSelection *entry, struct stat *observed)
{
    struct stat status;
    const char *extension;
    char *name;
    if (!path || path[0] != '/' || lstat(path, &status) || !S_ISREG(status.st_mode) ||
        status.st_size < 0 || (uintmax_t)status.st_size > (uintmax_t)(size_t)-1)
    {
        return 0;
    }
    name = display_name(files, path);
    if (!name || !*name || strlen(name) > FVM_FILE_NAME_BYTES || strchr(name, '/') ||
        strchr(name, '\\') || strchr(name, ':'))
    {
        free_name(files, name);
        return 0;
    }
    extension = strrchr(name, '.');
    entry->name = name;
    entry->type = extension && extension != name && extension[1] ? extension : 0;
    entry->size = (size_t)status.st_size;
    entry->flags = FVM_AVM1_FILE_HAS_MODIFICATION_DATE;
    entry->modification_ms = (double)status.st_mtim.tv_sec * FVM_FILE_MILLISECONDS_SECOND +
        (double)status.st_mtim.tv_nsec / FVM_FILE_NANOSECONDS_MILLISECOND;
    *observed = status;
    return 1;
}


/* [GC:] EN: Close grants whose old FileReference is gone or now names another selection.
 * RU: Закрыть разрешения после удаления FileReference или замены выбранного им файла. */
static void reap_grants(FVM_DesktopFiles *files)
{
    unsigned int i;
    unsigned long tokens[FVM_DESKTOP_FILE_CHOICES];
    unsigned char live[FVM_DESKTOP_FILE_CHOICES];
    for (i = 0; i < FVM_DESKTOP_FILE_CHOICES; ++i)
    {
        tokens[i] = files->grants[i].token;
    }
    if (fvm_avm1_file_live_selections(files->context, tokens, live, FVM_DESKTOP_FILE_CHOICES) == FVM_OK)
    {
        for (i = 0; i < FVM_DESKTOP_FILE_CHOICES; ++i)
        {
            if (tokens[i] && !live[i])
            {
                fvm_file_grant_close(files->grants + i);
            }
        }
    }
}


/* EN: Capture a regular file for later upload or local load while its token is live.
 * RU: Удержать выбранный обычный файл для отправки или чтения, пока действует его метка. */
static void capture_grant(FVM_DesktopFiles *files, const char *path, const FVM_AVM1FileSelection *entry,
                          const struct stat *observed)
{
    unsigned int i;
    if (!files->browse_source[0] || entry->size > FVM_FILE_TRANSFER_LIMIT)
    {
        return;
    }
    for (i = 0; i < FVM_DESKTOP_FILE_CHOICES; ++i)
    {
        if (!files->grants[i].token)
        {
            fvm_file_grant_open(files->grants + i, observed, path, entry->name, files->browse_source, entry->selection);
            break;
        }
    }
}


/* [GC:] EN: Publish a complete validated selection, or one cancellation/error, and release the old pin.
 * RU: Опубликовать проверенный выбор целиком или отмену/ошибку, затем снять прежнее закрепление. */
static FVM_Result deliver(FVM_DesktopFiles *files)
{
    FVM_Object *receiver = files->receiver;
    const unsigned long serial = files->serial;
    const int multiple = files->operation == FVM_AVM1_FILE_BROWSE_LIST;
    FVM_FilePaths *paths = files->accepted ? take_paths(files) : 0;
    FVM_FilePaths *path;
    FVM_AVM1FileSelection entries[FVM_DESKTOP_FILE_CHOICES];
    struct stat observations[FVM_DESKTOP_FILE_CHOICES];
    FVM_AVM1FileUpdate event;
    unsigned int count = 0;
    int success = 0;
    FVM_Result result;
    memset(entries, 0, sizeof(entries));
    memset(&event, 0, sizeof(event));
    reap_grants(files);
    for (path = paths; path && count < FVM_DESKTOP_FILE_CHOICES && files->token < ULONG_MAX; path = path->next)
    {
        if (!metadata(files, path->file, entries + count, observations + count))
        {
            break;
        }
        entries[count++].selection = ++files->token;
    }
    success = !path && count && (multiple || count == 1);
    if (success)
    {
        unsigned int i;
        for (path = paths, i = 0; path; path = path->next, ++i)
        {
            capture_grant(files, path->file, entries + i, observations + i);
        }
    }
    event.event = files->accepted ? FVM_AVM1_FILE_IO_ERROR : FVM_AVM1_FILE_CANCELLED;
    files->receiver = 0;
    discard(files);
    free_paths(files, paths);
    if (multiple)
    {
        result = fvm_avm1_file_list_select(files->context, receiver, serial, success ? entries : 0,
            success ? count : 0);
    }
    else if (success)
    {
        result = fvm_avm1_file_select(files->context, receiver, serial, entries);
    }
    else
    {
        result = fvm_avm1_file_update(files->context, receiver, serial, &event);
    }
    while (count)
    {
        free_name(files, (char *)entries[--count].name);
    }
    fvm_gc_unpin(files->context, receiver);
    reap_grants(files);
    return result == FVM_NOT_FOUND ? FVM_OK : result;
}


#include "file_chooser_transfer.inc"


/* EN/RU: See file_chooser.h. / См. file_chooser.h. */
FVM_Result fvm_desktop_files_install(FVM_Context *context, FVM_DesktopWindow *window, FVM_DesktopTransferFetch fetch,
                                    const FVM_DesktopHTTPPolicy *policy, FVM_DesktopFiles **out)
{
    /* EN: Prefer the bundled movie. GTK is only an explicit adapter.
     * RU: Предпочитать встроенный фильм. GTK — только явно выбранный адаптер. */
    const char *configured = getenv("FLASHVM_FILE_CHOOSER");
    const char *setting = configured ? configured : "swf";
    const char *driver = SDL_GetCurrentVideoDriver();
    FVM_DesktopFiles *files;
    FVM_Result result;
    *out = 0;
    if (!driver || (strcmp(driver, "x11") && strcmp(driver, "wayland")))
    {
        return FVM_OK;
    }
    if (!strcmp(setting, "swf"))
    {
#ifndef FVM_HAS_FONTS
        if (configured)
        {
            fprintf(stderr, "FlashVM: SWF chooser requires FONTS / Для диалога SWF нужен FONTS\n");
        }
        return FVM_OK;
#endif
    }
    else if (strcmp(setting, "gtk3") || !fvm_gtk_files_available())
    {
        return FVM_OK;
    }
    files = (FVM_DesktopFiles *)calloc(1, sizeof(*files));
    if (!files)
    {
        return FVM_OUT_OF_MEMORY;
    }
    files->use_movie = !strcmp(setting, "swf");
    files->context = context;
    files->window = window;
    files->fetch = fetch;
    files->policy = *policy;
    result = fvm_avm1_set_file_host_ex(context, request, files, FVM_AVM1_FILE_CAP_LOAD | FVM_AVM1_FILE_CAP_SAVE);
    if (result != FVM_OK)
    {
        free(files);
        return result;
    }
    *out = files;
    return FVM_OK;
}


/* [GC:] EN/RU: See file_chooser.h. / См. file_chooser.h. */
FVM_Result fvm_desktop_files_poll(FVM_DesktopFiles *files)
{
    if (!files)
    {
        return FVM_OK;
    }
    if (!files->receiver && files->first)
    {
        begin_queued(files);
    }
    if (!files->receiver)
    {
        return FVM_OK;
    }
    if (files->active)
    {
        return poll_transfer(files);
    }
    if (!files->dialog && !files->movie)
    {
        int many = files->operation == FVM_AVM1_FILE_BROWSE_LIST;
        if (files->use_movie)
        {
            files->movie = fvm_file_window_open(files->window, files->context, many, 0, 0, 0,
                files->filters, files->filter_count);
        }
        else
        {
            files->dialog = fvm_gtk_files_open(many, 0, 0, files->filters, files->filter_count, response, files);
        }
        if (!files->dialog && !files->movie)
        {
            files->completed = 1;
        }
    }
    poll_dialog(files);
    return files->completed ? deliver(files) : FVM_OK;
}


/* [GC:] EN/RU: See file_chooser.h. / См. file_chooser.h. */
void fvm_desktop_files_close(FVM_DesktopFiles *files)
{
    if (files)
    {
        unsigned int i;
        fvm_avm1_set_file_host(files->context, 0, 0);
        discard(files);
        clear_queue(files);
        for (i = 0; i < FVM_DESKTOP_FILE_CHOICES; ++i)
        {
            fvm_file_grant_close(files->grants + i);
        }
        free(files);
    }
}
