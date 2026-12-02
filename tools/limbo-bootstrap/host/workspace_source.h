/* Copyright (c) 2026 bhgv
 * EN: Input selection for the retained semantics of the Coco/R compiler.
 * RU: Выбор входа для проверенной семантики компилятора Coco/R.
 */
#ifndef LIMBO_WORKSPACE_SOURCE_H
#define LIMBO_WORKSPACE_SOURCE_H


/* EN: Enable the private source stream on child descriptor 0. Return one on
 * success, zero if the caller did not pass a socket or resource setup failed.
 * RU: Включить закрытый поток исходников на дескрипторе 0. Вернуть один при
 * успехе, ноль при отсутствии сокета или ошибке настройки ресурсов. */
int limbo_workspace_enable(void);


/* EN: Return one while source access is delegated to the calling DisVM.
 * RU: Вернуть один, пока доступ к исходникам выполняет вызывающий DisVM. */
int limbo_workspace_enabled(void);


/* EN: Save the first located error of a delegated build. Borrow path and text.
 * line is physical and one-based. offset is a zero-based byte position or -1.
 * Failure to write metadata leaves the compiler's ordinary log available.
 * RU: Сохранить первую ошибку делегированной сборки. path и text заимствуются.
 * line — физическая строка от 1, offset — байтовая позиция от 0 либо -1.
 * При ошибке записи остаётся обычный журнал компилятора. */
void limbo_workspace_error(const char *path, int line, long offset, const char *text);


/* EN: Open borrowed logical path via the workspace or ordinary CLI input.
 * include=1 allows compiled-module descriptions. Caller closes the Biobuf.
 * RU: Открыть логический path через рабочее пространство или обычный CLI.
 * include=1 допускает описания скомпилированных модулей. Biobuf закрывает caller. */
Biobuf *limbo_workspace_open(char *path, int include);
#endif
