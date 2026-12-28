/* Exercise the public VM-independent service, ownership and recovery contract. */
#include "compiler_engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* Reject a failed stage that leaked partial buffers or successful extents.
 * output borrows one completed result. Return one only for fully empty failure. */
static int failed_cleanly(const DvmCompileOutput *output)
{
    return output->stage != DVM_COMPILE_OK && !output->artifact && !output->debug && !output->artifact_size &&
           !output->debug_size && output->message[0];
}


/* EN: Verify the optional frame compiler's owned action block and clean errors.
 * RU: Проверить отдельный байткод кадрового компилятора и чистые отказы. */
static int frame_actions(void)
{
    static const unsigned char valid[] = "this._x += 1;\nthis._rotation += 0.2;\n"
                                         "this._rotation -= .1; this._x *= 2.; this._y += 2e-1;\n"
                                         "this.gotoAndPlay(1);";
    DvmCompileOutput output;
    int ok;
    dvm_compile(2, DVM_COMPILER_TARGET_ACTIONS, 0, valid, sizeof(valid)-1, &output);
#ifdef DVM_TEST_FRAME_ACTIONS
    ok = output.stage == DVM_COMPILE_OK && output.artifact && output.artifact_size > 1 &&
        output.artifact[output.artifact_size-1] == 0 && !output.debug && !output.message[0];
    dvm_compile_dispose(&output);
    static const unsigned char invalid[] = "_root.stop();\n_root.flag = ;";
    dvm_compile(2, DVM_COMPILER_TARGET_ACTIONS, 0, invalid, sizeof(invalid)-1, &output);
    ok = ok && output.stage == DVM_COMPILE_SOURCE && output.line == 2 && failed_cleanly(&output);
#else
    ok = output.stage == DVM_COMPILE_BACKEND && failed_cleanly(&output);
#endif
    dvm_compile_dispose(&output);
    return ok;
}


/* EN: Resolve one borrowed package dependency to exercise the discovery loader.
 * RU: Найти одну заимствованную зависимость для проверки загрузки пакета. */
static int find_large_dependency(void *user, const char *entry, const char *name, DvmAs3Input *source)
{
    (void)entry;
    if (strcmp(name, "demo.answer"))
    {
        return 0;
    }
    *source = *(const DvmAs3Input *)user;
    return 1;
}


/* EN: Compile a large entry and dependency from explicit and discovered snapshots.
 * RU: Собрать крупный исходник и зависимость из явного снимка и через поиск пакета. */
static int large_as3_sources(void)
{
    static const char entry[] = "package { import demo.answer; public class Document extends flash.display.Sprite "
        "{ public function Document() { trace(answer()); } } }";
    static const char dependency[] = "package demo { public function answer():Number { return 42; } }";
    const size_t padding = 128U * 1024U;
    unsigned char *root = malloc(padding + sizeof(entry) - 1U);
    unsigned char *imported = malloc(padding + sizeof(dependency) - 1U);
    int ok = root && imported;
    if (ok)
    {
        memset(root, ' ', padding);
        memset(imported, ' ', padding);
        memcpy(root + padding, entry, sizeof(entry) - 1U);
        memcpy(imported + padding, dependency, sizeof(dependency) - 1U);
        DvmAs3Input files[] = {
            {"/project/Document.as3", root, padding + sizeof(entry) - 1U},
            {"/project/demo/answer.as3", imported, padding + sizeof(dependency) - 1U}
        };
        DvmCompileOutput output;
        dvm_compile_as3_project(files, 2, 1, 0, &output);
        ok = output.stage == DVM_COMPILE_OK && output.artifact_size > 8U;
        dvm_compile_dispose(&output);
        if (ok)
        {
            dvm_compile_as3_project_sources(files, 1, 0, 1, find_large_dependency, &files[1], &output);
            ok = output.stage == DVM_COMPILE_OK && output.artifact_size > 8U && output.debug_size > 4U * padding;
            dvm_compile_dispose(&output);
        }
    }
    free(root);
    free(imported);
    return ok;
}


/* Run bounded success/failure cycles or compile with an unavailable TMPDIR.
 * argv is borrowed; no callbacks, VM or threads. Return nonzero with a concrete
 * stderr diagnostic. Every produced buffer retires, including failed checks. */
