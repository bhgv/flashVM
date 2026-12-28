/* Copyright (c) 2026 bhgv
 * EN: Encode AGAL1 relative constant sources from readable test parameters.
 * RU: Кодировать косвенные константы AGAL1 из читаемых параметров теста.
 */
#ifndef FLASHVM_TEST_GRAPHICS_RELATIVE_WIRE_FIXTURE_H
#define FLASHVM_TEST_GRAPHICS_RELATIVE_WIRE_FIXTURE_H
#include "graphics_program_fixture.h"


/* EN: Patch source A (0) or B (1) of the last instruction to vc[index+offset].
 * RU: Заменить источник A (0) или B (1) последней команды на vc[index+offset]. */
static void relative(Movie *movie, unsigned int source, unsigned int bank,
    unsigned int reg, unsigned int lane, int offset)
{
    unsigned char *p = movie->data + movie->size - AGAL_RECORD_BYTES + 8U + source * 8U;
    p[0] = (unsigned char)reg;
    p[2] = (unsigned char)offset;
    p[4] = AGAL_CONSTANT;
    p[5] = (unsigned char)bank;
    p[6] = (unsigned char)lane;
    p[7] = AGAL_INDIRECT_FLAG;
}


#endif
