/* Copyright (c) 2026 bhgv
 * EN: Private scene plan parser and aligned SWF bit writers.
 * RU: Внутренний разбор плана сцены и запись выровненных битов SWF.
 */
#ifndef SWL_SCENE_H
#define SWL_SCENE_H
#include "internal.h"

#define SWL_SCENE_WINDING_TAG 83 /* DefineShape4. / Фигура с правилом обхода. */
#define SWL_SCENE_WINDING_VERSION 10 /* First SWF with UsesFillWindingRule. / Первая версия с этим флагом. */


/* EN: Borrow one token stream for the duration of a scene link.
 * RU: Заимствовать поток токенов на время сборки сцены. */
typedef struct
{
    const char *at;  /* Next unread UTF-8 byte. / Следующий байт UTF-8. */
    const char *end; /* One past the last byte. / Конец диапазона. */
    int failed;      /* Sticky syntax error. / Признак ошибки синтаксиса. */
} SceneInput;


/* EN: Append MSB-first fields to an existing movie or tag body.
 * RU: Добавлять поля со старшего бита в байты фильма или тега. */
typedef struct
{
    Buffer *body;  /* Borrowed, never freed by the writer. / Заимствованный буфер. */
    unsigned free; /* Unused bits in the last byte. / Свободные биты последнего байта. */
} SceneBits;


/* EN: Borrow the next token, returning zero at EOF.
 * RU: Заимствовать следующий токен, вернуть ноль в конце. */
int swl_scene_token(SceneInput *input, const char **text, size_t *size);


/* EN: Read one bounded decimal operand, marking errors in input.
 * RU: Прочитать ограниченное десятичное число, сохраняя ошибку в input. */
double swl_scene_number(SceneInput *input);


/* EN: Read one exact integer within inclusive bounds.
 * RU: Прочитать точное целое в пределах включённых границ. */
int swl_scene_int(SceneInput *input, int low, int high);


/* EN: Append a checked identifier or skip the optional absence token.
 * RU: Добавить идентификатор либо пропустить признак отсутствия. */
void swl_scene_name(SceneInput *input, Buffer *body, int optional);


/* EN: Append width low bits to the borrowed cursor MSB-first.
 * RU: Добавить width младших битов в заимствованный курсор со старшего бита. */
void swl_scene_put(SceneBits *bits, int32_t value, unsigned width);


/* EN: Compute the shared signed bit width for four bounded values.
 * RU: Вычислить общий знаковый размер четырёх ограниченных значений. */
unsigned swl_scene_width(double a, double b, double c, double d);


/* EN: Append a rectangle using borrowed pixel bounds.
 * RU: Добавить прямоугольник из заимствованной рамки в пикселях. */
void swl_scene_rect(Buffer *body, const double box[4]);


/* EN: Append a matrix from borrowed coefficients and pixel translation.
 * RU: Добавить матрицу из заимствованных коэффициентов и сдвига в пикселях. */
void swl_scene_matrix(Buffer *body, const double matrix[6]);


/* EN: Append the shape body selected by code ('B', 'S' or 'W').
 * RU: Добавить тело фигуры, заданной командой code ('B', 'S' или 'W'). */
void swl_scene_shape(SceneInput *input, Buffer *body, char code);


/* EN: Encode one logical record's operands and return its SWF tag.
 * RU: Записать операнды одной логической записи и вернуть тег SWF. */
int swl_scene_record(SceneInput *input, Buffer *body, char code);


/* EN: Replace the owned FWS buffer with CWS or retain it on failure.
 * RU: Заменить собственный FWS на CWS, сохранив буфер при отказе. */
int swl_compress_movie(Buffer *movie, size_t header_size, char *error, size_t capacity);
#endif
