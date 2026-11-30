/* Copyright (c) 2026 bhgv
 * EN: Validate the optional wait mode of a script channel call.
 * RU: Проверить необязательный режим ожидания вызова канала AS.
 */
#ifndef FVM_CHANNEL_OPTIONS_H
#define FVM_CHANNEL_OPTIONS_H
#include "flashvm/value.h"

#define FVM_CHANNEL_NOWAIT 1 /* Probe readiness once. */
#define FVM_CHANNEL_COPY 2 /* A named send snapshots all supported nested slots. */
#define FVM_CHANNEL_SRECORD 4 /* Use the complete unified record. */
#define FVM_CHANNEL_SRECORD_DATA 8 /* Use the body of a unified record. */
#define FVM_CHANNEL_RECORD_MASK (FVM_CHANNEL_SRECORD | FVM_CHANNEL_SRECORD_DATA) /* Mutually exclusive views. */


#ifdef __cplusplus
extern "C" {
#endif

/* EN: Read the optional Number after required borrowed operands. Return 0 for
 * the port default, FVM_CHANNEL_NOWAIT for a probe, or -1 for invalid arguments.
 * RU: Прочитать необязательный Number после обязательных заимствованных
 * аргументов. Вернуть 0 для режима порта, FVM_CHANNEL_NOWAIT для пробы
 * или -1 при неверных аргументах. */
int fvm_channel_as_mode(unsigned argc, const FVM_Value *args, unsigned required);


/* EN: Read optional integer flags after required borrowed operands, using allowed as a bit mask.
 * Return 0 when omitted or -1 for unsupported flags, two record views, or invalid arguments.
 * RU: Прочитать необязательные флаги после обязательных операндов по маске allowed.
 * Вернуть 0 при отсутствии или -1 при неверных аргументах, флагах либо двух представлениях. */
int fvm_channel_as_flags(unsigned argc, const FVM_Value *args, unsigned required, unsigned allowed);

#ifdef __cplusplus
}
#endif
#endif
