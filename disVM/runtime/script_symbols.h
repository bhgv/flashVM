/* Copyright (c) 2026 bhgv
 * EN: Shared copied source positions for scripts and the debugger.
 * RU: Общие копии позиций исходника для скриптов и отладчика.
 */
#ifndef DVM_SCRIPT_SYMBOLS_H
#define DVM_SCRIPT_SYMBOLS_H
#include "sblmap.h"

#define DVM_SCRIPT_SYMBOL_VIEW 3584 /* Bytes for a bounded ASCII projection, including NUL. */

/* EN: Parse borrowed bytes under the shared parser lock, returning a private map.
 * RU: Разобрать заимствованные байты под общей блокировкой, вернуть свою карту. */
SblMap *dvm_script_symbols_parse(const void *data, size_t size, char *error, size_t capacity);

/* EN: Copy line, column, hex path/function and named frame slots for pc.
 * Empty on mismatch. The read-only map stays borrowed; no I/O or VM allocation.
 * RU: Скопировать строку, столбец, hex пути/функции и имена полей кадра для pc.
 * Пусто при несовпадении карты. Без ввода-вывода и аллокаций VM. */
void dvm_script_symbols_view(const SblMap *map, const char *name, int pc, int instructions,
                             char output[DVM_SCRIPT_SYMBOL_VIEW]);

/* EN: Return one first executable PC per file at the requested line.
 * RU: Вернуть первый исполняемый PC каждого файла на указанной строке. */
void dvm_script_symbols_line(const SblMap *map, const char *name, int line, int instructions,
                             char output[DVM_SCRIPT_SYMBOL_VIEW]);

/* EN: Encode a whole bounded label or mark it absent with a dash.
 * RU: Закодировать подпись целиком или отметить отсутствие дефисом. */
void dvm_script_symbol_hex(char *output, size_t capacity, const char *value);
#endif
