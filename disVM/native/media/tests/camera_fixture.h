/* Copyright (c) 2026 bhgv
 * EN: Deterministic two-frame exclusive camera for wire and owner tests.
 * RU: Детерминированная эксклюзивная камера с двумя кадрами для тестов.
 */
#ifndef DVM_TEST_CAMERA_FIXTURE_H
#define DVM_TEST_CAMERA_FIXTURE_H
#include "camera_tree.h"
#ifdef __cplusplus
extern "C" {
#endif
#define TEST_CAMERA_WIDTH 17U /* Odd width. */
#define TEST_CAMERA_HEIGHT 19U /* Frame exceeds the small test msize. */
#define TEST_CAMERA_BYTES (TEST_CAMERA_WIDTH * TEST_CAMERA_HEIGHT * 4U) /* Tight RGBA bytes. */


/* EN: Serve owned fd and require exact completed open/close count on disconnect.
 * RU: Обслужить собственный fd и проверить точное число open/close после разрыва. */
int test_camera_serve(int fd, unsigned opens);


/* EN: Compute the deterministic byte for generation (1-based), frame (0/1) and offset.
 * RU: Вычислить байт по поколению (с 1), номеру кадра (0/1) и смещению. */
unsigned char test_camera_byte(unsigned generation, unsigned frame, size_t offset);

#ifdef __cplusplus
}
#endif
#endif
