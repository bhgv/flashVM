/* Copyright (c) 2026 bhgv
 * EN: Capture public Limbo declarations from the opened compiler input.
 * RU: Сбор открытых деклараций Limbo из уже открытого входа компилятора.
 */
#ifndef LIMBO_INTERFACE_SOURCE_H
#define LIMBO_INTERFACE_SOURCE_H
#include "dis_interface.h"


typedef struct LimboSourceMember
{
    size_t offset;  /* Byte offset in the retained module source. */
    size_t size;    /* Extent through the terminating semicolon. */
} LimboSourceMember;


typedef struct LimboInterfaceSource
{
    struct LimboInterfaceSource *next; /* Other declarations in this translation. */
    Src span;                         /* Coordinates from name list through closing brace. */
    StyxRpcDisBytes source;            /* Owned complete module declaration. */
    unsigned count;                   /* Direct source declarations. */
    LimboSourceMember members[];      /* Exact ranges inside source. */
} LimboInterfaceSource;


/* EN: Release the previous translation's source blocks and reset lexical state.
 * RU: Освободить блоки прежнего входа и сбросить состояние лексера. */
void limbo_interface_reset(void);


/* EN: Observe one accepted token from input at offsets begin and end.
 * RU: Учесть принятый токен из input со смещениями begin и end. */
void limbo_interface_token(Biobuf *input, int token, vlong begin, vlong end, const Src *span);


/* EN: Borrow the captured declaration of the checked compiler module.
 * RU: Заимствовать собранную декларацию проверенного модуля компилятора. */
const LimboInterfaceSource *limbo_interface_source(const Decl *module);


/* EN: Open regular Limbo source or the validated declaration of a .dis file.
 * RU: Открыть исходник Limbo либо проверенную декларацию из .dis. */
Biobuf *limbo_interface_include(char *path);


/* EN: Emit the description of the checked module at the end of its Dis image.
 * RU: Добавить описание проверенного модуля в конец его образа Dis. */
void limbo_interface_write(const Decl *module);

#endif
