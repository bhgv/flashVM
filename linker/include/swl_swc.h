/* Copyright (c) 2026 bhgv
 * EN: Inspect and link an in-memory code library built for Flash Player 9.
 * RU: Читать и связывать библиотеку кода Flash Player 9 из памяти.
 */
#ifndef SWL_SWC_H
#define SWL_SWC_H
#include "swl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Public script definition. Text slices borrow the decoded library movie.
 * RU: Публичное объявление скрипта. Строки заимствуются из распакованного фильма. */
typedef struct
{
    const unsigned char *package; /* Counted namespace URI, empty for root. */
    const unsigned char *name;    /* Counted local name. / Локальное имя. */
    size_t package_size;          /* Namespace URI length in bytes. */
    size_t name_size;             /* Local name length in bytes. */
    unsigned parameters;         /* Declared Number formals, including defaults. */
    unsigned optional_parameters;/* Trailing formals with default values. */
    int variadic;                 /* Accept additional values in a rest array. */
    int number_function;          /* Number result and all parameters Number. */
} SwlSwcDefinition;

/* EN: Owned library whose blocks and definition names borrow storage.
 * RU: Библиотека владеет памятью для ABC и имён объявлений. */
typedef struct
{
    unsigned char *storage;         /* Owned decoded SWF body. / Тело SWF. */
    SwlAbcBlock *blocks;             /* Lazy blocks in original order. */
    size_t block_count;
    SwlSwcDefinition *definitions;  /* Public definitions in script order. */
    size_t definition_count;
} SwlSwc;

/* EN: Read a borrowed ZIP with one code-only Player 9 library.swf. Initialize
 * an empty output; on failure it stays empty and error may receive a message.
 * No disk I/O. See ../swl_read_swc.md.
 * RU: Прочитать ZIP с единственным library.swf для Player 9 без ресурсов.
 * Принять пустой output. При ошибке он пуст, в error возможна диагностика.
 * Файлы не открываются. См. ../swl_read_swc.ru.md. */
int swl_read_swc(const unsigned char *data, size_t size, SwlSwc *output, char *error, size_t capacity);

/* EN: Release owned storage and zero the object. See ../swl_dispose_swc.md.
 * RU: Освободить память и обнулить объект. См. ../swl_dispose_swc.ru.md. */
void swl_dispose_swc(SwlSwc *library);

#ifdef __cplusplus
}
#endif
#endif
