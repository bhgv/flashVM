/* Copyright (c) 2026 bhgv
 * EN: AVM2 checks with a borrowed live module session.
 * RU: Проверки AVM2 на заимствованной сессии живого модуля.
 */
#ifndef FVM_TEST_STYXRPC_MODULE_LEASE_H
#define FVM_TEST_STYXRPC_MODULE_LEASE_H
#include "flashvm/styxrpc_module.h"

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Exercise both engines with spec and a foreign proxy. Nonzero on success.
 * RU: Проверить оба режима со spec и чужим прокси. Успех даёт ненулевой результат. */
int test_module_leases(const FVM_StyxRpcLoadSpec *spec, FVM_Object *foreign);

#ifdef __cplusplus
}
#endif
#endif
