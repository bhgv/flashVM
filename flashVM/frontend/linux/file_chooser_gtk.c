/* Copyright (c) 2026 bhgv
 * EN: Load the GtkFileChooserNative GTK 3 ABI only when the Linux user opts in.
 * RU: Загружать ABI GtkFileChooserNative GTK 3 только при включении пользователем Linux.
 */
#include "file_chooser_gtk.h"
#include <SDL.h>
#include <string.h>

#define FVM_GTK_CHOOSER_ACTION_OPEN 0   /* GTK_FILE_CHOOSER_ACTION_OPEN from the GTK 3 C ABI. */
#define FVM_GTK_CHOOSER_ACTION_SAVE 1   /* GTK_FILE_CHOOSER_ACTION_SAVE from the GTK 3 C ABI. */
#define FVM_GTK_DIALOG_ACCEPT (-3)      /* GTK_RESPONSE_ACCEPT from the GTK 3 C ABI. */
#define FVM_GTK_DIALOG_CANCEL (-6)      /* GTK_RESPONSE_CANCEL from the GTK 3 C ABI. */
#define FVM_GTK_DIALOG_MODAL 1          /* GTK_DIALOG_MODAL prevents competing prompt input. */
#define FVM_GTK_MESSAGE_QUESTION 2      /* GTK_MESSAGE_QUESTION from the GTK 3 C ABI. */
#define FVM_GTK_BUTTONS_NONE 0          /* GTK_BUTTONS_NONE allows an explicit Upload button. */

typedef struct FVM_GtkFileFilter FVM_GtkFileFilter; /* Opaque GtkFileFilter. */
typedef void (*FVM_GtkSignal)(void); /* GLib's generic GCallback representation. */
typedef void (*FVM_GtkDestroyNotify)(void *, void *); /* GClosureNotify, passed as null here. */


/* EN: Resolve the minimal GTK/GLib ABI used by the nonblocking file chooser.
 * RU: Загрузить минимальный ABI GTK и GLib для неблокирующего диалога. */
typedef struct FVM_GtkApi
{
    void *handle;                       /* Loaded GTK ref kept through process shutdown. */
    int (*init_check)(int *, char ***); /* Initialize GTK without exiting on a missing display. */
    FVM_GtkNativeDialog *(*chooser_new)(const char *, void *, int, const char *, const char *); /* Create dialog. */
    void (*chooser_multiple)(FVM_GtkNativeDialog *, int); /* Toggle selection of more than one file. */
    void (*chooser_local)(FVM_GtkNativeDialog *, int);    /* Accept only files exposed as local paths. */
    void (*chooser_name)(FVM_GtkNativeDialog *, const char *); /* Suggested basename in Save mode. */
    void (*chooser_add_filter)(FVM_GtkNativeDialog *, FVM_GtkFileFilter *); /* Transfer floating ref to GTK. */
    FVM_GtkFilePaths *(*chooser_filenames)(FVM_GtkNativeDialog *); /* Copy the selected filesystem paths. */
    FVM_GtkFileFilter *(*filter_new)(void); /* Construct one native glob filter. */
    void (*filter_pattern)(FVM_GtkFileFilter *, const char *); /* Copy one filename pattern. */
    void (*filter_name)(FVM_GtkFileFilter *, const char *);    /* Copy the displayed label. */
    unsigned long (*connect_response)(void *, const char *, FVM_GtkSignal, void *, FVM_GtkDestroyNotify, int); /* Signal. */
    void (*show)(FVM_GtkNativeDialog *);     /* Present the dialog without entering a nested main loop. */
    void (*destroy)(FVM_GtkNativeDialog *);  /* Cancel outstanding responses and destroy the dialog. */
    void (*unref)(void *);                   /* Release an owned GObject reference. */
    int (*pending)(void);                    /* Whether GTK's native loop would dispatch work. */
    int (*iterate)(int);                     /* Process one GTK iteration. */
    FVM_GtkUploadDialog *(*message_new)(void *, int, int, int, const char *, ...); /* Plain text confirmation. */
    void (*message_details)(FVM_GtkUploadDialog *, const char *, ...); /* Canonical destination separate from filename. */
    void *(*dialog_button)(FVM_GtkUploadDialog *, const char *, int); /* Add one response button. */
    void (*dialog_default)(FVM_GtkUploadDialog *, int); /* Initial response default. */
    void (*window_title)(FVM_GtkUploadDialog *, const char *); /* Trusted prompt title. */
    void (*widget_show)(FVM_GtkUploadDialog *); /* Open GTK confirmation without nesting a main loop. */
    void (*widget_destroy)(FVM_GtkUploadDialog *); /* Destroy confirmation without emitting a file event. */
    char *(*display_basename)(const char *); /* Convert a native filename to user-facing UTF-8. */
    void (*free_text)(void *);               /* Free owned GLib memory. */
    void (*free_list)(FVM_GtkFilePaths *);    /* Free owned GLib linked nodes. */
} FVM_GtkApi;

