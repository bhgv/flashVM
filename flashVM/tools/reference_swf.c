/* FlashVM: bounded DoAction or root-timeline runner for external SWF trace comparisons.
 * This tool does not simulate frame/input scheduling or certify whole-movie compatibility. */
#include "flashvm/avm1.h"
#include "flashvm/standard.h"
#include "flashvm/standard_text.h"
#include "flashvm/movieclip.h"
#include "flashvm/swf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* Write exact counted trace bytes, followed by one newline, to the chosen output stream. */
static FVM_Result output_trace(FVM_Context *context,
                               FVM_Object *receiver,
                               unsigned int count,
                               const FVM_Value *args,
                               FVM_Value *result,
                               void *userdata)
{
    FILE *stream = (FILE *)userdata;
    size_t length;
    (void)context;
    (void)receiver;
    fvm_value_undefined(result);
    if (count != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    length = fvm_value_string_size(args);
    if (fwrite(args[0].string, 1, length, stream) != length || fputc('\n', stream) == EOF)
    {
        return FVM_ERROR;
    }
    return FVM_OK;
}


/* Acknowledge only an explicit quit request; continue bounded execution without host I/O. */
static FVM_Result acknowledge_quit(FVM_Context *context,
                                   FVM_Object *receiver,
                                   unsigned int count,
                                   const FVM_Value *args,
                                   FVM_Value *result,
                                   void *userdata)
{
    const char *expected = "fscommand:quit"; /* Complete ASCII request accepted by this policy. */
    size_t i;
    unsigned char c;
    (void)context;
    (void)receiver;
    (void)userdata;
    fvm_value_undefined(result);
    if (count != 3 || args[0].type != FVM_VALUE_STRING || args[1].type != FVM_VALUE_STRING ||
        args[2].type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (args[2].number != 0 || fvm_value_string_size(args) != strlen(expected))
    {
        return FVM_UNSUPPORTED;
    }
    for (i = 0; expected[i]; ++i)
    {
        c = (unsigned char)args[0].string[i];
        if (c >= 'A' && c <= 'Z')
        {
            c = (unsigned char)(c + ('a' - 'A'));
        }
        if (c != (unsigned char)expected[i])
        {
            return FVM_UNSUPPORTED;
        }
    }
    return FVM_OK;
}


/* EN: Read path into owned data up to limit bytes. Return no buffer on failure.
 * RU: Прочитать до limit байт из path в data. При ошибке не возвращать буфер. */
static FVM_Result read_input(const char *path, unsigned long limit, unsigned char **data, size_t *size)
{
    FILE *stream;
    long length;
    unsigned char *buffer;
    *data = NULL;
    *size = 0;
    stream = fopen(path, "rb");
    if (!stream)
    {
        return FVM_ERROR;
    }
    if (fseek(stream, 0, SEEK_END) || (length = ftell(stream)) < 0 || (unsigned long)length > limit ||
        fseek(stream, 0, SEEK_SET))
    {
        fclose(stream);
        return FVM_INVALID_ARGUMENT;
    }
    buffer = (unsigned char *)malloc(length ? (size_t)length : 1);
    if (!buffer)
    {
        fclose(stream);
        return FVM_OUT_OF_MEMORY;
    }
    if (fread(buffer, 1, (size_t)length, stream) != (size_t)length || ferror(stream))
    {
        free(buffer);
        fclose(stream);
        return FVM_ERROR;
    }
    if (fclose(stream))
    {
        free(buffer);
        return FVM_ERROR;
    }
    *data = buffer;
    *size = (size_t)length;
    return FVM_OK;
}


/* EN: Register the supplied typeface as the device font in context. The
 * registration retains its own copy of the input bytes.
 * RU: Установить указанную гарнитуру в context. Регистрация хранит свою копию. */
static FVM_Result register_device_font(FVM_Context *context, const char *path)
{
    unsigned char *font = NULL;
    size_t size = 0;
    FVM_Result status = read_input(path, FVM_SWF_DEFAULT_LIMIT, &font, &size);
    if (status == FVM_OK)
    {
        status = fvm_standard_text_register_font(context, "device", font, size, 0);
    }
    free(font);
    return status;
}


/* Accept a bounded positive decimal tick count without signs, suffixes or overflow. */
static int parse_ticks(const char *text, unsigned int *ticks)
{
    unsigned int value = 0;
    const char *cursor = text;
    if (!*cursor)
    {
        return 0;
    }
    while (*cursor)
    {
        if (*cursor < '0' || *cursor > '9')
        {
            return 0;
        }
        value = value * 10 + (unsigned int)(*cursor++ - '0');
        if (value > 10000)
        {
            return 0;
        }
    }
    if (!value)
    {
        return 0;
    }
    *ticks = value;
    return 1;
}


/* Run actions or bounded root timeline ticks and report failures separately from traces. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_Context *context = NULL;
    unsigned char *data = NULL;
    size_t size = 0;
    FVM_Result status;
    FVM_Object *root = NULL;
    FVM_Value value;
    unsigned int ticks = 0;
    const char *path;
    const char *device_font = NULL;
    int argument = 1;
    int allow_quit = 0;
    if (argc > 1 && strcmp(argv[1], "--acknowledge-quit") == 0)
    {
        allow_quit = 1;
        ++argument;
    }
    if (argc > argument && strcmp(argv[argument], "--device-font") == 0)
    {
        if (argc <= argument + 1)
        {
            fprintf(stderr, "--device-font requires a typeface path\n");
            return 2;
        }
        device_font = argv[argument + 1];
        argument += 2;
    }
    if (argc == argument + 3 && strcmp(argv[argument], "--timeline") == 0 && parse_ticks(argv[argument + 1], &ticks))
    {
        path = argv[argument + 2];
    }
    else if (argc == argument + 1)
    {
        path = argv[argument];
    }
    else
    {
        fprintf(stderr,
                "Usage: flashvm_reference_swf [--acknowledge-quit] [--device-font PATH] [--timeline TICKS] INPUT.swf\n");
        return 2;
    }
    status = read_input(path, FVM_SWF_DEFAULT_LIMIT, &data, &size);
    if (status == FVM_OK)
    {
        status = fvm_config_init(&config);
    }
    if (status == FVM_OK)
    {
        config.instruction_limit = 10000000UL;
        status = fvm_runtime_create(&config, &runtime);
    }
    if (status == FVM_OK)
    {
        status = fvm_context_create(runtime, &context);
    }
    if (status == FVM_OK)
    {
        status = fvm_load_memory(context, data, size);
    }
    if (status == FVM_OK)
    {
        status = fvm_standard_install(context);
    }
    if (status == FVM_OK)
    {
        status = fvm_avm1_set_trace_rooted(context, output_trace, stdout, NULL);
    }
    if (status == FVM_OK && allow_quit)
    {
        status = fvm_avm1_set_url_rooted(context, acknowledge_quit, NULL, NULL);
    }
    if (status == FVM_OK && device_font)
    {
        status = register_device_font(context, device_font);
    }
    if (status == FVM_OK && ticks)
    {
        status = fvm_movieclip_load_swf(context, data, size, "root", &root);
    }
    if (status == FVM_OK && ticks)
    { /* [GC:] Publish the imported root before advancing any script that can collect it. */
        fvm_value_undefined(&value);
        value.type = FVM_VALUE_OBJECT;
        value.object = root;
        status = fvm_set_global(context, "_root", &value);
        if (status == FVM_OK)
        {
            status = fvm_set_global(context, "_level0", &value);
        }
    }
    free(data);
    if (status == FVM_OK)
    {
        status = ticks ? fvm_movieclip_advance(context, root, ticks) : fvm_swf_execute_actions(context);
    }
    if (fflush(stdout) && status == FVM_OK)
    {
        status = FVM_ERROR;
    }
    if (status != FVM_OK)
    {
        fprintf(stderr, "FlashVM result %d for %s\n", (int)status, path);
    }
    /* [GC:] Context destruction releases VM objects after the final sink invocation. */
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    return status == FVM_OK ? 0 : 1;
}
