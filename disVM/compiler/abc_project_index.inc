/* Copyright (c) 2026 bhgv
 * EN: Assemble the immutable debugger source index for an ABC project.
 * RU: Собирать неизменяемый индекс исходников отладчика проекта ABC.
 */

/* EN: Build a bounded source table for one generated timeline class.
 * RU: Построить ограниченную таблицу исходников одного класса таймлайна. */
typedef struct
{
    FirAbcSourceRange ranges[FVM_ABC_SOURCE_UNITS];         /* Borrowed by FIR / заимствуются FIR. */
    char paths[FVM_ABC_SOURCE_UNITS][DVM_COMPILER_MAX_PATH]; /* Owned virtual names / виртуальные имена. */
    const unsigned char *bodies[FVM_ABC_SOURCE_UNITS];      /* Borrowed input slices / участки входа. */
    size_t sizes[FVM_ABC_SOURCE_UNITS];                     /* Exact authored lengths / длины кода. */
    size_t count;                                          /* Populated rows / заполненные строки. */
} SceneSourceRanges;


/* EN: Read decimal digits within a counted generated header.
 * RU: Считать десятичное число в пределах служебного заголовка. */
static size_t scene_number(const unsigned char **at, const unsigned char *end)
{
    size_t result = 0;
    while (*at < end && **at >= '0' && **at <= '9')
    {
        result = result * 10 + (**at - '0');
        ++*at;
        if (result > DVM_COMPILER_MAX_SOURCE)
        {
            return 0;
        }
    }
    return result;
}


/* EN: Count authored logical lines with the compiler's CR/LF conventions.
 * RU: Подсчитать строки исходника по правилам CR/LF компилятора. */
static unsigned scene_lines(const unsigned char *at, const unsigned char *end)
{
    unsigned count = 0;
    for (; at < end; ++at)
    {
        if (*at == '\n' || (*at == '\r' && (at + 1 == end || at[1] != '\n')))
        {
            ++count;
        }
    }
    return count;
}


/* EN: Find counted frame comments. Skip an entire borrowed script before
 * looking for the next header, so authored comments cannot introduce spans.
 * RU: Найти комментарии с длиной кадра. Пропускать весь исходник перед
 * поиском следующего заголовка, чтобы комментарии автора не задавали позиции. */
static int scene_ranges(const DvmAs3Input *source, int root, SceneSourceRanges *table)
{
    table->count = 0;
    if (!source->size)
    {
        return 1;
    }
    const char prefix[] = "// @fvm-frame ";
    const unsigned char *at = source->data;
    const unsigned char *end = at + source->size;
    const size_t path_length = strlen(source->path);
    unsigned line = 1;
    size_t previous = 0;
    while (at < end)
    {
        const unsigned char *nl = memchr(at, '\n', end - at);
        if (!nl)
        {
            break;
        }
        if ((size_t)(nl - at) < sizeof(prefix) || memcmp(at, prefix, sizeof(prefix) - 1))
        {
            line += scene_lines(at, nl + 1);
            at = nl + 1;
            continue;
        }
        const unsigned char *field = at + sizeof(prefix) - 1;
        const size_t frame = scene_number(&field, nl);
        if (frame <= previous || frame > 120 || field >= nl || *field++ != ' ')
        {
            return 0;
        }
        const size_t bytes = scene_number(&field, nl);
        if (field != nl || !bytes || bytes >= (size_t)(end - (nl + 1)) ||
            table->count == FVM_ABC_SOURCE_UNITS || path_length < 4)
        {
            return 0;
        }
        previous = frame;
        const unsigned char *body = nl + 1;
        size_t row = table->count++;
        char *path = table->paths[row];
        int written;
        if (frame == 1 && !root)
        {
            written = snprintf(path, sizeof(table->paths[row]), "%s", source->path);
        }
        else
        {
            written = snprintf(path, sizeof(table->paths[row]), "%.*s-frame-%u.as3",
                (int)path_length - 4, source->path, (unsigned)frame);
        }
        if (written < 0 || (size_t)written >= sizeof(table->paths[row]) || body[bytes] != '\n')
        {
            return 0;
        }
        const unsigned first = line + 1;
        const unsigned last = first + scene_lines(body, body + bytes);
        const FirAbcSourceRange range = {path, first, last};
        table->ranges[row] = range;
        table->bodies[row] = body;
        table->sizes[row] = bytes;
        line = first + scene_lines(body, body + bytes + 1);
        at = body + bytes + 1;
    }
    return 1;
}


/* EN: Write borrowed bytes in the editor's existing hexadecimal source spelling.
 * RU: Записать заимствованные байты в штатной шестнадцатеричной записи редактора. */
static void hex(FILE *file, const unsigned char *data, size_t size)
{
    static const char digits[] = "0123456789abcdef"; /* Hex digits. / Цифры hex. */
    for (size_t i = 0; i < size; ++i)
    {
        fputc(digits[data[i] >> 4], file);
        fputc(digits[data[i] & 15], file);
    }
}


/* EN: Freeze each source in order, preserving the exact editor snapshot after launch.
 * RU: Заморозить исходники по порядку, сохранив точные снимки редактора после запуска. */
static DvmCompileStage source_index(const DvmAs3Input *sources, const Project *project,
    size_t count, int paths_only, DvmCompileOutput *output)
{
    FILE *stream = fir_temporary();
    if (!stream)
    {
        return DVM_COMPILE_RESOURCE;
    }
    fputs(paths_only ? "PATHS1\n" : FVM_ABC_SOURCE_INDEX, stream);
    size_t units = 0;
    if (project->debug == DVM_AS3_DEBUG_SCENE)
    {
        /* Unit one retains the VM's standalone alias. / Первая запись сохраняет псевдоним ВМ. */
        hex(stream, (const unsigned char *)sources[0].path, strlen(sources[0].path));
        fputs(" \n", stream);
        ++units;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (!project->declarations.selected[i])
        {
            continue;
        }
        const DvmAs3Input *source = &sources[i];
        if (paths_only)
        {
            hex(stream, (const unsigned char *)source->path, strlen(source->path));
            fputc('\n', stream);
        }
        else if (project->debug == DVM_AS3_DEBUG_SCENE)
        {
            SceneSourceRanges table;
            if (!scene_ranges(source, i == 0, &table) || table.count > FVM_ABC_SOURCE_UNITS - units)
            {
                fclose(stream);
                snprintf(output->message, sizeof(output->message), "AS3 scene debugger source index exceeds its limit");
                return DVM_COMPILE_LIMIT;
            }
            units += table.count;
            for (size_t row = 0; row < table.count; ++row)
            {
                hex(stream, (const unsigned char *)table.paths[row], strlen(table.paths[row]));
                fputc(' ', stream);
                hex(stream, table.bodies[row], table.sizes[row]);
                fputc('\n', stream);
            }
        }
        else
        {
            hex(stream, (const unsigned char *)source->path, strlen(source->path));
            fputc(' ', stream);
            hex(stream, source->data, source->size);
            fputc('\n', stream);
        }
    }
    const DvmCompileStage result = dvm_compiler_capture(stream, &output->debug, &output->debug_size);
    fclose(stream);
    return result;
}
