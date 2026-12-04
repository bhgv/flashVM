/* Copyright (c) 2026 bhgv
 * EN: Connect user-approved GTK file selection to the owner-thread AVM1 file services.
 * RU: Связать подтверждённый пользователем выбор файлов GTK со службой AVM1.
 */
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L /* Declare lstat and subsecond file timestamps. */
#endif
#include "file_chooser.h"
#include "file_chooser_gtk.h"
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
#define FVM_DESKTOP_FILE_NAME_BYTES 255U   /* Maximum returned basename byte length. */
#define FVM_DESKTOP_FILE_ORDINAL_BYTES (3U * sizeof(unsigned int) + 1U) /* Decimal index plus terminator. */
#define FVM_FILE_MILLISECONDS_SECOND 1000.0   /* Epoch seconds to Flash Date milliseconds. */
#define FVM_FILE_NANOSECONDS_MILLISECOND 1000000.0 /* Convert the POSIX subsecond timestamp. */


/* [GC:] EN: Keep one chooser and pin its receiver until response, cancellation or context close.
 * RU: Хранить один диалог и закреплять получателя до ответа, отмены или конца сеанса. */
struct FVM_DesktopFiles
{
    FVM_Context *context;                 /* Borrowed owner context. */
    FVM_DesktopWindow *window;            /* Borrowed view that grants the gesture. */
    FVM_Object *receiver;                 /* Native pin for one outstanding request. */
    FVM_GtkNativeDialog *dialog;          /* Owned native chooser until delivery. */
    unsigned long serial;                 /* Core request ordinal for the receiver. */
    unsigned long token;                  /* Last opaque selection ordinal issued in the context. */
    unsigned int operation;               /* Single or multiple selection. */
    unsigned int filter_count;            /* Initialized copied filter entries. */
    int completed;                        /* The GTK callback staged a final response. */
    int accepted;                         /* That response represented explicit user approval. */
    FVM_GtkFileFilterSpec filters[FVM_FILE_CHOOSER_FILTERS]; /* Small copied filter specifications. */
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
        FVM_GtkFileFilterSpec *filter = files->filters + files->filter_count;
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


/* [GC:] EN: Discard the pending dialog and pin without calling ActionScript.
 * RU: Освободить диалог и закрепление без вызова ActionScript. */
static void discard(FVM_DesktopFiles *files)
{
    fvm_gtk_files_close(files->dialog);
    files->dialog = 0;
    if (files->receiver)
    {
        fvm_gc_unpin(files->context, files->receiver);
        files->receiver = 0;
    }
    files->completed = 0;
    files->accepted = 0;
}


/* [GC:] EN: Stage a gesture-authorized operation, or cancel the exact pending serial.
 * RU: Поставить в очередь разрешённый действием пользователя запрос или отменить его по serial. */
static FVM_Result request(FVM_Context *context, FVM_Object *object, const FVM_AVM1FileRequest *view, void *userdata)
{
    FVM_DesktopFiles *files = (FVM_DesktopFiles *)userdata;
    FVM_Result result;
    if (view->operation == FVM_AVM1_FILE_CANCEL)
    {
        if (object != files->receiver || view->serial != files->serial)
        {
            return FVM_NOT_FOUND;
        }
        discard(files);
        return FVM_OK;
    }
    if ((view->operation != FVM_AVM1_FILE_BROWSE && view->operation != FVM_AVM1_FILE_BROWSE_LIST) ||
        files->receiver || !fvm_desktop_window_file_gesture(files->window))
    {
        return FVM_UNSUPPORTED;
    }
    result = copy_filters(files, view->filters);
    if (result == FVM_OK)
    {
        result = fvm_gc_pin(context, object);
    }
    if (result == FVM_OK)
    {
        files->receiver = object;
        files->serial = view->serial;
        files->operation = view->operation;
    }
    return result;
}


/* EN: Record the GTK result. The playback safe point delivers it after returning from GTK.
 * RU: Записать результат GTK. Плеер доставит его в безопасной точке после выхода из GTK. */
static void response(FVM_GtkNativeDialog *dialog, int status, void *userdata)
{
    FVM_DesktopFiles *files = (FVM_DesktopFiles *)userdata;
    (void)dialog;
    files->completed = 1;
    files->accepted = fvm_gtk_file_chosen(status);
}


/* EN: Populate bounded metadata for a locally selected regular file without reading its contents.
 * RU: Заполнить метаданные выбранного локального обычного файла без чтения содержимого. */
static int metadata(const char *path, FVM_AVM1FileSelection *entry)
{
    struct stat status;
    const char *extension;
    char *name;
    if (!path || path[0] != '/' || lstat(path, &status) || !S_ISREG(status.st_mode) ||
        status.st_size < 0 || (uintmax_t)status.st_size > (uintmax_t)(size_t)-1)
    {
        return 0;
    }
    name = fvm_gtk_files_display_name(path);
    if (!name || !*name || strlen(name) > FVM_DESKTOP_FILE_NAME_BYTES || strchr(name, '/') ||
        strchr(name, '\\') || strchr(name, ':'))
    {
        fvm_gtk_files_free_text(name);
        return 0;
    }
    extension = strrchr(name, '.');
    entry->name = name;
    entry->type = extension && extension != name && extension[1] ? extension : 0;
    entry->size = (size_t)status.st_size;
    entry->flags = FVM_AVM1_FILE_HAS_MODIFICATION_DATE;
    entry->modification_ms = (double)status.st_mtim.tv_sec * FVM_FILE_MILLISECONDS_SECOND +
        (double)status.st_mtim.tv_nsec / FVM_FILE_NANOSECONDS_MILLISECOND;
    return 1;
}


/* [GC:] EN: Publish a complete validated selection, or one cancellation/error, and release the old pin.
 * RU: Опубликовать проверенный выбор целиком или отмену/ошибку, затем снять прежнее закрепление. */
static FVM_Result deliver(FVM_DesktopFiles *files)
{
    FVM_Object *receiver = files->receiver;
    const unsigned long serial = files->serial;
    const int multiple = files->operation == FVM_AVM1_FILE_BROWSE_LIST;
    FVM_GtkFilePaths *paths = files->accepted ? fvm_gtk_files_paths(files->dialog) : 0;
    FVM_GtkFilePaths *path;
    FVM_AVM1FileSelection entries[FVM_DESKTOP_FILE_CHOICES];
    FVM_AVM1FileUpdate event;
    unsigned int count = 0;
    int success = 0;
    FVM_Result result;
    memset(entries, 0, sizeof(entries));
    memset(&event, 0, sizeof(event));
    for (path = paths; path && count < FVM_DESKTOP_FILE_CHOICES && files->token < ULONG_MAX; path = path->next)
    {
        if (!metadata(path->file, entries + count))
        {
            break;
        }
        entries[count++].selection = ++files->token;
    }
    success = !path && count && (multiple || count == 1);
    event.event = files->accepted ? FVM_AVM1_FILE_IO_ERROR : FVM_AVM1_FILE_CANCELLED;
    files->receiver = 0;
    discard(files);
    fvm_gtk_files_free_paths(paths);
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
        fvm_gtk_files_free_text((char *)entries[--count].name);
    }
    fvm_gc_unpin(files->context, receiver);
    return result == FVM_NOT_FOUND ? FVM_OK : result;
}


