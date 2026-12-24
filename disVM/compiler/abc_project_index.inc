/* Copyright (c) 2026 bhgv
 * EN: Assemble the immutable debugger source index for an ABC project.
 * RU: Собирать неизменяемый индекс исходников отладчика проекта ABC.
 */

/* EN: Borrow the authored bytes of an IDE scene class. The generated header
 * occupies line one and the final wrapper line closes the method and class.
 * RU: Заимствовать пользовательский текст класса сцены. Первая строка содержит
 * служебный заголовок, последняя закрывает метод и класс. */
static const unsigned char *scene_body(const DvmAs3Input *source, size_t *length)
{
    const char footer[] = "\n} } }";
    const size_t tail = sizeof(footer) - 1;
    *length = 0;
    if (source->size <= tail || memcmp(source->data + source->size - tail, footer, tail))
    {
        return NULL;
    }
    const unsigned char *body = memchr(source->data, '\n', source->size - tail);
    if (!body)
    {
        return NULL;
    }
    ++body;
    *length = source->size - tail - (size_t)(body - source->data);
    return *length ? body : NULL;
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
    size_t count, DvmCompileOutput *output)
{
    FILE *stream = fir_temporary();
    if (!stream)
    {
        return DVM_COMPILE_RESOURCE;
    }
    fputs(FVM_ABC_SOURCE_INDEX, stream);
    for (size_t i = 0; i < count; ++i)
    {
        if (!project->declarations.selected[i])
        {
            continue;
        }
        const DvmAs3Input *source = &sources[i];
        hex(stream, (const unsigned char *)source->path, strlen(source->path));
        fputc(' ', stream);
        if (project->debug == DVM_AS3_DEBUG_SCENE)
        {
            size_t length;
            const unsigned char *body = i ? scene_body(source, &length) : NULL;
            if (body)
            {
                hex(stream, body, length);
            }
        }
        else
        {
            hex(stream, source->data, source->size);
        }
        fputc('\n', stream);
    }
    const DvmCompileStage result = dvm_compiler_capture(stream, &output->debug, &output->debug_size);
    fclose(stream);
    return result;
}
