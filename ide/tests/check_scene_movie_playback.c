/* Copyright (c) 2026 bhgv
 * EN: Play the exported SWF in a standalone FlashVM owner and test its pixels and buttons.
 * RU: Проиграть экспортированный SWF отдельным владельцем FlashVM, проверить пиксели и кнопки.
 */
#include "flashvm/clip_actions.h"
#include "flashvm/execution_mode.h"
#include "flashvm/input.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WIDTH 1000        /* Exported stage width in pixels. */
#define HEIGHT 600        /* Exported stage height in pixels. */
#define LIMIT 4194304L    /* Movie export budget in bytes. */
#define CARD_CENTER_X 210 /* Center of the authored group, spanning x=70..350. */
#define CARD_CENTER_Y 165 /* Center of the authored group, spanning y=70..260. */


/* EN: Report the first failing scene invariant.
 * RU: Сообщить о первом нарушении проверяемого свойства сцены. */
static void check(int condition, const char *description)
{
    if (!condition)
    {
        fprintf(stderr, "exported SWF: %s\n", description);
        exit(EXIT_FAILURE);
    }
}


/* EN: Read a complete bounded movie; caller owns the returned allocation.
 * RU: Прочитать целый ролик с проверкой размера. Буфер принадлежит вызывающему. */
static unsigned char *read_movie(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    long length;
    unsigned char *bytes;
    check(file != NULL, "open exported movie");
    check(fseek(file, 0, SEEK_END) == 0, "seek to end");
    length = ftell(file);
    check(length > 0 && length <= LIMIT, "bounded movie size");
    check(fseek(file, 0, SEEK_SET) == 0, "rewind movie");
    bytes = (unsigned char *)malloc((size_t)length);
    check(bytes != NULL, "allocate movie bytes");
    check(fread(bytes, 1, (size_t)length, file) == (size_t)length, "read complete movie");
    check(fclose(file) == 0, "close movie");
    *size = (size_t)length;
    return bytes;
}


/* EN: Confirm the playhead is paused at the expected one-based frame.
 * RU: Проверить остановку на ожидаемом кадре с нумерацией от единицы. */
static void frame(FVM_Context *context, FVM_Object *root, unsigned number, unsigned total)
{
    FVM_MovieClipPlaybackInfo info;
    info.struct_size = sizeof(info);
    check(fvm_movieclip_get_playback_info(context, root, &info) == FVM_OK, "read playhead");
    check(info.frame == number && info.total_frames == total && !info.playing, "paused movie frame");
}


/* EN: Check the named group's registration point and render its bitmap and
 * curve at the displacement x/y from the first exposure.
 * RU: Проверить точку регистрации именованной группы и отрисовать её растр
 * и кривую со сдвигом x/y относительно первого кадра. */
static void artwork(FVM_Context *context, FVM_Object *root, unsigned x, unsigned y)
{
    FVM_Value card;
    FVM_Affine matrix;
    FVM_RasterSurface surface;
    const unsigned char *pixel;
    check(fvm_object_get(context, root, "card", &card) == FVM_OK && card.type == FVM_VALUE_OBJECT,
        "named card MovieClip");
    check(fvm_movieclip_get_matrix(context, card.object, &matrix) == FVM_OK, "read card matrix");
    check(matrix.x0 == CARD_CENTER_X + x && matrix.y0 == CARD_CENTER_Y + y,
        "interpolated card registration point");
    surface.pixels = (unsigned char *)calloc(WIDTH * HEIGHT, 4);
    check(surface.pixels != NULL, "allocate raster");
    surface.width = WIDTH;
    surface.height = HEIGHT;
    surface.stride = WIDTH * 4;
    check(fvm_movieclip_render(context, root, &surface) == FVM_OK, "render actual exported artwork");
    pixel = surface.pixels + ((95 + y) * WIDTH + 95 + x) * 4;
    check(pixel[0] == 0x0d && pixel[1] == 0x92 && pixel[2] == 0xda && pixel[3] == 0xff,
        "embedded bitmap pixels");
    pixel = surface.pixels + ((185 + y) * WIDTH + 205 + x) * 4;
    check(pixel[0] == 0xe0 && pixel[1] == 0x44 && pixel[2] == 0x44 && pixel[3] == 0xff,
        "exported cubic contour pixels");
    free(surface.pixels);
}


/* EN: Send the same world-pixel mouse event an embedding host delivers.
 * RU: Передать событие мыши в мировых пикселях как у встраивающего приложения. */
