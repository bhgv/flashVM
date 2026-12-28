/* Copyright (c) 2026 bhgv
 * EN: Internal token and section offsets shared by the structural probe and native reader.
 * RU: Внутренние токены и смещения для проверки структуры и нативного чтения.
 */
#ifndef MODELIO_STEP_SCAN_H
#define MODELIO_STEP_SCAN_H
#include "modelio/step.h"

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Token categories used by the bounded grammar. / RU: Виды токенов грамматики. */
typedef enum step_kind {
    STEP_EOF = 0,  /* Extent end / конец. */
    STEP_WORD,     /* Keyword or type name / имя. */
    STEP_STRING,   /* Quoted string / строка. */
    STEP_BINARY,   /* Quoted hex / двоичные данные. */
    STEP_ENUM,     /* Dot-delimited enum / перечисление. */
    STEP_NUMBER,   /* Integer or real / число. */
    STEP_REF,      /* Positive #ID / ссылка. */
    STEP_LPAREN,   /* Opening list / начало. */
    STEP_RPAREN,   /* Closing list / конец. */
    STEP_EQUAL,    /* Record assignment / присваивание. */
    STEP_COMMA,    /* Argument separator / разделитель. */
    STEP_SEMI,     /* Record terminator / конец записи. */
    STEP_OMIT      /* Omitted or derived value / пропуск. */
} step_kind;



/* EN: Borrowed token span. / RU: Заимствованный диапазон токена. */
typedef struct step_token {
    step_kind kind;                 /* Token category / вид. */
    const unsigned char *text;      /* Borrowed token start / начало. */
    size_t length;                  /* Bytes, including delimiters / длина. */
    size_t id;                      /* Numeric ID for STEP_REF / значение ID. */
} step_token;



/* EN: Per-call scan state. / RU: Состояние одного вызова. */
typedef struct step_scan {
    const unsigned char *data;      /* Borrowed input / вход. */
    size_t size;                    /* Accessible bytes / длина. */
    size_t pos;                     /* Current offset / смещение. */
    const modelio_step_limits *lim; /* Borrowed immutable limits / лимиты. */
    step_token token;               /* Current token / токен. */
    modelio_step_status status;     /* First failure / первая ошибка. */
    unsigned char *defined_ids;     /* Bitset for definitions / определения. */
    unsigned char *referenced_ids;  /* Bitset for references / ссылки. */
} step_scan;



/* EN: Exact two-pass extent. / RU: Границы двух проходов. */
typedef struct step_sections {
    modelio_step_info info;         /* Result metadata / сведения. */
    size_t data_start;              /* Immediately after DATA; / начало. */
    size_t data_end;                /* Immediately after ENDSEC; / конец. */
} step_sections;


/* EN: Advance scanner, preserving first error. / RU: Следующий токен, сохранить ошибку. */
int step_next(step_scan *s);


/* EN: Match current token exactly, without advancing. / RU: Сравнить текущий токен. */
int step_is_word(const step_scan *s, const char *word);


/* EN: Scan input and obtain section offsets on success. / RU: Проверить и вернуть смещения. */
modelio_step_status step_scan_exchange(const void *data, size_t size,
    const modelio_step_limits *limits, step_sections *out);

#ifdef __cplusplus
}
#endif
#endif
