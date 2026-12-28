/* Copyright (c) 2026 bhgv
 * EN: Fixed PLY schema and bounded scalar cursor shared by reader modules.
 * RU: Фиксированная схема PLY и ограниченный курсор скаляров.
 */
#ifndef MODELIO_PLY_PRIVATE_H
#define MODELIO_PLY_PRIVATE_H
#include "modelio/ply.h"
#include <stdint.h>

typedef enum PlyFormat {
    PLY_ASCII = 0, /* Text decimals / Десятичный текст. */
    PLY_LE,        /* Little endian / LE. */
    PLY_BE         /* Big endian / BE. */
} PlyFormat;

typedef enum PlyScalar {
    PLY_SCALAR_INVALID = 0, /* Unknown type / Неизвестный тип. */
    PLY_I8, /* Signed byte / Знаковый байт. */
    PLY_U8, /* Unsigned byte / Беззнаковый байт. */
    PLY_I16, /* Signed 16-bit / Знаковый 16-битный. */
    PLY_U16, /* Unsigned 16-bit / Беззнаковый 16-битный. */
    PLY_I32, /* Signed 32-bit / Знаковый 32-битный. */
    PLY_U32, /* Unsigned 32-bit / Беззнаковый 32-битный. */
    PLY_F32, /* IEEE binary32 / IEEE binary32. */
    PLY_F64 /* IEEE binary64 / IEEE binary64. */
} PlyScalar;

typedef enum PlyProperty {
    PLY_X = 0, /* Position X / Позиция X. */
    PLY_Y, /* Position Y / Позиция Y. */
    PLY_Z, /* Position Z / Позиция Z. */
    PLY_NX, /* Normal X / Нормаль X. */
    PLY_NY, /* Normal Y / Нормаль Y. */
    PLY_NZ, /* Normal Z / Нормаль Z. */
    PLY_R, /* Red / Красный. */
    PLY_G, /* Green / Зелёный. */
    PLY_B, /* Blue / Синий. */
    PLY_A, /* Alpha / Альфа. */
    PLY_U, /* Vertex texture U / Текстурная U вершины. */
    PLY_V, /* Vertex texture V / Текстурная V вершины. */
    PLY_PROPERTY_COUNT /* Fixed schema bound / Предел схемы. */
} PlyProperty;

/* EN: Exact edge scalar lanes; never share vertex color presence masks.
 * RU: Точные компоненты ребра, независимые от маски цветов вершин. */
typedef enum PlyEdgeProperty {
    PLY_EDGE_VERTEX1 = 0, /* First endpoint / Первый конец. */
    PLY_EDGE_VERTEX2, /* Second endpoint / Второй конец. */
    PLY_EDGE_R, /* Red / Красный. */
    PLY_EDGE_G, /* Green / Зелёный. */
    PLY_EDGE_B, /* Blue / Синий. */
    PLY_EDGE_A, /* Alpha / Альфа. */
    PLY_EDGE_PROPERTY_COUNT /* Fixed record field cap / Предел полей. */
} PlyEdgeProperty;

typedef struct PlyEdgeField {
    PlyEdgeProperty property; /* Edge lane / Компонента. */
    PlyScalar scalar; /* Wire scalar type / Тип скаляра. */
} PlyEdgeField;

/* EN: Face record wire order, including both lists and scalar attributes.
 * RU: Порядок полей грани, включая оба списка и скалярные атрибуты. */
typedef enum PlyFaceProperty {
    PLY_FACE_NX = 0, /* Normal X / Нормаль X. */
    PLY_FACE_NY, /* Normal Y / Нормаль Y. */
    PLY_FACE_NZ, /* Normal Z / Нормаль Z. */
    PLY_FACE_R, /* Red / Красный. */
    PLY_FACE_G, /* Green / Зелёный. */
    PLY_FACE_B, /* Blue / Синий. */
    PLY_FACE_A, /* Alpha / Альфа. */
    PLY_FACE_INDICES, /* Index list / Список индексов. */
    PLY_FACE_UV, /* Corner UV list / Список UV углов. */
    PLY_FACE_PROPERTY_COUNT /* Fixed record cap / Предел полей. */
} PlyFaceProperty;

