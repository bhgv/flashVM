/* Copyright (c) 2026 bhgv
 * EN: Keep the AVM1 loading restriction shared by byte and VFS Loader entry points.
 * RU: Использовать одинаковое ограничение загрузки AVM1 для ByteArray и VFS Loader.
 */
#ifndef FVM_AVM2_LOADER_SECURITY_HPP
#define FVM_AVM2_LOADER_SECURITY_HPP
#include "names.hpp"

#define FVM_AVM2_DISABLE_AVM1_KEY "_avm2DisableAVM1Loading" /* Owner's AVM1 loader policy. */
#define FVM_AVM2_DISABLED_AVM1_ERROR 2111 /* SecurityError for loading an AVM1 movie after disabling it. */

namespace fvm_avm2
{


/* EN: Report the current owner restriction without executing a script accessor.
 * RU: Прочитать ограничение владельца без вызова сценарного аксессора. */
bool avm1_loading_disabled(FVM_Context *context);


/* [GC:] EN: Reject a valid AVM1 byte source before a loadBytes job can enter the queue.
 * RU: Отклонить корректный AVM1-источник до постановки loadBytes в очередь. */
FVM_Result check_loader_bytes_policy(FVM_Context *, const unsigned char *, size_t);
}
#endif
