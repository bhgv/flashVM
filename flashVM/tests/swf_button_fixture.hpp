/* Copyright (c) 2026 bhgv
 * EN: Shared authored button shapes and state records.
 * RU: Общие фигуры и записи состояний авторских кнопок.
 */
#ifndef FVM_TEST_SWF_BUTTON_FIXTURE_HPP
#define FVM_TEST_SWF_BUTTON_FIXTURE_HPP /* Guard the native button fixture helpers. */
#define FVM_SHAPE_FIXTURE_ONLY
#include "swf_shape.cpp"
#include "../src/swf/button_constants.h"

namespace
{


/* EN: Give the shared rectangle fixture a distinct opaque fill.
 * RU: Задать прямоугольнику из общего теста отдельный непрозрачный цвет. */
Bytes tile(unsigned id, unsigned channel)
{
    Bytes result = shape(id, 32);
    result[13] = channel == 0 ? 255 : 0;
    result[14] = channel == 1 ? 255 : 0;
    result[15] = channel == 2 ? 255 : 0;
    return result;
}


/* EN: Encode one button child, optionally including DefineButton2 color data.
 * RU: Закодировать элемент кнопки с цветом для DefineButton2. */
void child(Bytes &records, unsigned state, unsigned id, long shift, bool extended)
{
    records.push_back((unsigned char)state);
    u16(records, id);
    u16(records, 1);
    append(records, matrix(shift, 0));
    if (extended)
    {
        records.push_back(0);
    }
}


/* EN: Add FileAttributes and a one-method ABC script to an otherwise native SWF.
 * RU: Добавить FileAttributes и скрипт ABC с одним методом к нативному SWF. */
inline void button_as3_header(Bytes &tags)
{
    const unsigned char prefix[] = {0, 0, 0, 0, 0, 16, 0, 46, 0,
        1, 1, 1, 1, 1, 1, 1, /* Empty constant pools. */
        1, 0, 0, 0, 0,       /* One script initializer signature. */
        0, 0, 1, 0, 0, 1,    /* Metadata, classes, script and body count. */
        0, 0, 1, 0, 0, 1, 0x47, 0, 0}; /* returnvoid with no exceptions or traits. */
    Bytes abc;
    abc.assign(prefix, prefix + sizeof(prefix));
    Bytes attributes(4);
    attributes[0] = 8; /* FileAttributes.ActionScript3. */
    tag(tags, 69, attributes);
    tag(tags, 82, abc);
}
}
#endif
