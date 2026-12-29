/* Copyright (c) 2026 bhgv
 * EN: Shared host/test-module state; module never links to FlashVM.
 * RU: Состояние хоста и тестового модуля; модуль не линкуется с FlashVM.
 */
#ifndef FVM_NATIVE_MODULE_TEST_H
#define FVM_NATIVE_MODULE_TEST_H
#include "flashvm/native_module.h"

typedef struct State
{
    FVM_NativeModule *module; /* Borrowed live handle / Живой handle. */
    FVM_Result (*close)(FVM_NativeModule *); /* Host-only operation / Операция хоста. */
    unsigned int calls;     /* Number of module entries / Число входов. */
    unsigned int blocked;   /* Refused active closes / Запрещённые активные close. */
    FVM_Object *collection; /* Expected collection argument / Ожидаемая коллекция. */
    FVM_Object *receiver;   /* Expected callback self / Ожидаемый self. */
    unsigned int text_calls; /* Ordered replacement entries / Порядок замен. */
    unsigned int released;  /* Collected captures / Собранные capture. */
} State;
#endif
