/* Copyright (c) 2026 bhgv
 * EN: Keep existing Dis and symbol files until their replacement is ready.
 * RU: Сохранение существующих файлов Dis и символов до готовности новых. */
#include <stdio.h>
#include "limbo.h"
#include "compiler_output.h"

#ifdef LIMBO_EMBEDDED
#include "embedded_internal.h"
#endif

/* EN/RU: See compiler_output.h. / См. compiler_output.h. */
Biobuf *limbo_output_stage(char **path)
{
#ifdef LIMBO_EMBEDDED
    size_t size = strlen(*path);
    int symbols = size > 4 && !strcmp(*path + size - 4, ".sbl");
    Biobuf *output = malloc(sizeof(*output));
    char *stage = strdup(*path);
    if (!output || !stage)
    {
        free(output);
        free(stage);
        return nil;
    }
    int fd = limbo_embedded_file(NULL, 0, symbols ? 2 : 1);
    if (fd < 0 || Binit(output, fd, OWRITE) == Beof)
    {
        if (fd >= 0)
        {
            close(fd);
        }
        free(output);
        free(stage);
        return nil;
    }
    output->flag = Bmagic;
    *path = stage;
    return output;
#else
    char *stage = smprint("%s.tmp.XXXXXX", *path);
    Biobuf *output = malloc(sizeof(*output));
    int fd;
    if (!stage || !output)
    {
        free(stage);
        free(output);
        werrstr("cannot allocate output staging buffer");
        return nil;
    }
    fd = mkstemp(stage);
    if (fd < 0)
    {
        free(stage);
        free(output);
        return nil;
    }
    if (Binit(output, fd, OWRITE) == Beof)
    {
        close(fd);
        remove(stage);
        free(stage);
        free(output);
        werrstr("cannot open output staging buffer");
        return nil;
    }
    output->flag = Bmagic; /* Bterm owns the descriptor and frees output. */
    *path = stage;
    return output;
#endif
}


/* EN/RU: See compiler_output.h. / См. compiler_output.h. */
int limbo_output_publish(const char *stage, const char *path)
{
#ifdef LIMBO_EMBEDDED
    /* EN/RU: Closing the private stream stages the product / закрытие потока принимает результат. */
    (void)stage;
    (void)path;
    return 1;
#else
    if (rename(stage, path) == 0)
    {
        return 1;
    }
    fprint(2, "can't publish %s: %r\n", path);
    return 0;
#endif
}
