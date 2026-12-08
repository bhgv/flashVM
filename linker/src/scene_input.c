/* Copyright (c) 2026 bhgv
 * EN: Read bounded scene operands from the editor's counted byte stream.
 * RU: Читать ограниченные операнды сцены из массива байтов редактора.
 */
#include "scene.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>


/* EN: Check ASCII separators independently of the current character locale.
 * RU: Проверить разделитель ASCII независимо от текущей локали символов. */
static int space(char c)
{
    return c == ' ' || c == '\n' || c == '\r' || c == '\t';
}


/* EN: Borrow the next token from input until the end of the current plan.
 * Return zero at clean EOF without altering the error flag.
 * RU: Заимствовать следующий токен из input до конца плана.
 * Вернуть ноль на чистом EOF, сохраняя флаг ошибки. */
int swl_scene_token(SceneInput *input, const char **text, size_t *size)
{
    while (input->at != input->end && space(*input->at))
    {
        ++input->at;
    }
    *text = input->at;
    while (input->at != input->end && !space(*input->at))
    {
        ++input->at;
    }
    *size = (size_t)(input->at - *text);
    return *size != 0;
}


/* EN: Return one finite decimal operand, or mark input invalid. Accept
 * exponent notation emitted for small placement coefficients.
 * RU: Вернуть конечный десятичный операнд либо отметить ошибку.
 * Поддержать экспоненту, выдаваемую для малых коэффициентов матрицы. */
double swl_scene_number(SceneInput *input)
{
    const char *start;
    char text[64], *end;
    size_t size;
    if (!swl_scene_token(input, &start, &size) || size >= sizeof(text))
    {
        input->failed = 1;
        return 0;
    }
    size_t i;
    for (i = 0; i < size; ++i)
    {
        if (!strchr("0123456789.+-eE", start[i]) || !start[i])
        {
            input->failed = 1;
            return 0;
        }
    }
    memcpy(text, start, size);
    text[size] = '\0';
    double number = strtod(text, &end);
    if (end != text + size || !isfinite(number) || fabs(number) > 2147483647.0)
    {
        input->failed = 1;
        return 0;
    }
    return number;
}


/* EN: Read an exact integer within inclusive low and high from input.
 * RU: Прочитать точное целое от low до high включительно из input. */
int swl_scene_int(SceneInput *input, int low, int high)
{
    double number = swl_scene_number(input);
    if (number < low || number > high || floor(number) != number)
    {
        input->failed = 1;
        return low;
    }
    return (int)number;
}


/* EN: Append a checked identifier as an SWF C string. When optional, '~'
 * means absence and writes nothing. Reject an invalid token before appending.
 * RU: Добавить проверенное имя как строку SWF. При optional знак '~'
 * означает отсутствие имени. Некорректный токен не записывается. */
void swl_scene_name(SceneInput *input, Buffer *body, int optional)
{
    const char *name;
    size_t size;
    if (!swl_scene_token(input, &name, &size) || size > 64)
    {
        input->failed = 1;
        return;
    }
    if (optional && size == 1 && name[0] == '~')
    {
        return;
    }
    size_t i;
    for (i = 0; i < size; ++i)
    {
        char c = name[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' ||
            (i && ((c >= '0' && c <= '9') || c == '.' || c == '-'))))
        {
            input->failed = 1;
            return;
        }
    }
    swl_bytes(body, name, size);
    swl_byte(body, 0);
}
