/* Copyright (c) 2026 bhgv
 * EN: Command-line driver for the AS1 and AS2 executable AVM1 profiles.
 * RU: Командная строка исполняемых профилей AS1 и AS2 для AVM1.
 */
#include <stdio.h>
#include "backend.h"


/* EN: Compile a UTF-8 source to FIR using the input and output paths in argv.
 * argc must be 3. Return 2 for usage, 1 for I/O or compile failure, or 0 on success.
 * RU: Скомпилировать UTF-8 в FIR. Пути входа и выхода берутся из argv при argc=3.
 * Вернуть 2 при неверных аргументах, 1 при ошибке ввода-вывода/компиляции или 0. */
int main(int argc, char **argv)
{
    unsigned char source[AVM1_VIEW_SOURCE_MAX + 1];
    size_t size;
    unsigned char fir_text[AVM1_VIEW_FIR_CAPACITY];
    size_t used;
    int failed;
    Avm1ViewDiagnostic diagnostic;
    FILE *input;
    FILE *output;
    if (argc != 3)
    {
        fprintf(stderr, "usage: " AVM1_VIEW_PROGRAM " source.as output.fir\n");
        return 2;
    }
    input = fopen(argv[1], "rb");
    if (!input)
    {
        perror(argv[1]);
        return 1;
    }
    size = fread(source, 1, sizeof(source), input);
    failed = ferror(input) || size == sizeof(source);
    if (fclose(input))
    {
        failed = 1;
    }
    if (failed)
    {
        fprintf(stderr, AVM1_VIEW_LANGUAGE " view source read failed or exceeded %u bytes\n",
                AVM1_VIEW_SOURCE_MAX);
        return 1;
    }
    if (!AVM1_VIEW_COMPILE(source, size, fir_text, sizeof(fir_text), &used, &diagnostic))
    {
        if (diagnostic.code == AVM1_VIEW_ASINC_BINDING && diagnostic.line > 0)
        {
            fprintf(stderr, AVM1_VIEW_LANGUAGE " view %d:%d: asinc capture limit exceeded or live ref in a detached body\n",
                    diagnostic.line, diagnostic.column);
            return 1;
        }
        fprintf(stderr,
                AVM1_VIEW_LANGUAGE " view %d:%d: unsupported profile or error %d at %ld\n",
                diagnostic.line,
                diagnostic.column,
                diagnostic.code,
                diagnostic.offset);
        return 1;
    }
    output = fopen(argv[2], "wb");
    if (!output)
    {
        perror(argv[2]);
        return 1;
    }
    if (fwrite(fir_text, 1, used, output) != used)
    {
        fclose(output);
        remove(argv[2]);
        return 1;
    }
    failed = ferror(output);
    if (fclose(output))
    {
        failed = 1;
    }
    if (failed)
    {
        remove(argv[2]);
    }
    return failed ? 1 : 0;
}
