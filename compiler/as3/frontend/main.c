/* Copyright (c) 2026 bhgv
 * EN: Check a file through the same public syntax API available to an IDE.
 * RU: Проверить файл через тот же открытый API синтаксиса, что доступен IDE.
 */
#include "frontend.h"
#include <string.h>


/* EN: Read argv options or a source path, using argc to bound access.
 * Return 0 for success, 1 for invalid syntax and 2 for usage or I/O errors.
 * RU: Прочитать параметры или путь из argv, учитывая длину argc.
 * Вернуть 0 при успехе, 1 при ошибке синтаксиса и 2 при ошибке команды или ввода. */
int main(int argc, char **argv)
{
    FILE *input;
    As3Diagnostic diagnostic;
    int ok;
    if (argc == 2 && !strcmp(argv[1], "--help"))
    {
        puts("usage: as3_parse SOURCE\nSyntax only, no FIR/bytecode/SWF output.\nC API: "
             "as3_check(bytes,size,diagnostic), as3_read(stream,diagnostic).\nLimit: 2 MiB, UTF-8 "
             "without NUL; serialize parser calls.\nExit: 0 accepted, 1 rejected, 2 usage/I/O "
             "error.\nSee compiler/as3/README.md and README.ru.md.");
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "--version"))
    {
        puts("as3_parse 0.7.0 (C99 syntax API)");
        return 0;
    }
    if (argc != 2)
    {
        return 2;
    }
    input = fopen(argv[1], "rb");
    if (!input)
    {
        perror(argv[1]);
        return 2;
    }
    ok = as3_read(input, &diagnostic);
    if (fclose(input))
    {
        return 2;
    }
    if (!ok)
    {
        fprintf(stderr,
                "%s:%d:%d: %s E%d (byte %ld)\n",
                argv[1],
                diagnostic.line,
                diagnostic.column,
                diagnostic.message,
                diagnostic.code,
                diagnostic.offset);
    }
    return ok ? 0 : 1;
}
