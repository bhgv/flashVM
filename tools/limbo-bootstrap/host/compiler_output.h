/* Copyright (c) 2026 bhgv
 * EN: Stage a compiler artifact beside its destination until compilation succeeds.
 * RU: Подготовка артефакта компиляции рядом с назначением до успешной сборки. */
#ifndef LIMBO_COMPILER_OUTPUT_H
#define LIMBO_COMPILER_OUTPUT_H


/* EN: Stage the destination stored in path. On success replace *path with an owned
 * temporary name and return a Biobuf owned by Bterm. On error leave *path unchanged.
 * RU: Подготовить файл для назначения path. При успехе *path получает временное
 * имя, а Biobuf закрывается через Bterm. При ошибке *path сохраняется. */
Biobuf *limbo_output_stage(char **path);


/* EN: Rename the closed stage to path once. Report an error and return zero
 * on failure. The caller retains the names and removes any failed stage.
 * RU: Переименовать закрытый временный файл в path. При ошибке сообщить
 * диагностику и вернуть ноль. Имена и очистка при ошибке принадлежат вызывающему. */
int limbo_output_publish(const char *stage, const char *path);
#endif
