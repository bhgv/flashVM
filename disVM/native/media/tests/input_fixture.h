/* Copyright (c) 2026 bhgv
 * EN: Deterministic input stream shared by wire, mounted and VM owner tests.
 * RU: Детерминированный поток ввода для wire, маунта и VM.
 */
#ifndef DVM_TEST_INPUT_FIXTURE_H
#define DVM_TEST_INPUT_FIXTURE_H
#include "input_tree.h"
#ifdef __cplusplus
extern "C" {
#endif

#define TEST_INPUT_COUNT 141U /* Longer than twice the worker FIFO. */
#define TEST_INPUT_CONTACTS 2U /* Declared test contact capacity. */


/* EN: Fill the canonical event at index in the given open generation.
 * RU: Заполнить каноническое событие по индексу и поколению открытия. */
void test_input_event(unsigned generation, unsigned index, StyxRpcInputEvent *event);


/* EN: Serve the fixture on owned connected descriptor; verify open/close counts.
 * RU: Обслужить выданный дескриптор; проверить числа открытий/закрытий. */
int test_input_serve(int fd, unsigned opens);

#ifdef __cplusplus
}
#endif
#endif
