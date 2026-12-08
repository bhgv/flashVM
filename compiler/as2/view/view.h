/* Copyright (c) 2026 bhgv
 * EN: Public AS2 View entry point and the diagnostic shared by both dialects.
 * RU: Публичная точка входа AS2 View и общая диагностика обоих диалектов.
 */
#ifndef AS2_VIEW_H
#define AS2_VIEW_H
#include <stddef.h>
#define AVM1_VIEW_ASINC_BINDING (-1) /* Capture/local count exceeded or a live ref cannot be detached. */
#define AS2_VIEW_ASINC_BINDING AVM1_VIEW_ASINC_BINDING /* Diagnostic code exposed by the AS2 API. */
#ifdef __cplusplus
extern "C"
{
#endif


/* EN: Copied source position of the first syntax/profile error.
 * RU: Скопированные координаты первой ошибки синтаксиса или профиля. */
typedef struct
{
    int code;    /* Dialect or display-profile diagnostic code; zero for host bounds. */
    int line;    /* One-based source line when supplied by the parser. */
    int column;  /* One-based source column when supplied by the parser. */
    long offset; /* Byte offset in the source, or zero for host bounds. */
} Avm1ViewDiagnostic;

typedef Avm1ViewDiagnostic As2ViewDiagnostic; /* Diagnostic type exposed by the AS2 API. */

/* EN: Compile a <=16 KiB UTF-8 display-profile unit to caller-owned FIR bytes.
 * Dynamic string values, including Unicode, are bound at execution, not parsed here.
 * Return 1 on success, 0 on syntax/profile/capacity failure. Failure sets *written=0
 * and leaves output untouched. Serialize calls with the AS2 frontend and AVM1 emitter.
 * No input pointer is retained and no I/O occurs.
 * RU: Скомпилировать UTF-8 источник bytes/size до 16 КиБ в буфер output/capacity.
 * При успехе вернуть 1 и записать размер в written. При ошибке вернуть 0, обнулить
 * written, оставить output без изменений и заполнить необязательный diagnostic.
 * Вызовы сериализуются с фронтендом AS2 и генератором AVM1. Ввод-вывод отсутствует,
 * указатели вызывающего не удерживаются. */
int as2_view_compile(const void *bytes,
                     size_t size,
                     unsigned char *output,
                     size_t capacity,
                     size_t *written,
                     As2ViewDiagnostic *diagnostic);


/* EN: As as2_view_compile, with private marks for linking a debugger source map.
 * RU: Как as2_view_compile, но со служебными метками для карты отладчика. */
int as2_view_compile_debug(const void *, size_t, unsigned char *, size_t, size_t *, As2ViewDiagnostic *);
#ifdef __cplusplus
}
#endif
#endif
