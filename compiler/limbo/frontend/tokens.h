/* Copyright (c) 2026 bhgv
 * EN: Scanner token spans for the compiler's semantic reader.
 * RU: Диапазоны токенов сканера для семантического чтения исходника. */
#ifndef LIMBO_TOKENS_H
#define LIMBO_TOKENS_H
#include "frontend.h"


typedef enum
{
    LIMBO_TOKEN_SYMBOL,    /* An identifier, keyword or operator. */
    LIMBO_TOKEN_NUMBER,    /* A decimal or radix number, integer or real. */
    LIMBO_TOKEN_TEXT,      /* A quoted or raw string. */
    LIMBO_TOKEN_CHARACTER /* A single character or escape. */
} LimboTokenKind;


typedef struct
{
    size_t offset;       /* First byte within the borrowed source. */
    size_t length;       /* Count of original source bytes. */
    LimboTokenKind kind; /* Literal decoding category or ordinary symbol. */
} LimboTokenSpan;


/* The receiver sees each scanned token during the call, excluding trivia and EOF. */
typedef void (*LimboTokenReceiver)(void *context, LimboTokenSpan token);


/* EN: Validate source and pass scanned tokens once. Borrow source and context during the call.
 * The receiver must not call the parser recursively. Discard captured spans on failure.
 * RU: Проверить исходник и передать токены за один проход. Источник и context заимствуются.
 * Получатель не может вызвать парсер рекурсивно. При ошибке отбросить собранные диапазоны. */
int limbo_check_tokens(const void *source, size_t size, LimboTokenReceiver receive, void *context,
    LimboDiagnostic *diagnostic);
#endif
