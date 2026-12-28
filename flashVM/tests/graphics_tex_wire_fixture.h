/* Copyright (c) 2026 bhgv
 * EN: Independent AGAL1 texture operand recipe for source-built tests.
 * RU: Независимый рецепт операнда текстуры AGAL1 для тестов из исходников.
 */
#ifndef FLASHVM_TEST_GRAPHICS_TEX_WIRE_FIXTURE_H
#define FLASHVM_TEST_GRAPHICS_TEX_WIRE_FIXTURE_H
#include "graphics_program_fixture.h"


/* EN: Emit tex with independent wire assignments from the AGAL1 sampler
 * layout. Caller supplies shader, destination and coordinate recipe,
 * sampler number, signed eighths of LOD, and separate flag nibbles.
 * RU: Записать tex с независимыми полями AGAL1: шейдер, назначение,
 * координаты, номер fs, знаковые восьмые LOD и отдельные нибблы. */
static void emit_tex(Movie *movie, unsigned int type, unsigned int reg,
    unsigned int mask, Operand coordinate, unsigned int slot, int bias,
    unsigned int dimension, unsigned int repeat, unsigned int mip, unsigned int filter)
{
    const Operand unused = {0, 0, 0};
    unsigned char *p = movie->data + movie->size + 16U;
    emit(movie, 40, type, reg, mask, coordinate, unused);
    p[0] = (unsigned char)slot;
    p[2] = (unsigned char)bias;
    p[4] = 5;
    p[5] = (unsigned char)(dimension * 16U);
    p[6] = (unsigned char)(repeat * 16U);
    p[7] = (unsigned char)(mip + filter * 16U);
}
#endif
