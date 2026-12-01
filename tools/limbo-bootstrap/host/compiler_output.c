/* Copyright (c) 2026 bhgv
 * EN: Keep existing Dis and symbol files until their replacement is ready.
 * RU: Сохранение существующих файлов Dis и символов до готовности новых. */
#include <stdio.h>
#include "limbo.h"
#include "compiler_output.h"


/* EN/RU: See compiler_output.h. / См. compiler_output.h. */
Biobuf *limbo_output_stage(char **path)
{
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
}


/* EN/RU: See compiler_output.h. / См. compiler_output.h. */
int limbo_output_publish(const char *stage, const char *path)
{
    if (rename(stage, path) == 0)
    {
        return 1;
    }
    fprint(2, "can't publish %s: %r\n", path);
    return 0;
}