int main(int argc, char **argv)
{
    static const unsigned char source[] = "# π😀\nimplement M;M:module{value:fn():int;};value():int{"
                                          "sum:=0;for(i:=0;i<7;i++){sum+=6;}return sum;}";
    static const unsigned char bad[] = "implement M;M:module{value:fn():int;};value():int{return missing;}";
    static const unsigned char table[] = "implement M;M:module{value:fn():big;};value():big{return big 42;}";
    DvmCompileOutput output;
    int cycle;
    if (argc == 2 && !strcmp(argv[1], "--temp-failure"))
    {
#if defined(__linux__) && defined(DVM_TEST_FRAME_ACTIONS)
        if (!frame_actions())
        {
            fputs("FAIL frame compilation depends on the temporary directory\n", stderr);
            return 1;
        }
#endif
        dvm_compile(4, 1, 0, source, sizeof(source) - 1, &output);
        if (output.stage != DVM_COMPILE_OK || !output.artifact || !output.artifact_size)
        {
            dvm_compile_dispose(&output);
            fputs("FAIL Dis bytecode compilation depends on the temporary directory\n", stderr);
            return 1;
        }
        dvm_compile_dispose(&output);
        static const unsigned char movie[] = "trace(43);";
        for (int language = 1; language <= 3; ++language)
        {
            dvm_compile(language, DVM_COMPILER_TARGET_SWF, 0, movie, sizeof(movie) - 1, &output);
            if (output.stage != DVM_COMPILE_OK || output.artifact_size < 8 ||
                (memcmp(output.artifact, "FWS", 3) && memcmp(output.artifact, "CWS", 3)))
            {
                fprintf(stderr, "FAIL AS%d bytecode compilation with unavailable TMPDIR: %s\n", language, output.message);
                dvm_compile_dispose(&output);
                return 1;
            }
            dvm_compile_dispose(&output);
        }
        return 0;
    }
    if (!large_as3_sources())
    {
        fputs("FAIL AS3 project input larger than 64 KiB\n", stderr);
        return 1;
    }
    static const unsigned char scalar[] = "var x:Number = 0;\nwhile (x < 6) { x += 1; }\n"
                                          "if (x == 6) { trace(x * 7); } else { trace(0); }";
    for (int optimize = 0; optimize <= 1; ++optimize)
    {
        dvm_compile(3, DVM_COMPILER_TARGET_SWF9, optimize, scalar, sizeof(scalar) - 1, &output);
        if (output.stage != DVM_COMPILE_OK || output.artifact_size < 8 ||
            memcmp(output.artifact, "CWS\x09", 4) || output.debug || output.debug_size)
        {
            goto failed;
        }
        dvm_compile_dispose(&output);
    }
    dvm_compile_debug_swf(3, scalar, sizeof(scalar) - 1, &output);
    if (output.stage != DVM_COMPILE_OK || output.artifact_size < 8 ||
        memcmp(output.artifact, "CWS\x09", 4) || output.debug || output.debug_size)
    {
        goto failed;
    }
    dvm_compile_dispose(&output);
    static const unsigned char document[] =
        "package { public class DefaultSprite extends flash.display.Sprite {} }";
    dvm_compile(3, DVM_COMPILER_TARGET_SWF9, 1, document, sizeof(document) - 1, &output);
    if (output.stage != DVM_COMPILE_OK || output.artifact_size < 8 ||
        memcmp(output.artifact, "CWS\x09", 4) || output.debug || output.debug_size)
    {
        goto failed;
    }
    dvm_compile_dispose(&output);
    static const unsigned char bad_abc[] = "trace(1);\nwhile ( ) { trace(2); }";
    dvm_compile_debug_swf(3, bad_abc, sizeof(bad_abc) - 1, &output);
    if (output.stage != DVM_COMPILE_SOURCE || output.line != 2 || !failed_cleanly(&output))
    {
        goto failed;
    }
    dvm_compile_dispose(&output);
    dvm_compile(2, DVM_COMPILER_TARGET_SWF9, 0, scalar, sizeof(scalar) - 1, &output);
    if (output.stage != DVM_COMPILE_INVALID || !failed_cleanly(&output))
    {
        goto failed;
    }
    dvm_compile_dispose(&output);
    for (cycle = 0; cycle < 8; ++cycle)
    {
        int target;
        dvm_compile(4, 1, 0, bad, sizeof(bad) - 1, &output);
        if (output.stage != DVM_COMPILE_SOURCE || !failed_cleanly(&output) || output.line != 1 || output.length != 7 ||
            output.offset < 0 || !output.kind)
        {
            goto failed;
        }
        dvm_compile_dispose(&output);
        dvm_compile(4, 3, 0, table, sizeof(table) - 1, &output);
        if (output.stage != DVM_COMPILE_BACKEND || !failed_cleanly(&output))
        {
            goto failed;
        }
        dvm_compile_dispose(&output);
        dvm_compile(4, 1, 0, source, DVM_COMPILER_MAX_SOURCE + 1, &output);
        if (output.stage != DVM_COMPILE_LIMIT || !failed_cleanly(&output))
        {
            goto failed;
        }
        dvm_compile_dispose(&output);
        dvm_compile(4, 1, 2, source, sizeof(source) - 1, &output);
        if (output.stage != DVM_COMPILE_INVALID || !failed_cleanly(&output))
        {
            goto failed;
        }
        dvm_compile_dispose(&output);
        for (target = 1; target <= 3; ++target)
        {
            dvm_compile(4, target, cycle % 2, source, sizeof(source) - 1, &output);
            if (output.stage != DVM_COMPILE_OK || !output.artifact_size || !output.debug_size || !output.artifact ||
                !output.debug || output.message[0] || output.kind || output.offset != -1 ||
                (target == 2 && memcmp(output.artifact, "FIR", 3)) ||
                (target == 3 && memcmp(output.artifact, "CWS", 3)))
            {
                goto failed;
            }
            dvm_compile_dispose(&output);
            dvm_compile_dispose(&output);
        }
    }
    if (!frame_actions())
    {
        fputs("FAIL compiler service frame actions\n", stderr);
        return 1;
    }
    puts("PASS compiler service C99: owned artifacts, clean failures, recovery and frame actions");
    return 0;
failed:
    fprintf(stderr, "FAIL compiler service stage %d: %s\n", output.stage, output.message);
    dvm_compile_dispose(&output);
    return 1;
}