static void pointer(FVM_Context *context, FVM_Object *root, int x, int y, unsigned long event)
{
    check(fvm_input_set_pointer(context, x, y) == FVM_OK, "move pointer");
    check(fvm_movieclip_dispatch_input(context, root, event) == FVM_OK, "dispatch host pointer event");
}


/* EN: Seek through the ordinary MovieClip method and enter its paused frame.
 * RU: Перейти штатным методом MovieClip и войти в остановленный кадр. */
static void seek(FVM_Context *context, FVM_Object *root, unsigned target)
{
    FVM_Value number, unused;
    fvm_value_number(&number, target);
    check(fvm_object_call(context, root, "gotoAndStop", 1, &number, &unused) == FVM_OK, "seek film");
    check(fvm_movieclip_advance(context, root, 1) == FVM_OK, "enter sought frame");
}


/* EN: Confirm script output on a named clip, the root and the actual raster.
 * RU: Проверить результат кода на именованном клипе, корне и растровом кадре. */
static void scripted_pose(FVM_Context *context, FVM_Object *root, const char *phase, unsigned x)
{
    FVM_Value value, hero;
    FVM_Affine matrix;
    FVM_RasterSurface surface;
    const unsigned char *pixel;
    check(fvm_object_get(context, root, "phase", &value) == FVM_OK &&
        value.type == FVM_VALUE_STRING && strcmp(value.string, phase) == 0, "frame script executed");
    check(fvm_object_get(context, root, "hero.card", &hero) == FVM_OK && hero.type == FVM_VALUE_OBJECT,
        "script resolved an exact authored instance name");
    check(fvm_movieclip_get_matrix(context, hero.object, &matrix) == FVM_OK && matrix.x0 == x,
        "frame code moved the named instance");
    surface.pixels = (unsigned char *)calloc(WIDTH * HEIGHT, 4);
    check(surface.pixels != NULL, "allocate scripted raster");
    surface.width = WIDTH;
    surface.height = HEIGHT;
    surface.stride = WIDTH * 4;
    check(fvm_movieclip_render(context, root, &surface) == FVM_OK, "render scripted movie");
    pixel = surface.pixels + (125 * WIDTH + x) * 4;
    check(pixel[0] == 0xe0 && pixel[1] == 0x44 && pixel[2] == 0x44 && pixel[3] == 0xff,
        "scripted position reached the raster");
    free(surface.pixels);
}


/* EN: Enter the second authored frame and invoke its live ActionScript handler.
 * RU: Войти во второй кадр с кодом и вызвать его обработчик ActionScript. */
static void scripted_movie(FVM_Context *context, FVM_Object *root)
{
    FVM_Value label, unused;
    frame(context, root, 1, 6);
    scripted_pose(context, root, "first", 30);
    pointer(context, root, 30, 135, FVM_CLIP_EVENT_MOUSE_MOVE);
    pointer(context, root, 30, 135, FVM_CLIP_EVENT_MOUSE_DOWN);
    pointer(context, root, 30, 135, FVM_CLIP_EVENT_MOUSE_UP);
    check(fvm_movieclip_advance(context, root, 1) == FVM_OK, "enter frame requested by initial click");
    frame(context, root, 4, 6);
    scripted_pose(context, root, "last", 150);
    pointer(context, root, 215, 135, FVM_CLIP_EVENT_MOUSE_MOVE);
    pointer(context, root, 215, 135, FVM_CLIP_EVENT_MOUSE_DOWN);
    pointer(context, root, 215, 135, FVM_CLIP_EVENT_MOUSE_UP);
    check(fvm_movieclip_advance(context, root, 1) == FVM_OK, "ignore a click outside the named clip");
    frame(context, root, 4, 6);
    pointer(context, root, 150, 135, FVM_CLIP_EVENT_MOUSE_MOVE);
    pointer(context, root, 150, 135, FVM_CLIP_EVENT_MOUSE_DOWN);
    pointer(context, root, 150, 135, FVM_CLIP_EVENT_MOUSE_UP);
    check(fvm_movieclip_advance(context, root, 1) == FVM_OK, "enter frame requested by ActionScript");
    frame(context, root, 1, 6);
    scripted_pose(context, root, "first", 30);
    fvm_value_string(&label, "end");
    check(fvm_object_call(context, root, "gotoAndStop", 1, &label, &unused) == FVM_OK,
        "resolve a label on a held frame");
    check(fvm_movieclip_advance(context, root, 1) == FVM_OK, "enter labelled hold");
    frame(context, root, 6, 6);
    puts("PASS independent SWF: labelled jumps, frame actions, named clip and raster change");
}


