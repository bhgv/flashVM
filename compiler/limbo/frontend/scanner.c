/* Copyright (c) 2026 bhgv
 * EN: Adapt Coco/R scanner errors and forward consumed token spans.
 * RU: Обработка ошибок сканера Coco/R и передача диапазонов прочитанных токенов. */
#include <stdio.h>
#include <stdlib.h>
#include <setjmp.h>
#include "limbop.h"
#include "tokens.h"

static LimboTokenReceiver token_receiver; /* Borrowed callback for one serialized parse. */
static void *token_context;              /* Borrowed callback state for that parse. */

static jmp_buf scanner_failure; /* Active parse's recovery point. */
static unsigned nesting;       /* Active guarded grammar rules. */
static unsigned long work;     /* Guarded rule entries in the active parse. */
static int limit_hit;          /* Zero, nesting failure or work limit failure. */


/* EN: Account for a grammar entry and abort at a parser resource limit.
 * RU: Учесть вход в правило и прервать разбор при превышении лимита. */
void limbo_syntax_enter(void)
{
    if (++nesting > 512)
    {
        limit_hit = 1;
        longjmp(scanner_failure, 1);
    }
    if (++work > 4000000UL)
    {
        limit_hit = 2;
        longjmp(scanner_failure, 1);
    }
}


/* EN: Release one recursion level on a successful rule exit.
 * RU: Снять один уровень рекурсии при завершении правила. */
void limbo_syntax_leave(void)
{
    --nesting;
}


/* EN: Return the guard failure code for the most recent parse.
 * RU: Вернуть код превышения лимита последнего разбора. */
int limbo_parser_limit_hit(void)
{
    return limit_hit;
}


/* EN: Intercept the scanner's process exit. The parser reports its own status.
 * RU: Перехватить завершение процесса из сканера. Статус определяет парсер. */
static void scanner_abort(int status)
{
    (void)status;
    longjmp(scanner_failure, 1);
}


/* EN: Discard scanner reports to stream. The caller retrieves the diagnostics.
 * RU: Поглотить вывод сканера в stream. Диагностику получает вызывающий код. */
static int scanner_message(FILE *stream, const char *format, ...)
{
    (void)stream;
    (void)format;
    return 0;
}

#define exit scanner_abort          /* Recover in the current parse. */
#define fprintf scanner_message     /* Report through the embedding API. */
#undef S_Get
#define S_Get limbo_raw_scanner_get  /* Scanning before span capture. */
#include "limbos.c"

#undef exit
#undef fprintf
#undef S_Get


/* EN: Advance the Coco/R scanner and expose accepted token spans to the compiler backend.
 * RU: Продвинуть сканер Coco/R и передать транслятору диапазоны полученных токенов. */
int limbo_S_Get(void)
{
    int token = limbo_raw_scanner_get();
    if (token_receiver && token > EOF_Sym && token < No_Sym)
    {
        LimboTokenKind kind = LIMBO_TOKEN_SYMBOL;
        switch (token)
        {
            case characterSym:
                kind = LIMBO_TOKEN_CHARACTER;
                break;
            case textSym:
                kind = LIMBO_TOKEN_TEXT;
                break;
            case numberSym:
            case radixSym:
                kind = LIMBO_TOKEN_NUMBER;
                break;
            default:
                break;
        }
        token_receiver(token_context, (LimboTokenSpan){(size_t)S_NextPos, (size_t)S_NextLen, kind});
    }
    return token;
}


/* EN: Capture the tokens consumed by the ordinary parser during one syntax check.
 * RU: Сохранить токены штатного парсера за одну проверку синтаксиса. */
int limbo_check_tokens(const void *source, size_t size, LimboTokenReceiver receive, void *context,
    LimboDiagnostic *diagnostic)
{
    int ok;
    token_receiver = receive;
    token_context = context;
    ok = limbo_check(source, size, diagnostic);
    token_receiver = NULL;
    token_context = NULL;
    return ok;
}


/* EN: Reset the generated parser's diagnostics before the next source.
 * RU: Сбросить диагностику сгенерированного парсера перед новым исходником. */
extern void limbo_parser_reset(void);


/* EN: Run the parser on size bytes of borrowed text. Return zero on a guard abort.
 * RU: Разобрать size байтов заимствованного text. При прерывании вернуть ноль. */
int limbo_parser_run(unsigned char *text, int size)
{
    nesting = 0;
    work = 0;
    limit_hit = 0;
    if (setjmp(scanner_failure))
    {
        return 0;
    }
    limbo_parser_reset();
    Parse(text, size);
    return 1;
}
