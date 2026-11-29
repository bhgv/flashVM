/* Copyright (c) 2026 bhgv
 * EN: Exercise the same script channel methods with either wait mode.
 * RU: Проверять одни и те же методы канала AS в обоих режимах ожидания.
 */
#ifndef FVM_TEST_CHANNEL_OPTIONS_FIXTURE_H
#define FVM_TEST_CHANNEL_OPTIONS_FIXTURE_H
#include "../src/capi/channel_options.h"


/* EN: Call send on the borrowed port with a borrowed value and numeric mode.
 * Copy the result into out and return the original VM status.
 * RU: Вызвать send у заимствованного порта с заданным значением и режимом.
 * Записать результат в out и вернуть статус VM. */
static FVM_Result test_channel_send(FVM_Context *context, FVM_Object *port,
    const FVM_Value *value, unsigned mode, FVM_Value *out)
{
    FVM_Value args[2];
    args[0] = *value;
    fvm_value_number(&args[1], mode);
    return fvm_object_call(context, port, "send", 2, args, out);
}


/* EN: Call recv on the borrowed port with a numeric mode and writable result.
 * RU: Вызвать recv у заимствованного порта с режимом и выходом для результата. */
static FVM_Result test_channel_recv(FVM_Context *context, FVM_Object *port,
    unsigned mode, FVM_Value *out)
{
    FVM_Value flags;
    fvm_value_number(&flags, mode);
    return fvm_object_call(context, port, "recv", 1, &flags, out);
}
#endif