static FVM_GtkApi gtk; /* GTK process state is initialized only on the Linux SDL UI thread. */
static int gtk_init_failed; /* An attempted GTK initialization could not open the display. */

#define FVM_GTK_FIND(member, symbol)                                                                                  \
    do                                                                                                                \
    {                                                                                                                 \
        void *address = SDL_LoadFunction(handle, symbol);                                                             \
        if (!address || sizeof(member) != sizeof(address))                                                           \
        {                                                                                                             \
            SDL_UnloadObject(handle);                                                                                 \
            return 0;                                                                                                 \
        }                                                                                                             \
        memcpy(&(member), &address, sizeof(member));                                                                  \
    } while (0) /* Resolve a required dynamic function without a nonportable C pointer cast. */


/* EN/RU: See file_chooser_gtk.h. / См. file_chooser_gtk.h. */
int fvm_gtk_files_available(void)
{
    void *handle;
    FVM_GtkApi loaded;
    if (gtk.handle)
    {
        return 1;
    }
    if (gtk_init_failed)
    {
        return 0;
    }
    handle = SDL_LoadObject("libgtk-3.so.0");
    if (!handle)
    {
        return 0;
    }
    FVM_GTK_FIND(loaded.init_check, "gtk_init_check");
    FVM_GTK_FIND(loaded.chooser_new, "gtk_file_chooser_native_new");
    FVM_GTK_FIND(loaded.chooser_multiple, "gtk_file_chooser_set_select_multiple");
    FVM_GTK_FIND(loaded.chooser_local, "gtk_file_chooser_set_local_only");
    FVM_GTK_FIND(loaded.chooser_name, "gtk_file_chooser_set_current_name");
    FVM_GTK_FIND(loaded.chooser_add_filter, "gtk_file_chooser_add_filter");
    FVM_GTK_FIND(loaded.chooser_filenames, "gtk_file_chooser_get_filenames");
    FVM_GTK_FIND(loaded.filter_new, "gtk_file_filter_new");
    FVM_GTK_FIND(loaded.filter_pattern, "gtk_file_filter_add_pattern");
    FVM_GTK_FIND(loaded.filter_name, "gtk_file_filter_set_name");
    FVM_GTK_FIND(loaded.connect_response, "g_signal_connect_data");
    FVM_GTK_FIND(loaded.show, "gtk_native_dialog_show");
    FVM_GTK_FIND(loaded.destroy, "gtk_native_dialog_destroy");
    FVM_GTK_FIND(loaded.unref, "g_object_unref");
    FVM_GTK_FIND(loaded.pending, "gtk_events_pending");
    FVM_GTK_FIND(loaded.iterate, "gtk_main_iteration_do");
    FVM_GTK_FIND(loaded.message_new, "gtk_message_dialog_new");
    FVM_GTK_FIND(loaded.message_details, "gtk_message_dialog_format_secondary_text");
    FVM_GTK_FIND(loaded.dialog_button, "gtk_dialog_add_button");
    FVM_GTK_FIND(loaded.dialog_default, "gtk_dialog_set_default_response");
    FVM_GTK_FIND(loaded.window_title, "gtk_window_set_title");
    FVM_GTK_FIND(loaded.widget_show, "gtk_widget_show");
    FVM_GTK_FIND(loaded.widget_destroy, "gtk_widget_destroy");
    FVM_GTK_FIND(loaded.display_basename, "g_filename_display_basename");
    FVM_GTK_FIND(loaded.free_text, "g_free");
    FVM_GTK_FIND(loaded.free_list, "g_slist_free");
    if (!loaded.init_check(0, 0))
    {
        /* GObject types may already have registered code in this library. Keep GTK loaded. */
        gtk_init_failed = 1;
        return 0;
    }
    loaded.handle = handle;
    gtk = loaded;
    return 1;
}


/* EN: Install one copied filter on dialog. GTK owns the assigned filter.
 * RU: Установить скопированный фильтр. Назначенный фильтр принадлежит GTK. */
static void add_filter(FVM_GtkNativeDialog *dialog, FVM_GtkFileFilterSpec *spec)
{
    FVM_GtkFileFilter *filter = gtk.filter_new();
    char *start = spec->patterns;
    char *end;
    gtk.filter_name(filter, spec->label);
    while ((end = strchr(start, ';')) != 0)
    {
        *end = 0;
        if (*start)
        {
            gtk.filter_pattern(filter, start);
        }
        *end = ';';
        start = end + 1;
    }
    if (*start)
    {
        gtk.filter_pattern(filter, start);
    }
    gtk.chooser_add_filter(dialog, filter);
}


