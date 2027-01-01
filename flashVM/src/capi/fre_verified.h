/* Copyright (c) 2027 bhgv
 * EN: Internal handoff after verification of the ANE registration.
 * RU: Внутренняя передача регистрации ANE после проверки.
 */
#ifndef FVM_FRE_VERIFIED_H
#define FVM_FRE_VERIFIED_H /* Header guard / Защита заголовка. */
#include "flashvm/fre.h"
#ifdef __cplusplus
extern "C" {
#endif

/* EN: Optional XML text borrowed only until the verified handoff.
 * RU: Необязательный текст XML, заимствованный до передачи регистрации. */
typedef struct ANE_Display
{
    FVM_ANESpan name;        /* Extension name / Имя расширения. */
    FVM_ANESpan description; /* Extension description / Описание. */
    FVM_ANESpan copyright;   /* Copyright text / Авторские права. */
} ANE_Display;


/* EN: Select platform as in ane.h and optionally borrow descriptor fields.
 * RU: Выбор по ane.h с дополнительными полями из дескриптора. */
FVM_Result fvm_ane_select_detail(const char *data, size_t size, const char *platform,
    size_t platform_size, FVM_ANEInfo *info, ANE_Display *fields);


/* EN: Copy verified version and fields before opening on owner. A positive
 * limit selects delayed publication. Publish out only on success.
 * RU: Скопировать проверенные поля до открытия у owner. Положительный limit
 * выбирает отложенную публикацию. Записать out при успехе. */
FVM_Result fvm_fre_open_verified(FVM_Context *owner, const FVM_FREBinding *binding,
    const ANE_Display *fields, size_t limit, FVM_FREExtension **out);

#ifdef __cplusplus
}
#endif
#endif
