/* Copyright (c) 2026 bhgv
 * EN: Deterministic native evdev source for the real poll/read mapper tests.
 * RU: Детерминированный источник evdev для тестов настоящего poll/read.
 */
#ifndef DVM_TEST_INPUT_EVDEV_FIXTURE_H
#define DVM_TEST_INPUT_EVDEV_FIXTURE_H
#include "../input_evdev_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TEST_EVDEV_EVENTS 13U /* Expected DVI1 records before sync loss. */

extern const DvmInputDriver test_evdev_driver; /* Test pipe: state NULL causes sync loss; nonnull holds final B. */


/* EN: Fill one expected normalized event (index 0..12).
 * RU: Заполнить ожидаемое нормализованное событие индексом 0..12. */
void test_evdev_expected(unsigned index, StyxRpcInputEvent *event);

#ifdef __cplusplus
}
#endif
#endif
