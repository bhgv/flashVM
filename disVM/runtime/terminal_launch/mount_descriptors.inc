/* Copyright (c) 2026 bhgv
 * EN: Parse explicit descriptor grants before creating a mounted namespace.
 * RU: Разбирать явные разрешения на дескрипторы до создания пространства имён.
 */


/* EN: Populate descriptors and wait_reads, consuming only consecutive FD flags.
 * Return one if any were supplied, zero if absent, or -1 on malformed grants.
 * RU: Заполнить descriptors и wait_reads, разобрав подряд идущие ключи FD.
 * Вернуть один при наличии, ноль при отсутствии или -1 при ошибке. */
static int parse_descriptors(int argc, char **argv, int *at, int *descriptors, uint32_t *wait_reads)
{
    int separator = *at;
    int granted = 0;
    while (argc > separator + 1 && (!strcmp(argv[separator], "--fd3") || !strcmp(argv[separator], "--fd") ||
        !strcmp(argv[separator], "--fd-wait")))
    {
        int legacy = !strcmp(argv[separator], "--fd3");
        int waiting = !strcmp(argv[separator], "--fd-wait");
        char *end;
        long number = 3;
        if (!legacy)
        {
            const char *number_text = argv[++separator];
            number = strtol(number_text, &end, 10);
            if (!*number_text || *end || number < 3 || number >= DVM_LAUNCH_FD_COUNT || argc <= separator + 1)
            {
                fprintf(stderr, "disvm: --fd requires a guest FD 3 through %u and a host FD\n",
                    DVM_LAUNCH_FD_COUNT - 1);
                return -1;
            }
        }
        const char *descriptor = argv[separator + 1];
        long supplied = strtol(descriptor, &end, 10);
        struct stat metadata;
        if (!*descriptor || *end || supplied < 3 || supplied > INT_MAX || descriptors[number] ||
            fstat((int)supplied, &metadata) || (!S_ISSOCK(metadata.st_mode) && (waiting || !S_ISREG(metadata.st_mode))))
        {
            fprintf(stderr, "disvm: --fd/--fd3/--fd-wait requires a unique guest number and a delegated file or connected stream FD >= 3\n");
            return -1;
        }
        descriptors[number] = (int)supplied;
        if (waiting)
        {
            *wait_reads |= UINT32_C(1) << number;
        }
        granted = 1;
        separator += 2;
    }
    *at = separator;
    return granted;
}
