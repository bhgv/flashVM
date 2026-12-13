/* Source/FIR/linker libraries execute here without borrowing either VM heap. */
#include "compiler_engine.h"
#include "engine_internal.h"
#include "frame_actions.h"
#include "fir_abc.h"
#include "source_marked.h"
#include "swl.h"
#include "../../common/debug/abc_source.h"
#include "../../common/debug/avm1_source.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* Copy one complete staged stream to bounded owned bytes. stream is borrowed;
 * destination/size are caller slots. Return stage on failure without publishing
 * a partial buffer. Rewind/read errors are distinct from an oversized result. */
DvmCompileStage dvm_compiler_capture(FILE *stream, unsigned char **destination, size_t *size)
{
    long length;
    unsigned char *bytes;
    if (fflush(stream) || (length = ftell(stream)) < 0 || fseek(stream, 0, SEEK_SET))
    {
        return DVM_COMPILE_RESOURCE;
    }
    if ((unsigned long)length > DVM_COMPILER_MAX_RESULT)
    {
        return DVM_COMPILE_LIMIT;
    }
    bytes = malloc(length ? (size_t)length : 1);
    if (!bytes)
    {
        return DVM_COMPILE_RESOURCE;
    }
    if (fread(bytes, 1, (size_t)length, stream) != (size_t)length || ferror(stream))
    {
        free(bytes);
        return DVM_COMPILE_RESOURCE;
    }
    *destination = bytes;
    *size = (size_t)length;
    return DVM_COMPILE_OK;
}


/* Write a linker's borrowed emission once to the private staged stream user.
 * Return nonzero only after consuming all bytes. No VM callback or publication. */
static int write_swf(void *user, const unsigned char *bytes, size_t size)
{
    return fwrite(bytes, 1, size, user) == size;
}


/* Release result-owned buffers; output is borrowed and may already be empty. */
void dvm_compile_dispose(DvmCompileOutput *output)
{
    if (output)
    {
        free(output->artifact);
        free(output->debug);
        output->artifact = NULL;
        output->debug = NULL;
        output->artifact_size = output->debug_size = 0;
    }
}


/* Execute a complete bounded transaction through the selected libraries.
 * All streams, FIR and linker objects stay private and retire on every path.
 * No borrowed input is retained; only a fully completed result owns byte buffers. */
