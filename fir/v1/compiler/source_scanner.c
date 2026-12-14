/* Adapt legacy scanner fatal paths into recoverable library failures.
 * No upstream scanner/runtime is vendored or modified. */
#include <stdio.h>
#include <stdlib.h>
#include <setjmp.h>
#include "src1p.h"

static jmp_buf scanner_failure;


static void scanner_abort(int status)
{
    (void)status;
    longjmp(scanner_failure, 1);
}


static int scanner_message(FILE *stream, const char *format, ...)
{
    (void)stream;
    (void)format;
    return 0;
}

#define exit scanner_abort
#define fprintf scanner_message
#include "src1s.c"

#undef exit
#undef fprintf


extern void source_parser_reset(void);


int source_parser_run(unsigned char *text, int size)
{
    if (setjmp(scanner_failure))
    {
        return 0;
    }
    source_parser_reset();
    Parse(text, size);
    return 1;
}


/* EN: Resume the generated scanner at the byte after a markup slice.
 * RU: Продолжить работу сгенерированного сканера после байтов фрагмента разметки. */
void source_seek_markup(long position)
{
    while (S_BuffPos < position)
    {
        S_NextCh();
    }
    S_NextPos = position;
    S_NextLen = 0;
    S_NextLine = S_CurrLine;
    S_NextCol = S_CurrCol - 1;
}
