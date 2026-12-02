/* Copyright (c) 2026 bhgv
 * EN: Exercise retained symbol maps, function names and exact line lookup.
 * RU: Проверка владения картами символов, имён функций и поиска строк.
 */
#include <stdio.h>
#include <stdlib.h>
#include "sblmap.h"
#include <string.h>


/* EN: Check decoded names and independent source positions, including a
 * source-map prefix whose framed tail has an invalid function PC.
 * RU: Проверить имена функций и независимые позиции в исходнике, в том
 * числе для карты с неверным PC функции в хвосте. */
static int names(void)
{
    static const char prefix[] = "limbo .sbl 2.1\r\nExample\r\n1\r\nmain.b\r\n3\r\n1.2,3 0\r\n4,5 1\r\n6,7 1\r\n";
    char input[256];
    SblMap *map = NULL;
    for (unsigned invalid = 0; invalid <= 1; ++invalid)
    {
        int size = snprintf(input, sizeof(input), "%s0\r\n2\r\n1:first\r\n0\r\n0\r\nn%u:Box.run\r\n0\r\n0\r\nn0\r\n",
                            prefix, invalid ? 1U : 2U);
        if (size < 0 || (size_t)size >= sizeof(input) || sblmap_parse(input, (size_t)size, &map, NULL, 0) != SBL_OK)
        {
            return 0;
        }
        memset(input, ' ', sizeof(input));
        const char *first = sblmap_function(map, 1);
        const char *second = sblmap_function(map, 2);
        int valid = !sblmap_function(map, 0) && !sblmap_function(map, 3) && sblmap_count(map) == 3;
        valid = valid && (invalid ? !first && !second : first && second && !strcmp(first, "first") &&
                                                       !strcmp(second, "Box.run"));
        sblmap_destroy(map);
        if (!valid)
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Exercise two retained maps across repeated parse failures and scanner resets.
 * RU: Проверить владение двумя картами при ошибках разбора и сбросах сканера. */
int main(void)
{
    char input[] = "limbo .sbl 2.1\nExample\n1\nmain.b\n2\n1.2,3 0\n4,5 1\n0\n";
    SblMap *map = NULL, *other = NULL, *before;
    SblEntry entry, saved;
    char error[2];
    size_t pc = 99, i;
    if (!(sblmap_parse(input, strlen(input), &map, error, sizeof(error)) == SBL_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    memset(input, 'X', sizeof(input) - 1);
    if (!(!strcmp(sblmap_module(map), "Example")))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(!strcmp(sblmap_file(map, 0), "main.b")))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(sblmap_entry(map, 0, &entry) == SBL_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    saved = entry;
    if (!(sblmap_entry(map, 2, &entry) == SBL_NOT_FOUND && !memcmp(&entry, &saved, sizeof(entry))))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(sblmap_entry(NULL, 0, &entry) == SBL_INVALID && !memcmp(&entry, &saved, sizeof(entry))))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(sblmap_find(map, 0, 1, 1, &pc) == SBL_OK && pc == 1))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    pc = 99;
    if (!(sblmap_find(map, 0, 2, 0, &pc) == SBL_NOT_FOUND && pc == 99))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(sblmap_find(map, 9, 1, 0, &pc) == SBL_INVALID && pc == 99))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(!sblmap_file(map, 1) && !sblmap_module(NULL)))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    before = map;
    for (i = 0; i < 64; ++i)
    {
        if (!(sblmap_parse("bad", 3, &map, error, sizeof(error)) != SBL_OK && map == before))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(sblmap_parse("limbo .sbl 2.1\nEmpty\n0\n0\n", strlen("limbo .sbl 2.1\nEmpty\n0\n0\n"), &other, NULL, 0) ==
              SBL_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        sblmap_destroy(other);
        if (!(sblmap_entry(map, 1, &entry) == SBL_OK && entry.start_line == 1))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
    }
    if (!(sblmap_parse("x", 4u * 1024u * 1024u + 1, &map, NULL, 0) == SBL_LIMIT && map == before))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(sblmap_parse(NULL, 1, &map, NULL, 0) == SBL_INVALID && map == before))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    sblmap_destroy(map);
    sblmap_destroy(NULL);
    if (!names())
    {
        fprintf(stderr, "incorrect function names or prefix fallback\n");
        return EXIT_FAILURE;
    }
    return 0;
}
