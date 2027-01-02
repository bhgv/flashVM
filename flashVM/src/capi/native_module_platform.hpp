/* Copyright (c) 2026 bhgv
 * EN: Isolate operating-system library handles from the portable lease owner.
 * RU: Изолировать библиотечные handle ОС от переносимого владельца отзывов.
 */
#ifndef FVM_NATIVE_MODULE_PLATFORM_HPP
#define FVM_NATIVE_MODULE_PLATFORM_HPP
#include "flashvm/native_module.h"

namespace fvm_native_module_platform
{
/* EN: Open only an absolute trusted path and return the OS handle.
 * RU: Открыть только абсолютный доверенный путь и вернуть handle ОС. */
FVM_Result open(const char *path, void *&handle);

/* EN: Borrow the immutable descriptor from a loaded library.
 * RU: Заимствовать неизменяемый дескриптор загруженной библиотеки. */
const FVM_NativeModuleDescriptorV1 *descriptor(void *handle);

/* EN: Borrow an optional stack descriptor. RU: Заимствовать дескриптор стека. */
const FVM_NativeModuleDescriptorV2 *stack_descriptor(void *handle);


/* EN: Dispose of an OS handle; non-success leaves it owned by caller.
 * RU: Освободить handle ОС; при ошибке владельцем остаётся вызывающий. */
FVM_Result close(void *handle);
}
#endif