static void compile(
    int language, int target, int optimize, const unsigned char *source, size_t size,
    DvmCompileOutput *output, unsigned unit)
{
    FILE *input = NULL;
    FILE *fir = NULL;
    FILE *debug = NULL;
    FILE *binary = NULL;
    FILE *object = NULL;
    FILE *canonical = NULL;
    FirModule *module = NULL;
    SwlContext *linker = NULL;
    unsigned char *swo = NULL;
    size_t swo_size = 0;
    FirSourceDiagnostic diagnostic;
    SwlOptions options = {640, 480, 12, 0};
    if (!output)
    {
        return;
    }
    memset(output, 0, sizeof(*output));
    output->offset = -1;
    output->stage = DVM_COMPILE_INVALID;
    const int frame = target == DVM_COMPILER_TARGET_ACTIONS;
    const int avm2 = target == DVM_COMPILER_TARGET_SWF9;
    if (language < 1 || language > 4 || target < 1 || (target > DVM_COMPILER_TARGET_ACTIONS && !avm2) ||
        (avm2 && language != FIR_AS3) ||
        (frame && language != FIR_AS2) || (optimize != 0 && optimize != 1) ||
        (!source && size))
    {
        snprintf(output->message, sizeof(output->message), "invalid compiler request");
        return;
    }
    if (size > DVM_COMPILER_MAX_SOURCE)
    {
        output->stage = DVM_COMPILE_LIMIT;
        snprintf(output->message, sizeof(output->message), "source exceeds 64 KiB");
        return;
    }
    output->stage = DVM_COMPILE_RESOURCE;
    FirTemporaryFactory previous = fir_temporary_factory(dvm_build_memory_stream);
    fir = fir_temporary();
    module = malloc(sizeof(*module));
    if (!fir || !module)
    {
        goto done;
    }
    if (!frame)
    {
        input = fir_temporary();
        debug = fir_temporary();
        binary = fir_temporary();
        if (!input || !debug || !binary || (size && fwrite(source, 1, size, input) != size) ||
            fseek(input, 0, SEEK_SET))
        {
            goto done;
        }
    }
    output->stage = DVM_COMPILE_SOURCE;
    if (frame)
    {
        if (!dvm_frame_source(fir, source, size, output, unit != 0))
        {
            goto done;
        }
    }
    else if (!(unit ? fir_source_marked(input, fir, (FirLanguage)language, "ide_build",
                          output->message, sizeof(output->message), &diagnostic) :
                fir_source_debug(input,
                          fir,
                          (FirLanguage)language,
                          "ide_build",
                          output->message,
                          sizeof(output->message),
                          &diagnostic,
                          debug)))
    {
        output->kind = diagnostic.kind;
        if (diagnostic.has_location)
        {
            output->line = diagnostic.line;
            output->offset = diagnostic.byte_offset;
            output->length = diagnostic.byte_length;
        }
        goto done;
    }
    output->stage = DVM_COMPILE_VERIFY;
    if (fseek(fir, 0, SEEK_SET) || !fir_parse(fir, module, output->message, sizeof(output->message)) ||
        !fir_verify(module, output->message, sizeof(output->message)) ||
        (optimize && !fir_optimise(module, output->message, sizeof(output->message))) ||
        !fir_verify(module, output->message, sizeof(output->message)))
    {
        goto done;
    }
    /* CLI backends consume serialized FIR. Reparse the same canonical form so
     * removed constant temporaries cannot change value-slot allocation merely
     * because the service emits in-process. Original FIRDBG1 remains separate. */
    if (target != 2)
    {
        output->stage = DVM_COMPILE_RESOURCE;
        canonical = fir_temporary();
        if (!canonical || !fir_print(canonical, module) || fseek(canonical, 0, SEEK_SET))
        {
            goto done;
        }
        output->stage = DVM_COMPILE_VERIFY;
        if (!fir_parse(canonical, module, output->message, sizeof(output->message)) ||
            !fir_verify(module, output->message, sizeof(output->message)))
        {
            goto done;
        }
    }
    output->stage = DVM_COMPILE_BACKEND;
    if (target == 1)
    {
        if (!fir_dis(binary, module, output->message, sizeof(output->message)))
        {
            goto done;
        }
    }
    else if (target == 2)
    {
        if (!fir_print(binary, module))
        {
            output->stage = DVM_COMPILE_RESOURCE;
            goto done;
        }
    }
    else
    {
        object = fir_temporary();
        if (!object)
        {
            output->stage = DVM_COMPILE_RESOURCE;
            goto done;
        }
        const int compiled = avm2 ? fir_abc_debug(object, module, unit ? FVM_ABC_IDE_SOURCE : NULL,
                output->message, sizeof(output->message)) :
            fir_object_debug(object, module, unit, output->message, sizeof(output->message));
        if (!compiled)
        {
            goto done;
        }
        output->stage = dvm_compiler_capture(object, &swo, &swo_size);
        if (output->stage != DVM_COMPILE_OK)
        {
            goto done;
        }
        if (frame)
        {
            dvm_frame_actions(swo, swo_size, output);
            goto done;
        }
        if (avm2)
        {
            const SwlAbcBlock block = {swo, swo_size, NULL, 0};
            output->stage = DVM_COMPILE_BACKEND;
            if (!swl_link_abc_movie(&options, &block, 1, NULL, 1, write_swf, binary,
                                    output->message, sizeof(output->message)))
            {
                goto done;
            }
        }
        else
        {
            linker = swl_create(&options);
            if (!linker)
            {
                output->stage = DVM_COMPILE_RESOURCE;
                goto done;
            }
            output->stage = DVM_COMPILE_BACKEND;
            int (*emit)(SwlContext *, SwlWriter, void *, char *, size_t) = unit ? swl_emit_uncompressed : swl_emit;
            if (!swl_add_object(linker, swo, swo_size, output->message, sizeof(output->message)) ||
                !emit(linker, write_swf, binary, output->message, sizeof(output->message)))
            {
                goto done;
            }
        }
    }
    output->stage = dvm_compiler_capture(binary, &output->artifact, &output->artifact_size);
    if (output->stage == DVM_COMPILE_OK && !avm2)
    {
        output->stage = dvm_compiler_capture(debug, &output->debug, &output->debug_size);
    }
done:
    if (output->stage != DVM_COMPILE_OK)
    {
        dvm_compile_dispose(output);
        if (!output->message[0])
        {
            snprintf(output->message,
                     sizeof(output->message),
                     "compiler staging or output failed at stage %d",
                     output->stage);
        }
    }
    else
    {
        output->message[0] = 0;
    }
    if (input)
    {
        fclose(input);
    }
    if (fir)
    {
        fclose(fir);
    }
    if (debug)
    {
        fclose(debug);
    }
    if (binary)
    {
        fclose(binary);
    }
    if (object)
    {
        fclose(object);
    }
    if (canonical)
    {
        fclose(canonical);
    }
    swl_destroy(linker);
    free(swo);
    free(module);
    fir_temporary_factory(previous);
}


/* EN/RU: See compiler_engine.h. / См. compiler_engine.h. */
void dvm_compile(
    int language, int target, int optimize, const unsigned char *source, size_t size, DvmCompileOutput *output)
{
    compile(language, target, optimize, source, size, output, 0);
}


/* EN/RU: See compiler_engine.h. / См. compiler_engine.h. */
void dvm_compile_debug_actions(const unsigned char *source, size_t size, unsigned unit, DvmCompileOutput *output)
{
    if (!unit || unit > FVM_AVM1_SOURCE_UNIT_MAX)
    {
        memset(output, 0, sizeof(*output));
        output->stage = DVM_COMPILE_INVALID;
        output->offset = -1;
        strcpy(output->message, "invalid source unit for debugger");
        return;
    }
    compile(FIR_AS2, DVM_COMPILER_TARGET_ACTIONS, 0, source, size, output, unit);
}


/* EN/RU: See compiler_engine.h. / См. compiler_engine.h. */
void dvm_compile_debug_swf(int language, const unsigned char *source, size_t size, DvmCompileOutput *output)
{
    if (language == FIR_AS3)
    {
        compile(language, DVM_COMPILER_TARGET_SWF9, 0, source, size, output, 1);
        return;
    }
    compile(language, 3, 0, source, size, output, 1);
    if (output->stage == DVM_COMPILE_OK && !dvm_link_source_symbols(source, size, output))
    {
        dvm_compile_dispose(output);
        output->stage = DVM_COMPILE_BACKEND;
    }
}