/* EN/RU: See file_chooser_gtk.h. / См. file_chooser_gtk.h. */
FVM_GtkNativeDialog *fvm_gtk_files_open(int multiple, const char *save_name, int local_save, FVM_GtkFileFilterSpec *filters, unsigned int count,
                                       FVM_GtkFileResponse callback, void *userdata)
{
    unsigned int i;
    const char *title = save_name ? (local_save ? "FlashVM: Save a file" : "FlashVM: Save a download") :
        (multiple ? "FlashVM: Select files" : "FlashVM: Select a file");
    FVM_GtkNativeDialog *dialog = gtk.chooser_new(title, 0,
        save_name ? FVM_GTK_CHOOSER_ACTION_SAVE : FVM_GTK_CHOOSER_ACTION_OPEN, 0, 0);
    if (!dialog)
    {
        return 0;
    }
    if (save_name)
    {
        gtk.chooser_name(dialog, save_name);
    }
    else
    {
        gtk.chooser_multiple(dialog, multiple);
    }
    gtk.chooser_local(dialog, 1);
    for (i = 0; i < count; ++i)
    {
        add_filter(dialog, filters + i);
    }
    if (!gtk.connect_response(dialog, "response", (FVM_GtkSignal)callback, userdata, 0, 0))
    {
        fvm_gtk_files_close(dialog);
        return 0;
    }
    gtk.show(dialog);
    return dialog;
}


/* EN/RU: See file_chooser_gtk.h. / См. file_chooser_gtk.h. */
FVM_GtkUploadDialog *fvm_gtk_files_upload(const char *name, const char *target, FVM_GtkFileResponse callback,
                                        void *userdata)
{
    FVM_GtkUploadDialog *dialog = gtk.message_new(0, FVM_GTK_DIALOG_MODAL, FVM_GTK_MESSAGE_QUESTION,
        FVM_GTK_BUTTONS_NONE, "Upload the selected file?");
    if (!dialog)
    {
        return 0;
    }
    gtk.window_title(dialog, "FlashVM: Confirm upload");
    gtk.message_details(dialog, "File: %s\nDestination: %s", name, target);
    gtk.dialog_button(dialog, "_Cancel", FVM_GTK_DIALOG_CANCEL);
    gtk.dialog_button(dialog, "_Upload", FVM_GTK_DIALOG_ACCEPT);
    gtk.dialog_default(dialog, FVM_GTK_DIALOG_CANCEL);
    if (!gtk.connect_response(dialog, "response", (FVM_GtkSignal)callback, userdata, 0, 0))
    {
        fvm_gtk_files_close_upload(dialog);
        return 0;
    }
    gtk.widget_show(dialog);
    return dialog;
}


/* EN/RU: See file_chooser_gtk.h. / См. file_chooser_gtk.h. */
void fvm_gtk_files_close_upload(FVM_GtkUploadDialog *dialog)
{
    if (dialog)
    {
        gtk.widget_destroy(dialog);
    }
}


/* EN/RU: See file_chooser_gtk.h. / См. file_chooser_gtk.h. */
void fvm_gtk_files_poll(void)
{
    unsigned int remaining = FVM_FILE_CHOOSER_BATCH;
    while (remaining-- && gtk.pending())
    {
        gtk.iterate(0);
    }
}


/* EN/RU: See file_chooser_gtk.h. / См. file_chooser_gtk.h. */
int fvm_gtk_file_chosen(int response)
{
    return response == FVM_GTK_DIALOG_ACCEPT;
}


/* EN/RU: See file_chooser_gtk.h. / См. file_chooser_gtk.h. */
FVM_GtkFilePaths *fvm_gtk_files_paths(FVM_GtkNativeDialog *dialog)
{
    return gtk.chooser_filenames(dialog);
}


/* EN/RU: See file_chooser_gtk.h. / См. file_chooser_gtk.h. */
void fvm_gtk_files_free_paths(FVM_GtkFilePaths *paths)
{
    FVM_GtkFilePaths *p;
    for (p = paths; p; p = p->next)
    {
        gtk.free_text(p->file);
    }
    gtk.free_list(paths);
}


/* EN/RU: See file_chooser_gtk.h. / См. file_chooser_gtk.h. */
char *fvm_gtk_files_display_name(const char *path)
{
    return gtk.display_basename(path);
}


/* EN/RU: See file_chooser_gtk.h. / См. file_chooser_gtk.h. */
void fvm_gtk_files_free_text(char *text)
{
    gtk.free_text(text);
}


/* EN/RU: See file_chooser_gtk.h. / См. file_chooser_gtk.h. */
void fvm_gtk_files_close(FVM_GtkNativeDialog *dialog)
{
    if (dialog)
    {
        gtk.destroy(dialog);
        gtk.unref(dialog);
    }
}
