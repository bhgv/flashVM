/* Copyright (c) 2026 bhgv
 * EN: Private runtime GTK 3 native chooser surface for Linux.
 * RU: Закрытый интерфейс загрузки нативного диалога GTK 3 в Linux.
 */
#ifndef FVM_LINUX_FILE_CHOOSER_GTK_H
#define FVM_LINUX_FILE_CHOOSER_GTK_H /* Linux GTK loader declarations. */

#define FVM_FILE_CHOOSER_FILTERS 16U     /* Maximum supplied ActionScript filters. */
#define FVM_FILE_CHOOSER_LABEL 128U     /* Maximum UTF-8 bytes including terminator per label. */
#define FVM_FILE_CHOOSER_PATTERNS 512U  /* Maximum terminated pattern list per filter. */
#define FVM_FILE_CHOOSER_BATCH 16U      /* Maximum GTK iterations in one player turn. */

typedef struct FVM_GtkNativeDialog FVM_GtkNativeDialog; /* Opaque GTK3 native chooser. */
typedef struct FVM_GtkUploadDialog FVM_GtkUploadDialog; /* Opaque GTK3 upload consent dialog. */


/* EN: Use GLib's public GSList representation for filenames returned by GTK.
 * RU: Использовать открытое представление GSList для имён файлов от GTK. */
typedef struct FVM_GtkFilePaths
{
    char *file;                   /* GTK-owned filesystem path until freed with the list. */
    struct FVM_GtkFilePaths *next; /* Next path delivered by the chooser. */
} FVM_GtkFilePaths;


/* EN: Retain a counted SWF file filter after returning from the owner callback.
 * RU: Сохранить фильтр SWF после возврата из обработчика владельца. */
typedef struct FVM_GtkFileFilterSpec
{
    char label[FVM_FILE_CHOOSER_LABEL];       /* Caller-supplied label shown below the security title. */
    char patterns[FVM_FILE_CHOOSER_PATTERNS]; /* Semicolon-separated filename match patterns. */
} FVM_GtkFileFilterSpec;


/* EN: Notify native owner state after acceptance or dismissal, without entering the VM.
 * RU: Сообщить владельцу о выборе или закрытии без входа в VM. */
typedef void (*FVM_GtkFileResponse)(void *, int, void *);


/* EN: Resolve and initialize GTK once on the playback thread. RU: Загрузить GTK в потоке плеера. */
int fvm_gtk_files_available(void);


/* EN: Create then show one chooser. local_save selects the local SAVE title. Borrowed callback state must outlive the dialog.
 * RU: Создать и показать диалог. local_save выбирает заголовок локальной записи. Состояние обработчика должно пережить диалог. */
FVM_GtkNativeDialog *fvm_gtk_files_open(int multiple, const char *save_name, int local_save, FVM_GtkFileFilterSpec *, unsigned int,
                                       FVM_GtkFileResponse, void *);


/* EN: Present a separate upload prompt containing the selected name and canonical destination.
 * RU: Показать запрос согласия на отправку с выбранным именем и проверенным адресом. */
FVM_GtkUploadDialog *fvm_gtk_files_upload(const char *, const char *, FVM_GtkFileResponse, void *);


/* EN: Close one upload prompt. RU: Закрыть запрос согласия на отправку. */
void fvm_gtk_files_close_upload(FVM_GtkUploadDialog *);


/* EN: Advance the optional GTK owner's main context with a bounded nonblocking poll.
 * RU: Обработать ограниченное число событий GTK без ожидания. */
void fvm_gtk_files_poll(void);


/* EN: Test whether a native response is an affirmative file choice. RU: Проверить согласие пользователя. */
int fvm_gtk_file_chosen(int response);


/* EN: Copy the selected filesystem paths. Free them with fvm_gtk_files_free_paths.
 * RU: Скопировать выбранные пути. Освободить их через fvm_gtk_files_free_paths. */
FVM_GtkFilePaths *fvm_gtk_files_paths(FVM_GtkNativeDialog *);


/* EN: Release GTK's list and all returned paths. RU: Освободить список GTK и его пути. */
void fvm_gtk_files_free_paths(FVM_GtkFilePaths *);


/* EN: Obtain an owned display-safe UTF-8 basename, releasing it with fvm_gtk_files_free_text.
 * RU: Получить имя файла в UTF-8 и освободить его через fvm_gtk_files_free_text. */
char *fvm_gtk_files_display_name(const char *);


/* EN: Release text copied by GLib. RU: Освободить текст, скопированный GLib. */
void fvm_gtk_files_free_text(char *);


/* EN: Destroy and release one owned chooser, suppressing further responses.
 * RU: Уничтожить диалог, исключив дальнейшие ответы. */
void fvm_gtk_files_close(FVM_GtkNativeDialog *);
#endif