/* EN: Confirm a sprite's frame code ran on this instance and moved its named child.
 * RU: Проверить запуск кода на этом экземпляре и перемещение его именованного потомка. */
static void clip_pose(FVM_Context *context, FVM_Object *clip, const char *name)
{
    FVM_Value proof, child;
    FVM_Affine matrix;
    check(fvm_object_get(context, clip, "proof", &proof) == FVM_OK &&
        proof.type == FVM_VALUE_STRING && strcmp(proof.string, name) == 0, "MovieClip code received its own this");
    check(fvm_movieclip_get_matrix(context, clip, &matrix) == FVM_OK && matrix.x0 == 145,
        "MovieClip code assigned its own _x");
    check(fvm_object_get(context, clip, "left", &child) == FVM_OK && child.type == FVM_VALUE_OBJECT,
        "MovieClip code has a named child");
    check(fvm_movieclip_get_matrix(context, child.object, &matrix) == FVM_OK && matrix.x0 == 9,
        "MovieClip code moved its named child");
}


/* EN: Test placed copies and standard attachMovie linkage in the exported movie.
 * RU: Проверить размещённые копии и стандартную загрузку attachMovie в экспорте. */
static void linked_clips(FVM_Context *context, FVM_Object *root)
{
    FVM_Value clip, args[3];
    check(fvm_object_get(context, root, "bundle", &clip) == FVM_OK && clip.type == FVM_VALUE_OBJECT,
        "first placed instance");
    clip_pose(context, clip.object, "bundle");
    check(fvm_object_get(context, root, "second", &clip) == FVM_OK && clip.type == FVM_VALUE_OBJECT,
        "second placed instance");
    clip_pose(context, clip.object, "second");
    fvm_value_string(&args[0], "MovieClip1");
    fvm_value_string(&args[1], "loaded");
    fvm_value_number(&args[2], 301);
    check(fvm_object_call(context, root, "attachMovie", 3, args, &clip) == FVM_OK &&
        clip.type == FVM_VALUE_UNDEFINED, "the old linkage ID was replaced");
    fvm_value_string(&args[0], "LinkedPair");
    check(fvm_object_call(context, root, "attachMovie", 3, args, &clip) == FVM_OK &&
        clip.type == FVM_VALUE_OBJECT, "attachMovie resolves the authored linkage ID");
    check(fvm_movieclip_advance(context, root, 1) == FVM_OK, "play the dynamically placed clip");
    clip_pose(context, clip.object, "loaded");
    puts("PASS independent SWF: MovieClip this, named children, and attachMovie linkage");
}


/* EN: Verify independent sprite keys, named objects and a preserved stage button.
 * RU: Проверить отдельные ключи спрайта, именованные фигуры и сохранённую кнопку сцены. */
static void nested_timeline(FVM_Context *context, FVM_Object *root)
{
    FVM_Value bundle, first, phase, marker, nested, label, unused;
    FVM_Affine matrix;
    frame(context, root, 1, 5);
    check(fvm_object_get(context, root, "bundle", &bundle) == FVM_OK && bundle.type == FVM_VALUE_OBJECT,
        "placed MovieClip with an independent timeline");
    check(fvm_movieclip_advance(context, root, 4) == FVM_OK, "play the child while its stage is paused");
    frame(context, root, 1, 5);
    frame(context, bundle.object, 3, 3);
    check(fvm_object_get(context, bundle.object, "first", &first) == FVM_OK &&
        first.type == FVM_VALUE_STRING && strcmp(first.string, "bundle") == 0, "Code applied on close");
    check(fvm_object_get(context, bundle.object, "phase", &phase) == FVM_OK &&
        phase.type == FVM_VALUE_STRING && strcmp(phase.string, "third") == 0, "third sprite frame executed");
    check(fvm_object_get(context, bundle.object, "mark", &marker) == FVM_OK && marker.type == FVM_VALUE_OBJECT,
        "the second layer's third key is placed");
    check(fvm_movieclip_get_matrix(context, marker.object, &matrix) == FVM_OK && matrix.x0 == 21,
        "the sprite script moved its own artwork");
    check(fvm_object_get(context, bundle.object, "inside", &nested) == FVM_OK && nested.type == FVM_VALUE_OBJECT,
        "the nested conversion produced a named MovieClip");
    seek(context, bundle.object, 1);
    check(fvm_object_get(context, bundle.object, "mark", &marker) == FVM_OK && marker.type == FVM_VALUE_UNDEFINED,
        "a prior blank exposure hides the third key");
    fvm_value_string(&label, "arrival");
    check(fvm_object_call(context, bundle.object, "gotoAndStop", 1, &label, &unused) == FVM_OK,
        "the label resolves on this MovieClip");
    check(fvm_movieclip_advance(context, root, 1) == FVM_OK, "enter the child label");
    frame(context, bundle.object, 3, 3);
    seek(context, bundle.object, 1);
    pointer(context, root, 275, 175, FVM_CLIP_EVENT_MOUSE_MOVE);
    pointer(context, root, 275, 175, FVM_CLIP_EVENT_MOUSE_DOWN);
    pointer(context, root, 275, 175, FVM_CLIP_EVENT_MOUSE_UP);
    check(fvm_movieclip_advance(context, root, 1) == FVM_OK, "follow the nested button to its enclosing timeline");
    frame(context, bundle.object, 3, 3);
    frame(context, root, 1, 5);
    pointer(context, root, 145, 145, FVM_CLIP_EVENT_MOUSE_MOVE);
    pointer(context, root, 145, 145, FVM_CLIP_EVENT_MOUSE_DOWN);
    pointer(context, root, 145, 145, FVM_CLIP_EVENT_MOUSE_UP);
    check(fvm_movieclip_advance(context, root, 1) == FVM_OK, "follow the preserved button action");
    frame(context, root, 5, 5);
    puts("PASS independent SWF: nested timeline, frame source, label, and grouped stage button");
}


