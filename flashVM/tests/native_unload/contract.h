/* Copyright (c) 2026 bhgv
 * EN: Private contract of the Linux unload test, unrelated to package formats.
 * RU: Закрытый договор теста выгрузки в Linux, без связи с форматами пакетов.
 */
#ifndef FVM_TEST_NATIVE_UNLOAD_H
#define FVM_TEST_NATIVE_UNLOAD_H /* Local test / Локальная проверка. */
#include "flashvm/native_lease.h"

typedef struct Fixture
{
    FVM_NativeApiV2 api;          /* Negotiated table / Согласованная таблица. */
    FVM_NativeLease tokens[2];    /* Both generations / Обе регистрации. */
    unsigned int calls;           /* Successful callbacks / Успешные вызовы. */
    FVM_Result (*attempt)(FVM_Context *, const FVM_NativeLease *, size_t); /* Reentry / Повторный вход. */
} Fixture;

typedef struct Module
{
    FVM_Result (*install)(FVM_Context *, Fixture *); /* Test entry / Вход для теста. */
} Module;

#endif
