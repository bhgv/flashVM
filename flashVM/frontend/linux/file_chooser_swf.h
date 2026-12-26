/* Copyright (c) 2026 bhgv
 * EN: A private FileWindow movie, owned entirely by the player UI thread.
 * RU: Отдельный фильм FileWindow целиком принадлежит потоку интерфейса плеера.
 */
#ifndef FVM_FILE_CHOOSER_SWF_H
#define FVM_FILE_CHOOSER_SWF_H
#include "file_chooser.h"
#include "file_chooser_gtk.h"
#include "flashvm/execution_mode.h"
#include <SDL.h>

typedef struct FVM_FileWindow FVM_FileWindow;

/* EN: Attach an isolated dialog to the SDL event route without replacing the main view.
 * RU: Подключить отдельный диалог к доставке событий SDL, сохранив основное окно. */
void fvm_desktop_attach_prompt(FVM_DesktopWindow *view, FVM_FileWindow *prompt);
int fvm_file_window_event(FVM_FileWindow *prompt, const SDL_Event *event);

/* EN: Keep the request owner, name and authority alive until close. A null name opens a browser.
 * RU: Сохранять владельца, имя и адрес до закрытия. Пустой указатель имени открывает просмотр. */
FVM_FileWindow *fvm_file_window_open(FVM_DesktopWindow *view, FVM_Context *caller,
    int multiple, const char *name, int save, const char *authority,
    const FVM_GtkFileFilterSpec *filters, unsigned int count);
void fvm_file_window_close(FVM_FileWindow *prompt);
int fvm_file_window_poll(FVM_FileWindow *prompt);
FVM_GtkFilePaths *fvm_file_window_take(FVM_FileWindow *prompt);
void fvm_file_window_free(FVM_GtkFilePaths *paths);
#endif
