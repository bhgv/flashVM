/* Copyright (c) 2026 bhgv
 * EN: Compile a named Limbo source in DisVM through its virtual namespace.
 * RU: Собирать именованный Limbo-исходник в DisVM через виртуальное пространство имён.
 */
#include "compiler_limbo.h"
#include "vfs/cancel.h"
#include "../../fir/v1/include/fir.h"
#include "../../tools/limbo-bootstrap/host/embedded.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* EN/RU: See compiler_limbo.h. / См. compiler_limbo.h. */
int dvm_limbo_script_path(const char *path)
{
    size_t size = strlen(path);
    return size >= 3 && !strcmp(path + size - 3, ".bs");
}

/* EN: Map a trusted physical line or an exact Coco/R byte position into the
 * borrowed primary snapshot. An error at EOF has an empty selectable span.
 * RU: Сопоставить физическую строку или позицию Coco/R с байтами основного
 * снимка. У ошибки в EOF допустимо пустое выделение. */
static void main_span(DvmCompileOutput *output, const unsigned char *source, size_t size)
{
    size_t first = 0;
    if (output->offset >= 0 && (size_t)output->offset <= size)
    {
        first = (size_t)output->offset;
        size_t end = first;
        if (end < size && source[end] != '\r' && source[end] != '\n')
        {
            do
            {
                end++;
            } while (end < size && (source[end] & 0xC0U) == 0x80U);
        }
        output->length = end - first;
        return;
    }
    output->offset = -1;
    for (int line = 1; line < output->line; ++line)
    {
        const unsigned char *newline = memchr(source + first, '\n', size - first);
        if (!newline)
        {
            return;
        }
        first = (size_t)(newline - source) + 1;
    }
    size_t end = first;
    while (end < size && source[end] != '\n' && source[end] != '\r')
    {
        end++;
    }
    output->offset = (long)first;
    output->length = end - first;
}

/* EN: Map the main-file log format to one physical UTF-8 byte line.
 * path/source/size belong to the job. Keep include errors as plain text.
 * RU: Сопоставить первую ошибку основного файла физической строке UTF-8.
 * path/source/size принадлежат заданию. Ошибки include сохраняются текстом. */
static void select_line(DvmCompileOutput *output, const char *path, const unsigned char *source, size_t size)
{
    const char *message = output->message;
    size_t length = strlen(path);
    const char *position = NULL;
    int kind = FIR_DIAG_SEMANTIC;
    if (!strncmp(message, path, length) && message[length] == ':')
    {
        position = message + length + 1;
        if (!strncmp(position, " Coco/R ", 8))
        {
            position += 8;
            kind = FIR_DIAG_SYNTAX;
        }
    }
    else if (!strncmp(message, "can't open ", 11) && !strncmp(message + 11, path, length) &&
             !strncmp(message + 11 + length, ": Coco/R ", 9))
    {
        position = message + 20 + length;
        kind = FIR_DIAG_SYNTAX;
    }
    if (!position || *position < '1' || *position > '9')
    {
        return;
    }
    char *end;
    long line = strtol(position, &end, 10);
    if (*end != ':' || line <= 0 || (unsigned long)line > size + 1U)
    {
        return;
    }
    output->kind = kind;
    output->line = (int)line;
    main_span(output, source, size);
}




/* EN: Stop the native compile at its next input or admission boundary.
 * RU: Остановить сборку на ближайшей границе чтения или допуска. */
static int compiler_cancelled(void *owner)
{
    (void)owner;
    return dvm_cancel_requested(dvm_cancel_current());
}


/* EN: Copy one structured location from the compiler, resolving its authored
 * file through the same virtual namespace used by the build.
 * RU: Скопировать структурированную позицию, разрешив имя исходника через
 * то же виртуальное пространство имён, что использовалось при сборке. */
static int report_location(const DvmLimboInputs *inputs, const LimboEmbeddedResult *result, DvmCompileOutput *output)
{
    DVM_NamespacePlan plan;
    if (result->line <= 0 || !dvm_namespace_plan(inputs->group, result->path, &plan))
    {
        return 0;
    }
    output->line = result->line;
    output->offset = result->offset;
    output->kind = result->offset >= 0 ? FIR_DIAG_SYNTAX : FIR_DIAG_SEMANTIC;
    snprintf(output->note, sizeof(output->note), "%s", result->note);
    if (!strcmp(inputs->path, plan.path))
    {
        main_span(output, inputs->source, inputs->size);
    }
    else
    {
        memcpy(output->file, plan.path, strlen(plan.path) + 1);
    }
    return 1;
}


/* EN/RU: See compiler_limbo.h. / См. compiler_limbo.h. */
void dvm_compile_limbo(DVM_Namespace *group, const char *path, unsigned char *source,
                       size_t size, int optimize, const DvmCompilerSources *overrides, DvmCompileOutput *output)
{
    memset(output, 0, sizeof(*output));
    output->offset = -1;
    if (size > LIMBO_WORKSPACE_FILE)
    {
        output->stage = DVM_COMPILE_LIMIT;
        strcpy(output->message, "Limbo source exceeds 2 MiB");
        return;
    }
    DvmLimboInputs inputs = {group, path, source, size, overrides};
    LimboEmbeddedResult result;
    int status = limbo_embedded_compile(path, optimize, dvm_limbo_script_path(path),
        dvm_compile_limbo_read, compiler_cancelled, &inputs, &result);
    if (status == LimboEmbeddedOk)
    {
        output->stage = DVM_COMPILE_OK;
        output->artifact = result.image;
        output->artifact_size = result.image_size;
        output->debug = result.symbols;
        output->debug_size = result.symbols_size;
        return;
    }
    output->stage = status == LimboEmbeddedSource ? DVM_COMPILE_SOURCE :
        status == LimboEmbeddedBackend ? DVM_COMPILE_BACKEND : DVM_COMPILE_RESOURCE;
    const char *message = result.log;
    if (status == LimboEmbeddedStopped)
    {
        message = "NC64 compilation cancelled";
    }
    else if (!*message)
    {
        message = "NC64 compiler could not produce a complete in-memory image and symbol map";
    }
    snprintf(output->message, sizeof(output->message), "%s", message);
    size_t length = strlen(output->message);
    while (length && output->message[length - 1] == '\n')
    {
        output->message[--length] = 0;
    }
    if (status == LimboEmbeddedSource && !report_location(&inputs, &result, output))
    {
        select_line(output, path, source, size);
    }
}
