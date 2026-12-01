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


/* EN: Open borrowed logical path via the workspace or ordinary CLI input.
 * include=1 allows compiled-module descriptions. Caller closes the Biobuf.
 * RU: Открыть логический path через рабочее пространство или обычный CLI.
 * include=1 допускает описания скомпилированных модулей. Biobuf закрывает caller. */
Biobuf *limbo_workspace_open(char *path, int include);
#endif