/* EN: Render an independently exported vector sprite at three exact child keys.
 * RU: Отрисовать экспортированный векторный спрайт на трёх точных ключах. */
static void nested_vector(FVM_Context *context, FVM_Object *root)
{
    FVM_Value holder, child, label, unused;
    FVM_RasterSurface surface;
    const unsigned char expected[][3] = {{0xe0, 0x44, 0x44}, {0x22, 0x99, 0x55}};
    check(fvm_object_get(context, root, "main", &holder) == FVM_OK && holder.type == FVM_VALUE_OBJECT,
          "exported enclosing clip has a name");
    check(fvm_object_get(context, holder.object, "child", &child) == FVM_OK && child.type == FVM_VALUE_OBJECT,
          "exported enclosing clip owns an independent child");
    fvm_value_string(&label, "Green");
    check(fvm_object_call(context, root, "gotoAndStop", 1, &label, &unused) == FVM_OK,
          "root label is resolvable in the exported movie");
    check(fvm_movieclip_advance(context, root, 1) == FVM_OK, "enter the root label");
    frame(context, root, 2, 4);
    surface.pixels = (unsigned char *)malloc(WIDTH * HEIGHT * 4);
    check(surface.pixels != NULL, "allocate raster for the nested export");
    surface.width = WIDTH;
    surface.height = HEIGHT;
    surface.stride = WIDTH * 4;
    for (unsigned index = 0; index < 3; ++index)
    {
        seek(context, child.object, index + 1);
        frame(context, child.object, index + 1, 3);
        memset(surface.pixels, 0, WIDTH * HEIGHT * 4);
        check(fvm_movieclip_render(context, root, &surface) == FVM_OK, "render the nested export");
        const unsigned char *pixel = surface.pixels + (200 * WIDTH + 500) * 4;
        if (index < 2)
        {
            check(memcmp(pixel, expected[index], 3) == 0, "nested export preserved the vector fill and transform");
        }
        else
        {
            check(memcmp(pixel, expected[0], 3) != 0 && memcmp(pixel, expected[1], 3) != 0,
                  "nested export removed the previous vector on a blank key");
        }
    }
    free(surface.pixels);
    puts("PASS independent SWF: named nested clips, root frame label and exact rendered vector colors");
}


/* EN: Render both kinds of interpolation from the independently linked SWF.
 * RU: Отрисовать оба вида интерполяции из отдельно собранного SWF. */
