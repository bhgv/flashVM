/* Copyright (c) 2026 bhgv
 * EN/RU: Shared decimal conversion / общий десятичный ввод-вывод.
 */
#ifndef MODELIO_TEXT_DECIMAL_H
#define MODELIO_TEXT_DECIMAL_H
#include <stddef.h>
#define MODELIO_TEXT_FLOAT_BYTES 64u
int modelio_text_parse_float(const unsigned char *text, size_t size, float *output);
int modelio_text_format_float(float value, char output[MODELIO_TEXT_FLOAT_BYTES]);
#endif
