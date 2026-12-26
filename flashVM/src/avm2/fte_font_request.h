/* Copyright (c) 2026 bhgv
 * [GC:] EN: Borrow exact face selectors from managed ElementFormat.
 * RU: Заимствовать точные селекторы шрифта из управляемого ElementFormat.
 */
#ifndef FVM_AVM2_FTE_FONT_REQUEST_H
#define FVM_AVM2_FTE_FONT_REQUEST_H
#include "flashvm/value.h"

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Face request shared by metric and line composition calls.
 * RU: Запрос шрифта, общий для метрик и компоновки строк. */
typedef struct FVM_FTEFaceRequest
{
    FVM_Value family;       /* Borrowed counted name / Заимствованное имя с длиной. */
    unsigned int variant;   /* Bold/italic mask / Маска жирности и наклона. */
    int embedded;           /* CFF rather than device / CFF вместо системного. */
    double pixels;          /* Requested size / Запрошенный размер. */
} FVM_FTEFaceRequest;


/* [GC:] EN: Read selectors from the caller-rooted format on its owner thread.
 * No allocation or guest invocation. Family borrows the managed description;
 * keep format rooted and unchanged until the next consumer returns.
 * On error out remains unchanged; no face discovery is performed here.
 * RU: Прочитать селекторы удерживаемого формата в потоке владельца.
 * Без аллокаций и гостевых вызовов. Family заимствует описание шрифта;
 * удерживать format неизменным до возврата потребителя. При ошибке out
 * неизменен; поиск шрифта здесь не выполняется. */
FVM_Result fvm_fte_font_request(FVM_Context *context, FVM_Object *format, FVM_FTEFaceRequest *out);

#ifdef __cplusplus
}
#endif
#endif