static void tween_vector(FVM_Context *context, FVM_Object *root)
{
    FVM_RasterSurface surface;
    const unsigned char red[] = {0xe0, 0x44, 0x44};
    const unsigned char green[] = {0x22, 0x99, 0x55};
    surface.pixels = (unsigned char *)malloc(WIDTH * HEIGHT * 4);
    check(surface.pixels != NULL, "allocate tween raster");
    surface.width = WIDTH;
    surface.height = HEIGHT;
    surface.stride = WIDTH * 4;
    for (unsigned index = 0; index < 3; ++index)
    {
        seek(context, root, index + 1);
        frame(context, root, index + 1, 3);
        memset(surface.pixels, 0, WIDTH * HEIGHT * 4);
        check(fvm_movieclip_render(context, root, &surface) == FVM_OK, "render exported tween");
        const unsigned int x = 245 + 260 * index;
        check(memcmp(surface.pixels + (205 * WIDTH + x) * 4, red, 3) == 0,
              "exported shape tween reached its interpolated coordinates");
        check(memcmp(surface.pixels + (410 * WIDTH + x) * 4, green, 3) == 0,
              "exported motion tween reached its interpolated coordinates");
    }
    free(surface.pixels);
    puts("PASS independent SWF: rendered both exported tween midpoints");
}


/* EN: Render the exported mixed group and verify the bitmap and vector leaves.
 * RU: Отрисовать экспортированную смешанную группу и проверить растр и контур. */
static void mixed_vector(FVM_Context *context, FVM_Object *root)
{
    FVM_Value group;
    FVM_RasterSurface surface;
    const unsigned char ink[] = {0x0d, 0x92, 0xda};
    const unsigned char red[] = {0xe0, 0x44, 0x44};
    check(fvm_object_get(context, root, "card", &group) == FVM_OK && group.type == FVM_VALUE_OBJECT,
          "mixed artwork remained a named MovieClip");
    surface.pixels = (unsigned char *)malloc(WIDTH * HEIGHT * 4);
    check(surface.pixels != NULL, "allocate raster for mixed artwork");
    surface.width = WIDTH;
    surface.height = HEIGHT;
    surface.stride = WIDTH * 4;
    memset(surface.pixels, 0, WIDTH * HEIGHT * 4);
    check(fvm_movieclip_render(context, root, &surface) == FVM_OK, "render exported mixed artwork");
    check(memcmp(surface.pixels + (190 * WIDTH + 200) * 4, ink, 3) == 0,
          "exported group rendered its registered bitmap");
    check(memcmp(surface.pixels + (190 * WIDTH + 390) * 4, red, 3) == 0,
          "exported group rendered its registered vector");
    free(surface.pixels);
    puts("PASS independent SWF: named mixed group and registered bitmap and vector pixels");
}


/* EN: Check compiled root and child frame actions and the actual button jump.
 * RU: Проверить код кадров корня и клипа и реальный переход по кнопке. */
static void scripted_vector(FVM_Context *context, FVM_Object *root)
{
    FVM_Value holder, child, phase;
    frame(context, root, 1, 4);
    check(fvm_object_get(context, root, "phase", &phase) == FVM_OK && phase.type == FVM_VALUE_STRING &&
          strcmp(phase.string, "first") == 0, "root script executed on the initial frame");
    check(fvm_object_get(context, root, "main", &holder) == FVM_OK && holder.type == FVM_VALUE_OBJECT &&
          fvm_object_get(context, holder.object, "child", &child) == FVM_OK && child.type == FVM_VALUE_OBJECT,
          "frame code fixture retained both named nested clips");
    seek(context, child.object, 2);
    check(fvm_object_get(context, child.object, "phase", &phase) == FVM_OK && phase.type == FVM_VALUE_STRING &&
          strcmp(phase.string, "pulse") == 0, "child script executed in its own scope");
    pointer(context, root, 170, 229, FVM_CLIP_EVENT_MOUSE_MOVE);
    pointer(context, root, 170, 229, FVM_CLIP_EVENT_MOUSE_DOWN);
    pointer(context, root, 170, 229, FVM_CLIP_EVENT_MOUSE_UP);
    check(fvm_movieclip_advance(context, root, 1) == FVM_OK, "enter frame requested by exported button");
    frame(context, root, 2, 4);
    check(fvm_object_get(context, root, "phase", &phase) == FVM_OK && phase.type == FVM_VALUE_STRING &&
          strcmp(phase.string, "arrived") == 0, "root destination script executed");
    puts("PASS independent SWF: root and child frame code and linked button playback");
}


/* EN: Count AS1 output from the child and from the variant superseded by AS2.
 * RU: Сосчитать вывод AS1 клипа и варианта, замещённого кодом AS2. */
static FVM_Result count_variant_trace(FVM_Context *context, FVM_Object *receiver, unsigned int argc,
    const FVM_Value *argv, FVM_Value *result, void *userdata)
{
    unsigned int *traces = (unsigned int *)userdata;
    (void)context;
    (void)receiver;
    fvm_value_undefined(result);
    if (argc == 1 && argv[0].type == FVM_VALUE_STRING)
    {
        if (strcmp(argv[0].string, "101") == 0)
        {
            traces[0]++;
        }
        if (strcmp(argv[0].string, "202") == 0)
        {
            traces[1]++;
        }
    }
    return FVM_OK;
}


