/* Copyright (c) 2026 bhgv
 * EN: Authored SDL event sequence used by mounted and local acceptance tests.
 * RU: Исходная последовательность SDL для локальных тестов и маунта.
 */
#ifndef DVM_TEST_INPUT_SDL_FIXTURE_H
#define DVM_TEST_INPUT_SDL_FIXTURE_H
#include "../input_sdl_internal.h"

#define TEST_SDL_INPUT_EVENTS 17U /* Exact normalized records, including RESET. */


/* EN: Feed authored events for window with one foreign and synthetic sequence.
 * RU: Передать исходные события окна, чужие и синтетические исключить. */
int test_sdl_input_feed(DvmSdlInput *source, Uint32 window);


/* EN: Construct independent expected wire record at index 0..16.
 * RU: Построить независимую эталонную запись 0..16. */
void test_sdl_input_expected(unsigned index, StyxRpcInputEvent *event);

#endif
