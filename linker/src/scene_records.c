/* Copyright (c) 2026 bhgv
 * EN: Encode logical display-list, media and action records for SWL scenes.
 * RU: Упаковывать записи списка показа, изображений и действий сцен SWL.
 */
#include "scene.h"
#include <string.h>


/* EN: Encode PlaceObject2 for a new character, or a matrix-only move at a depth.
 * RU: Записать PlaceObject2 нового ресурса или обновление матрицы на данной глубине. */
static void placement(SceneInput *input, Buffer *body)
{
    int id = swl_scene_int(input, 0, 65535);
    int depth = swl_scene_int(input, 1, 65535);
    double matrix[6];
    unsigned at;
    for (at = 0; at < 6; ++at)
    {
        matrix[at] = swl_scene_number(input);
    }
    size_t flags = body->size;
    swl_byte(body, id ? 6 : 5);
    swl_word(body, depth);
    if (id)
    {
        swl_word(body, id);
    }
    swl_scene_matrix(body, matrix);
    size_t before = body->size;
    swl_scene_name(input, body, 1);
    if (body->size != before)
    {
        body->data[flags] |= 32;
    }
}


/* EN: Append ActionSetTarget for the requested ancestor, or root for -1.
 * RU: Добавить ActionSetTarget для требуемого предка или корня при -1. */
static void button_parent(Buffer *body, int parents)
{
    swl_byte(body, 139);
    if (parents == -1)
    {
        swl_word(body, 2);
        swl_byte(body, '/');
    }
    else
    {
        swl_word(body, 3 * parents);
        int at;
        for (at = 0; at < parents; ++at)
        {
            if (at)
            {
                swl_byte(body, '/');
            }
            swl_bytes(body, "..", 2);
        }
    }
    swl_byte(body, 0);
}


/* EN: Encode a button that sets target frame and stops when released.
 * RU: Записать кнопку, переходящую на заданный кадр и останавливающуюся при отпускании. */
static void button(SceneInput *input, Buffer *body)
{
    static const double identity[6] = {1, 0, 0, 1, 0, 0}; /* Button local transform. / Матрица кнопки. */
    unsigned id = swl_scene_int(input, 1, 65535);
    unsigned child = swl_scene_int(input, 1, 65535);
    unsigned frame = swl_scene_int(input, 1, 65535);
    int parents = swl_scene_int(input, -1, 64);
    swl_word(body, id);
    swl_byte(body, 15);
    swl_word(body, child);
    swl_word(body, 1);
    swl_scene_matrix(body, identity);
    swl_byte(body, 0);
    if (parents)
    {
        button_parent(body, parents);
    }
    swl_byte(body, 129);
    swl_word(body, 2);
    swl_word(body, frame - 1);
    swl_byte(body, 7);
    swl_byte(body, 0);
}


/* EN: Decode the editor's exact hex AVM1 block into body, including ActionEnd.
 * RU: Декодировать блок AVM1 редактора из hex в тело тега, включая ActionEnd. */
static void actions(SceneInput *input, Buffer *body)
{
    static const char digits[] = "0123456789abcdef"; /* Hex map. / Алфавит hex. */
    const char *text;
    size_t size, at;
    if (!swl_scene_token(input, &text, &size) || (size & 1U) || size > 65534 || size < 2)
    {
        input->failed = 1;
        return;
    }
    for (at = 0; at < size; at += 2)
    {
        const char *high = text[at] ? strchr(digits, text[at]) : NULL;
        const char *low = text[at + 1] ? strchr(digits, text[at + 1]) : NULL;
        if (!high || !low)
        {
            input->failed = 1;
            return;
        }
        swl_byte(body, (unsigned)((high - digits) * 16 + (low - digits)));
    }
    if (text[size - 1] != '0' || text[size - 2] != '0')
    {
        input->failed = 1;
    }
}


/* EN: Decode the application's checked base64 media to DefineBitsJPEG2 bytes.
 * RU: Декодировать проверенное приложением изображение base64 для DefineBitsJPEG2. */
static void image(SceneInput *input, Buffer *body)
{
    static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    const char *text;
    size_t size, at;
    swl_word(body, swl_scene_int(input, 1, 65535));
    if (!swl_scene_token(input, &text, &size) || (size & 3U) || size < 4)
    {
        input->failed = 1;
        return;
    }
    if ((size / 4) * 3 > SWL_SCENE_MOVIE_LIMIT + 2U)
    {
        body->failed = 1;
        return;
    }
    unsigned remaining = 0, value = 0, padding = 0;
    for (at = 0; at < size; ++at)
    {
        if (text[at] == '=' && at >= size - 2)
        {
            ++padding;
            continue;
        }
        const char *digit = text[at] ? strchr(alphabet, text[at]) : NULL;
        if (!digit || padding)
        {
            input->failed = 1;
            return;
        }
        value = (value << 6) | (unsigned)(digit - alphabet);
        remaining += 6;
        if (remaining >= 8)
        {
            remaining -= 8;
            swl_byte(body, value >> remaining);
        }
    }
}


/* EN: Write the exact named library exports, each identified by character ID.
 * RU: Записать экспортируемые имена библиотеки с ID каждого ресурса. */
static void exports(SceneInput *input, Buffer *body)
{
    int count = swl_scene_int(input, 1, 65535);
    swl_word(body, count);
    while (count-- && !input->failed && !body->failed)
    {
        swl_word(body, swl_scene_int(input, 1, 65535));
        swl_scene_name(input, body, 0);
    }
}


/* EN: Append the operands of the given logical code to a reusable body.
 * Return its standard SWF tag number or -1 for an unknown code.
 * RU: Добавить операнды команды code в переиспользуемое тело тега.
 * Вернуть номер стандартного тега SWF, либо -1 для неизвестной команды. */
int swl_scene_record(SceneInput *input, Buffer *body, char code)
{
    switch (code)
    {
        case 'S':
        case 'B':
            swl_scene_shape(input, body, code);
            return 32;
        case 'W':
            swl_scene_shape(input, body, code);
            return SWL_SCENE_WINDING_TAG;
        case 'J':
            image(input, body);
            return 21;
        case 'P':
            placement(input, body);
            return 26;
        case 'D':
            swl_word(body, swl_scene_int(input, 1, 65535));
            return 28;
        case 'L':
            swl_scene_name(input, body, 0);
            return 43;
        case 'A':
            actions(input, body);
            return 12;
        case 'H':
            button(input, body);
            return 7;
        case 'X':
            exports(input, body);
            return 56;
        case 'F':
            return 1;
        case 'E':
            return 0;
        default:
            return -1;
    }
}