/* EN/RU: See file_chooser.h. / См. file_chooser.h. */
FVM_Result fvm_desktop_files_install(FVM_Context *context, FVM_DesktopWindow *window, FVM_DesktopFiles **out)
{
    const char *setting = getenv("FLASHVM_FILE_CHOOSER");
    const char *driver = SDL_GetCurrentVideoDriver();
    FVM_DesktopFiles *files;
    FVM_Result result;
    *out = 0;
    if (!setting || strcmp(setting, "gtk3") || !driver || (strcmp(driver, "x11") && strcmp(driver, "wayland")) ||
        !fvm_gtk_files_available())
    {
        return FVM_OK;
    }
    files = (FVM_DesktopFiles *)calloc(1, sizeof(*files));
    if (!files)
    {
        return FVM_OUT_OF_MEMORY;
    }
    files->context = context;
    files->window = window;
    result = fvm_avm1_set_file_host(context, request, files);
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
    if (!files || !files->receiver)
    {
        return FVM_OK;
    }
    if (!files->dialog)
    {
        files->dialog = fvm_gtk_files_open(files->operation == FVM_AVM1_FILE_BROWSE_LIST,
            files->filters, files->filter_count, response, files);
        if (!files->dialog)
        {
            files->completed = 1;
        }
    }
    fvm_gtk_files_poll();
    return files->completed ? deliver(files) : FVM_OK;
}


/* [GC:] EN/RU: See file_chooser.h. / См. file_chooser.h. */
void fvm_desktop_files_close(FVM_DesktopFiles *files)
{
    if (files)
    {
        fvm_avm1_set_file_host(files->context, 0, 0);
        discard(files);
        free(files);
    }
}