/* EN: Verify a real independent SWF with the selected AVM1 dispatch policy.
 * RU: Проверить самостоятельный SWF с выбранной политикой выполнения AVM1. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_Context *context = NULL;
    FVM_Object *root = NULL;
    FVM_Value button;
    FVM_ExecutionMode mode;
    unsigned char *bytes;
    size_t size;
    unsigned int traces[2] = {0, 0};
    check(argc == 3 || (argc == 4 && (!strcmp(argv[3], "actions") || !strcmp(argv[3], "clips") ||
        !strcmp(argv[3], "timeline") || !strcmp(argv[3], "nested-vector") || !strcmp(argv[3], "tween-vector") ||
        !strcmp(argv[3], "mixed-vector") || !strcmp(argv[3], "scripted-vector"))),
        "usage: check_scene_movie_playback movie.swf --no-jit|--jit [actions|clips|timeline|nested-vector|tween-vector|mixed-vector|scripted-vector]");
    mode = strcmp(argv[2], "--jit") == 0 ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER;
    bytes = read_movie(argv[1], &size);
    check(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK, "runtime");
    check(fvm_context_create(runtime, &context) == FVM_OK, "context");
    check(fvm_standard_install(context) == FVM_OK, "standard objects");
    check(fvm_avm1_set_trace_rooted(context, count_variant_trace, traces, NULL) == FVM_OK, "trace observer");
    check(fvm_execution_set_mode(context, mode, 0) == FVM_OK, "execution mode");
    check(fvm_load_memory(context, bytes, size) == FVM_OK, "load an independent SWF");
    free(bytes);
    check(fvm_swf_root(context, &root) == FVM_OK && root != NULL, "import SWF root");
    check(fvm_movieclip_advance(context, root, 2) == FVM_OK, "play the initial frames");
    if (argc == 4)
    {
        if (strcmp(argv[3], "clips") == 0)
        {
            linked_clips(context, root);
        }
        else if (strcmp(argv[3], "timeline") == 0)
        {
            nested_timeline(context, root);
        }
        else if (strcmp(argv[3], "nested-vector") == 0)
        {
            nested_vector(context, root);
        }
        else if (strcmp(argv[3], "tween-vector") == 0)
        {
            tween_vector(context, root);
        }
        else if (strcmp(argv[3], "mixed-vector") == 0)
        {
            mixed_vector(context, root);
        }
        else if (strcmp(argv[3], "scripted-vector") == 0)
        {
            scripted_vector(context, root);
            check(traces[0] != 0 && traces[1] == 0, "execute AS1 initial script only where AS2 is absent");
        }
        else
        {
            scripted_movie(context, root);
        }
        fvm_context_destroy(context);
        fvm_runtime_destroy(runtime);
        return EXIT_SUCCESS;
    }
    frame(context, root, 1, 5);
    check(fvm_object_get(context, root, "jump", &button) == FVM_OK && button.type == FVM_VALUE_OBJECT,
        "named button instance");
    artwork(context, root, 0, 0);
    seek(context, root, 3);
    frame(context, root, 3, 5);
    artwork(context, root, 90, 45);
    seek(context, root, 1);
    pointer(context, root, 450, 110, FVM_CLIP_EVENT_MOUSE_MOVE);
    pointer(context, root, 450, 110, FVM_CLIP_EVENT_MOUSE_DOWN);
    pointer(context, root, 610, 30, FVM_CLIP_EVENT_MOUSE_MOVE);
    pointer(context, root, 610, 30, FVM_CLIP_EVENT_MOUSE_UP);
    frame(context, root, 1, 5);
    pointer(context, root, 450, 110, FVM_CLIP_EVENT_MOUSE_MOVE);
    pointer(context, root, 450, 110, FVM_CLIP_EVENT_MOUSE_DOWN);
    pointer(context, root, 450, 110, FVM_CLIP_EVENT_MOUSE_UP);
    check(fvm_movieclip_advance(context, root, 1) == FVM_OK, "apply the button's target frame");
    frame(context, root, 5, 5);
    artwork(context, root, 180, 90);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    puts("PASS independent SWF: named mixed artwork, tween pixels, frame stop and button release");
    return EXIT_SUCCESS;
}
