/* Copyright (c) 2026 bhgv
 * EN: Register copied cursor frames and query them independently of a window.
 * RU: Зарегистрировать копии кадров курсора и проверить их без окна.
 */
#include "flashvm/cursor_image.h"
#include "flashvm/gc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "cursor image line %d: %s\n", __LINE__, #condition); \
    return EXIT_FAILURE; } } while (0)


/* EN: Two 2x2 frames, owned by the caller until registration returns.
 * RU: Два кадра 2x2, которыми вызывающий владеет до возврата регистрации. */
static void image_init(FVM_CursorImage *image, unsigned char *pixels, size_t count)
{
    size_t i;
    for (i = 0; i < count; ++i)
    {
        pixels[i] = (unsigned char)(i + 1U);
    }
    image->struct_size = sizeof(*image);
    image->width = image->height = 2;
    image->frame_count = 2;
    image->hotspot_x = image->hotspot_y = 1;
    image->frame_rate = 12.5;
    image->rgba = pixels;
    image->rgba_size = count;
}


/* EN: Verify retained pixel budget and bounded named entries independently.
 * RU: Независимо проверить бюджет удерживаемых пикселей и число имён. */
static int limits(void)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_CursorImage image;
    unsigned char *pixels;
    unsigned int i;
    char name[16];
    const size_t size = (size_t)FVM_CURSOR_IMAGE_MAX_EXTENT * FVM_CURSOR_IMAGE_MAX_EXTENT *
        4U * FVM_CURSOR_IMAGE_MAX_FRAMES;

    CHECK(fvm_config_init(&config) == FVM_OK);
    config.memory_limit_bytes = (unsigned long)(size * 4U);
    CHECK(fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    pixels = (unsigned char *)malloc(size);
    CHECK(pixels);
    image_init(&image, pixels, size);
    image.width = image.height = FVM_CURSOR_IMAGE_MAX_EXTENT;
    image.frame_count = FVM_CURSOR_IMAGE_MAX_FRAMES;
    for (i = 0; i < 4U; ++i)
    {
        sprintf(name, "big%u", i);
        CHECK(fvm_input_register_cursor(context, name, strlen(name), &image) == FVM_OK);
    }
    CHECK(fvm_input_register_cursor(context, "overflow", 8, &image) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_input_register_cursor(context, "big0", 4, &image) == FVM_OK);
    CHECK(fvm_input_unregister_cursor(context, "big0", 4) == FVM_OK);
    CHECK(fvm_input_register_cursor(context, "overflow", 8, &image) == FVM_OK);
    fvm_context_destroy(context);

    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    image_init(&image, pixels, 32);
    for (i = 0; i < FVM_CURSOR_IMAGE_MAX_NAMES; ++i)
    {
        sprintf(name, "small%u", i);
        CHECK(fvm_input_register_cursor(context, name, strlen(name), &image) == FVM_OK);
    }
    CHECK(fvm_input_register_cursor(context, "overflow", 8, &image) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_input_unregister_cursor(context, "small0", 6) == FVM_OK);
    CHECK(fvm_input_register_cursor(context, "overflow", 8, &image) == FVM_OK);
    free(pixels);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}


/* EN: Reproduce name decoding, exact snapshot copies, rollback and context isolation.
 * RU: Проверить имена, точные копии снимков, откат и изоляцию контекстов. */
