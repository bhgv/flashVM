/* Copyright (c) 2026 bhgv
 * EN: Read a Coco/R attributed grammar and emit its ActionScript parser to stdout.
 * RU: Прочитать атрибутную грамматику Coco/R и вывести парсер ActionScript в stdout.
 */
#include "emit.h"
#include "cra.h"
#include "crf.h"
#include "crp.h"
#include "crs.h"
#include "crx.h"
#include <fcntl.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#define as_open _open     /* Open the original grammar byte-for-byte on Windows. */
#define as_close _close   /* Retire the borrowed grammar descriptor. */
#define as_grammar_mode (O_RDONLY | O_BINARY) /* Preserve CRLF input coordinates. */
#else
#include <unistd.h>
#define as_open open      /* Open the original grammar on POSIX. */
#define as_close close    /* Retire the borrowed grammar descriptor. */
#define as_grammar_mode O_RDONLY /* POSIX preserves CRLF bytes by default. */
#endif

int Errors;                       /* Required diagnostic counter owned by this process. */
extern Error_Func Custom_Error;   /* Diagnostic callback field in the vendored grammar parser. */


/* EN: Report the grammar diagnostic at line/column and byte offset to stderr.
 * RU: Записать диагностику грамматики со строкой, колонкой и смещением в stderr. */
static void grammar_error(int code, int line, int column, long position)
{
    ++Errors;
    fprintf(stderr, "%s:%d:%d: Coco/R grammar error %d (byte %ld)\n", source_name, line, column, code, position);
}


/* EN: Select AS1/AS2/AS3 from argv, parse the file and write only a valid grammar.
 * Return 2 for usage/I/O, 1 for grammar failure or 0 with generated source.
 * RU: Выбрать AS1/AS2/AS3 из argv, разобрать файл и вывести проверенную грамматику.
 * Вернуть 2 при ошибке ввода-вывода/параметров, 1 при ошибке грамматики, иначе 0. */
int main(int argc, char **argv)
{
    if (argc != 3 || strlen(argv[1]) != 5 || strncmp(argv[1], "--as", 4) ||
        argv[1][4] < '1' || argv[1][4] > '3' || strlen(argv[2]) >= CR_FRAME_PATH_CAPACITY)
    {
        fputs("usage: cocor-as --as1|--as2|--as3 grammar.atg > parser.as\n", stderr);
        return 2;
    }
    const int dialect = argv[1][4] - '0';
    strcpy(source_name, argv[2]);
    S_src = as_open(source_name, as_grammar_mode);
    if (S_src < 0)
    {
        perror(source_name);
        return 2;
    }
    lstfile = stderr;
    Custom_Error = grammar_error;
    InitTab();
    InitScannerTab();
    Parse();
    as_close(S_src);
    if (!Errors)
    {
        MakeScanner();
        MakeParser();
    }
    int status = 1;
    if (!Errors)
    {
        status = as_emit(stdout, compiler_name, dialect) || fflush(stdout) == EOF ? 2 : 0;
    }
    DoneTab();
    DoneScannerTab();
    return status;
}