typedef struct PlyFaceField {
    PlyFaceProperty property; /* Face lane / Компонента. */
    PlyScalar scalar; /* Scalar type, invalid for lists / Тип скаляра, не для списка. */
} PlyFaceField;

typedef struct PlySpan {
    const unsigned char *data; /* Borrowed bytes / Заимствованные байты. */
    size_t size;              /* Byte length / Длина. */
} PlySpan;

typedef struct PlyField {
    PlyProperty property; /* Semantic lane / Компонента. */
    PlyScalar scalar;     /* Wire representation / Тип формата. */
} PlyField;

typedef struct PlySchema {
    PlyFormat format;    /* Body encoding / Кодировка тела. */
    size_t body;        /* First body byte / Первый байт тела. */
    size_t vertices;    /* Declared vertex count / Число вершин. */
    size_t faces;       /* Declared face count / Число граней. */
    unsigned field_count; /* Number of fields in wire order / Число полей. */
    unsigned mask;      /* Property presence mask / Маска полей. */
    unsigned attributes; /* Public optional flags / Открытые флаги. */
    PlyField fields[PLY_PROPERTY_COUNT]; /* Wire order fields / Порядок полей. */
    PlyScalar face_count_type; /* List count integer type / Тип размера списка. */
    PlyScalar face_index_type; /* List element type / Тип индекса. */
    unsigned uv_style; /* Matching UV alias pair, zero absent / Пара имён UV, ноль при отсутствии. */
    PlyScalar face_uv_count_type; /* UV list count / Размер списка UV. */
    PlyScalar face_uv_scalar; /* UV list item / Элемент списка UV. */
    size_t edges; /* Declared edge count / Число рёбер. */
    int edge_before_face; /* Body order after vertex / Порядок после vertex. */
    unsigned edge_mask; /* Independent edge presence / Маска ребра. */
    unsigned edge_field_count; /* Number of admitted lanes / Число полей. */
    PlyEdgeField edge_fields[PLY_EDGE_PROPERTY_COUNT]; /* Wire order / Порядок. */
    unsigned face_mask; /* Independent face presence mask / Маска грани. */
    unsigned face_field_count; /* Number of admitted lanes / Число полей. */
    PlyFaceField face_fields[PLY_FACE_PROPERTY_COUNT]; /* Wire order / Порядок. */
} PlySchema;

typedef struct PlyCursor {
    const unsigned char *data; /* Borrowed full input / Заимствованный вход. */
    size_t size;              /* Accessible bytes / Доступные байты. */
    size_t pos;               /* Next byte / Следующий байт. */
    PlyFormat format;          /* Body encoding / Кодировка. */
} PlyCursor;


/* EN/RU: Parse decimal unsigned range / Разобрать ограниченное целое. */
int modelio_ply_unsigned(PlySpan span, size_t maximum, size_t *out);


/* EN/RU: Test whether a scalar is an integer wire type / Целый тип. */
int modelio_ply_integer_type(PlyScalar type);


/* EN: Parse a bounded header, preserve wire field order; no allocation.
 * RU: Разобрать ограниченный заголовок, сохранить порядок; без выделения. */
modelio_ply_status modelio_ply_header(const unsigned char *data, size_t size, PlySchema *out);


/* EN: Consume nonnegative integer of declared wire type, range checked.
 * RU: Прочитать неотрицательное целое объявленного типа с проверкой диапазона. */
int modelio_ply_integer(PlyCursor *cursor, PlyScalar type, size_t *out);


/* EN: Consume float32/64 wire coordinate into finite float storage.
 * RU: Прочитать координату float32/64 в конечное хранилище float. */
int modelio_ply_real(PlyCursor *cursor, PlyScalar type, float *out);


/* EN: Require exact binary end or ASCII whitespace-only remainder.
 * RU: Требовать точный конец binary или только пробелы в ASCII. */
int modelio_ply_end(PlyCursor *cursor);

#endif