int main(void)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *first = 0, *second = 0;
    FVM_CursorImage image;
    FVM_CursorImageInfo info;
    FVM_CursorState state;
    unsigned char pixels[32], frame[16];
    const char name[] = {'d', 'e', 'm', 'o', 0, 'x'};
    const char scalar_name[] = "\xf0\x9f\x98\x80";
    const char surrogate_name[] = "\xed\xa0\xbd\xed\xb8\x80";
    char copied[FVM_CURSOR_IMAGE_NAME_BYTES + 1U];
    size_t count, i;
    unsigned long revision;
    int native;

    CHECK(fvm_config_init(&config) == FVM_OK);
    CHECK(fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime, &first) == FVM_OK);
    CHECK(fvm_context_create(runtime, &second) == FVM_OK);
    CHECK(fvm_input_get_cursor_native(first, &native) == FVM_OK && native == 0);
    CHECK(fvm_input_set_cursor_native(first, 1) == FVM_OK);
    CHECK(fvm_input_set_cursor_native(first, 2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_input_get_cursor_native(first, &native) == FVM_OK && native == 1);
    CHECK(fvm_input_get_cursor_native(second, &native) == FVM_OK && native == 0);

    image_init(&image, pixels, sizeof(pixels));
    CHECK(fvm_input_register_cursor(first, "arrow", 5, &image) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_input_register_cursor(first, name, sizeof(name), &image) == FVM_OK);
    CHECK(fvm_input_select_cursor(second, name, sizeof(name)) == FVM_NOT_FOUND);
    CHECK(fvm_input_select_cursor(first, name, sizeof(name)) == FVM_OK);
    memset(pixels, 0, sizeof(pixels));
    info.struct_size = sizeof(info);
    CHECK(fvm_input_get_cursor_image(first, &info) == FVM_OK);
    CHECK(info.width == 2 && info.height == 2 && info.frame_count == 2 &&
          info.hotspot_x == 1 && info.hotspot_y == 1 && info.frame_rate == 12.5 &&
          info.frame_bytes == sizeof(frame) && info.revision != 0);
    revision = info.revision;
    CHECK(fvm_input_get_cursor_image(second, &info) == FVM_NOT_FOUND && info.revision == revision);
    CHECK(fvm_input_copy_cursor_frame(first, revision, 1, frame, sizeof(frame)) == FVM_OK);
    for (i = 0; i < sizeof(frame); ++i)
    {
        CHECK(frame[i] == (unsigned char)(17U + i));
    }
    CHECK(fvm_gc_collect(first, 0) == FVM_OK);
    CHECK(fvm_input_get_cursor_name(first, 0, 0, &count) == FVM_OK && count == sizeof(name));
    memset(copied, 0x7f, sizeof(copied));
    count = 111;
    CHECK(fvm_input_get_cursor_name(first, copied, sizeof(name), &count) == FVM_INVALID_ARGUMENT &&
          count == 111 && copied[0] == 0x7f);
    CHECK(fvm_input_get_cursor_name(first, copied, sizeof(copied), &count) == FVM_OK &&
          count == sizeof(name) && !memcmp(copied, name, count) && copied[count] == 0);
    memset(frame, 0x33, sizeof(frame));
    CHECK(fvm_input_copy_cursor_frame(first, revision, 2, frame, sizeof(frame)) == FVM_INVALID_ARGUMENT &&
          frame[0] == 0x33);
    CHECK(fvm_input_copy_cursor_frame(first, revision, 0, frame, sizeof(frame)-1U) == FVM_INVALID_ARGUMENT &&
          frame[0] == 0x33);

    /* EN: A malformed replacement cannot change the image or revision.
     * RU: Некорректная замена не меняет изображение или revision. */
    image.hotspot_x = image.width;
    CHECK(fvm_input_register_cursor(first, name, sizeof(name), &image) == FVM_INVALID_ARGUMENT);
    image.hotspot_x = 1;
    image.rgba_size--;
    CHECK(fvm_input_register_cursor(first, name, sizeof(name), &image) == FVM_INVALID_ARGUMENT);
    image.rgba_size++;
    CHECK(fvm_input_get_cursor_image(first, &info) == FVM_OK && info.revision == revision);
    CHECK(fvm_input_register_cursor(first, name, sizeof(name), &image) == FVM_OK);
    CHECK(fvm_input_get_cursor_image(first, &info) == FVM_OK && info.revision > revision);
    CHECK(fvm_input_copy_cursor_frame(first, revision, 0, frame, sizeof(frame)) == FVM_NOT_FOUND &&
          frame[0] == 0x33);
    CHECK(fvm_input_copy_cursor_frame(first, info.revision, 0, frame, sizeof(frame)) == FVM_OK && frame[0] == 0);

    /* EN: A UTF-8 scalar and its WTF-8 surrogate pair denote one AS3 string.
     * RU: UTF-8 скаляр и его пара суррогатов WTF-8 обозначают одну строку AS3. */
    CHECK(fvm_input_register_cursor(first, scalar_name, sizeof(scalar_name)-1U, &image) == FVM_OK);
    CHECK(fvm_input_select_cursor(first, surrogate_name, sizeof(surrogate_name)-1U) == FVM_OK);
    CHECK(fvm_input_get_cursor_name(first, copied, sizeof(copied), &count) == FVM_OK &&
          count == sizeof(scalar_name)-1U && !memcmp(copied, scalar_name, count));
    CHECK(fvm_input_unregister_cursor(first, surrogate_name, sizeof(surrogate_name)-1U) == FVM_OK);
    state.struct_size = sizeof(state);
    CHECK(fvm_input_get_cursor_state(first, &state) == FVM_OK &&
          state.kind == FVM_CURSOR_AUTO && state.visible == 1 && state.persistent == 0);
    CHECK(fvm_input_get_cursor_image(first, &info) == FVM_NOT_FOUND);
    CHECK(fvm_input_select_cursor(first, name, sizeof(name)) == FVM_OK);
    CHECK(fvm_input_set_cursor_kind(first, FVM_CURSOR_HAND) == FVM_OK);
    CHECK(fvm_input_get_cursor_name(first, copied, sizeof(copied), &count) == FVM_OK &&
          count == 4 && !strcmp(copied, "hand"));
    CHECK(fvm_input_get_cursor_image(first, &info) == FVM_NOT_FOUND);
    CHECK(fvm_input_unregister_cursor(first, name, sizeof(name)) == FVM_OK);
    CHECK(fvm_input_unregister_cursor(first, name, sizeof(name)) == FVM_NOT_FOUND);
    fvm_context_destroy(second);
    fvm_context_destroy(first);
    fvm_runtime_destroy(runtime);
    CHECK(limits() == EXIT_SUCCESS);
    puts("PASS copied cursor frames, Unicode names, revisions, rollback, GC, budgets and independent contexts");
    return EXIT_SUCCESS;
}
