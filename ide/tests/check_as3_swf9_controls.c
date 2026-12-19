/* Copyright (c) 2026 bhgv
 * EN: Load the exported movie independently and verify actual AVM2 frame control.
 * RU: Независимо загрузить экспорт и проверить управление кадрами в AVM2.
 */
#include "flashvm/execution_mode.h"
#include "flashvm/mouse.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(int ok, const char *description)
{
    if (!ok)
    {
        fprintf(stderr, "SWF 9 timeline: %s\n", description);
        exit(EXIT_FAILURE);
    }
}

static FVM_Object *named(FVM_Context *context, FVM_Object *parent, const char *name)
{
    FVM_Value child;
    check(fvm_object_get(context, parent, name, &child) == FVM_OK && child.type == FVM_VALUE_OBJECT, name);
    return child.object;
}

static void stopped(FVM_Context *context, FVM_Object *movie, unsigned frame, unsigned length)
{
    FVM_MovieClipPlaybackInfo info;
    info.struct_size = sizeof(info);
    check(fvm_movieclip_get_playback_info(context, movie, &info) == FVM_OK, "read the playhead");
    if (info.frame != frame || info.total_frames != length || info.playing)
    {
        fprintf(stderr, "expected %u/%u stopped, received %lu/%lu playing %d\n", frame, length,
            (unsigned long)info.frame, (unsigned long)info.total_frames, (int)info.playing);
        exit(EXIT_FAILURE);
    }
}

static void click_frame_button(FVM_Context *context, FVM_Object *root, double x, double y)
{
    check(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, x, y) == FVM_OK, "press frame button");
    check(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, x, y) == FVM_OK, "release frame button");
    check(fvm_movieclip_advance(context, root, 6) == FVM_OK, "advance after the frame button");
}

int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_Context *context = NULL;
    FVM_Object *root = NULL;
    FVM_Object *inner;
    FVM_Affine matrix;
    unsigned char *bytes;
    FILE *movie;
    long length;
    FVM_ExecutionMode mode;
    check(argc == 3, "usage: check_as3_swf9_controls file.swf --no-jit|--jit");
    mode = strcmp(argv[2], "--jit") == 0 ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER;
    movie = fopen(argv[1], "rb");
    check(movie != NULL && fseek(movie, 0, SEEK_END) == 0, "open export");
    length = ftell(movie);
    check(length >= 8 && length < 4194304 && fseek(movie, 0, SEEK_SET) == 0, "read bounded export");
    bytes = (unsigned char *)malloc((size_t)length);
    check(bytes != NULL && fread(bytes, 1, (size_t)length, movie) == (size_t)length, "read complete export");
    check(fclose(movie) == 0 && bytes[3] == 9, "open a SWF 9");

    check(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK, "runtime");
    check(fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK, "context");
    check(fvm_execution_set_mode(context, mode, 0) == FVM_OK, "execution mode");
    check(fvm_load_memory(context, bytes, (size_t)length) == FVM_OK, "load independent SWF 9");
    free(bytes);
    check(fvm_swf_root(context, &root) == FVM_OK && root != NULL, "import the root timeline");
    check(fvm_movieclip_advance(context, root, 16) == FVM_OK, "tick past the first exposed durations");
    stopped(context, root, 1, 4);
    inner = named(context, named(context, root, "main"), "child");
    stopped(context, inner, 1, 3);
    check(fvm_movieclip_get_matrix(context, inner, &matrix) == FVM_OK && matrix.x0 == 15.0,
          "execute AS3 on the stopped first frame");

    click_frame_button(context, root, 455, 200);
    stopped(context, inner, 2, 3);
    stopped(context, root, 1, 4);
    click_frame_button(context, root, 160, 230);
    stopped(context, root, 2, 4);
    click_frame_button(context, root, 755, 200);
    stopped(context, root, 3, 4);
    puts("PASS independent SWF 9: root and nested stops, AS3 source, local and root-scoped buttons");

    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}
