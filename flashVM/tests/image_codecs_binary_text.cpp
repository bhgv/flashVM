/* Copyright (c) 2026 bhgv
 * [GC:] EN: Generate a PNG from original pixels and call the existing image
 * extension from an interpreted and native AVM1 function, then collect.
 * RU: Сгенерировать PNG из исходных пикселей, вызвать прежнее расширение
 * изображений из интерпретируемой и нативной функции AVM1, затем выполнить GC.
 */
#include "flashvm/binary_text.h"
#include "flashvm/avm1.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/function.h"
#include "flashvm/jit.h"
#include "flashvm/standard.h"
#include "png.h"
#include <cstdio>
#include <cstring>
#include <vector>

#define CHECK(condition) do { if (!(condition)) { std::fprintf(stderr, "image binary text:%d: %s\n", __LINE__, #condition); return false; } } while (0) /* Report and fail / Сообщить и завершить. */


/* EN: Generate an original opaque pixel through the bundled PNG encoder;
 * return its exact counted Base64 text in encoded, without a binary fixture.
 * RU: Сгенерировать исходный непрозрачный пиксель PNG-энкодером проекта;
 * вернуть в encoded точный текст Base64 без бинарного fixture. */
static bool encode_pixel(std::vector<char> &encoded)
{
    png_image image;
    const unsigned char pixel[4] = {0x12, 0x34, 0x56, 0xff};
    png_alloc_size_t size = 0;
    size_t written = 0;
    std::memset(&image, 0, sizeof(image));
    image.version = PNG_IMAGE_VERSION;
    image.width = 1;
    image.height = 1;
    image.format = PNG_FORMAT_RGBA;
    CHECK(png_image_write_to_memory(&image, 0, &size, 0, pixel, 0, 0) && size > 0);
    std::vector<unsigned char> png(size);
    CHECK(png_image_write_to_memory(&image, &png[0], &size, 0, pixel, 0, 0));
    CHECK(fvm_binary_text_encode(FVM_BINARY_TEXT_BASE64, &png[0], size, 0, 0, &written) == FVM_OK);
    encoded.resize(written);
    CHECK(fvm_binary_text_encode(FVM_BINARY_TEXT_BASE64, &png[0], size,
        &encoded[0], encoded.size(), &written) == FVM_OK && written == encoded.size());
    return true;
}


/* [GC:] EN: Create one source-described AVM1 function returning
 * klass.decodeImage(text). Both managed arguments stay rooted by invocation.
 * RU: Создать функцию AVM1, возвращающую klass.decodeImage(text).
 * Оба управляемых аргумента удерживаются активацией. */
static bool make_function(FVM_Context *context, FVM_Object **function)
{
    const char *parameters[] = {"text", "klass"};
    const unsigned char actions[] = {
        0x96, 6, 0, 0, 't', 'e', 'x', 't', 0, /* Push text name / Имя text. */
        0x1c,                                 /* GetVariable / Получить аргумент. */
        0x96, 5, 0, 7, 1, 0, 0, 0,           /* Push argc=1 / Число аргументов. */
        0x96, 7, 0, 0, 'k', 'l', 'a', 's', 's', 0, /* Push klass name / Имя klass. */
        0x1c,                                 /* GetVariable / Получить класс. */
        0x96, 13, 0, 0, 'd', 'e', 'c', 'o', 'd', 'e', 'I', 'm', 'a', 'g', 'e', 0,
        0x52,                                 /* CallMethod / Вызвать метод. */
        0x3e,                                 /* Return / Вернуть значение. */
        0                                    /* End / Конец. */
    };
    CHECK(fvm_function_create_avm1(context, actions, sizeof(actions), 2, parameters, 0, function) == FVM_OK);
    CHECK(fvm_gc_pin(context, *function) == FVM_OK);
    return true;
}


/* [GC:] EN: Exercise one execution mode, checking an independently known pixel,
 * collection, malformed canonical suffix and a counted NUL.
 * RU: Проверить один режим исполнения, эталонный пиксель, GC, неверный
 * канонический хвост и NUL внутри строки заданной длины. */
static bool exercise(FVM_Runtime *runtime, FVM_ExecutionMode mode, const std::vector<char> &encoded)
{
    FVM_Context *context = 0;
    FVM_Object *function = 0;
    FVM_Value flash;
    FVM_Value display;
    FVM_Value args[2];
    FVM_Value output;
    FVM_Value coords[2];
    FVM_Value pixel;
    FVM_ExecutionStats before;
    FVM_ExecutionStats after;
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    CHECK(fvm_standard_install(context) == FVM_OK);
    CHECK(fvm_execution_set_mode(context, mode, 0) == FVM_OK);
    CHECK(fvm_get_global(context, "flash", &flash) == FVM_OK && flash.object);
    CHECK(fvm_object_get(context, flash.object, "display", &display) == FVM_OK && display.object);
    CHECK(fvm_object_get(context, display.object, "BitmapData", &args[1]) == FVM_OK && args[1].object);
    CHECK(make_function(context, &function));
    before.struct_size = sizeof(before);
    after.struct_size = sizeof(after);
    CHECK(fvm_execution_get_stats(context, &before) == FVM_OK);
    CHECK(fvm_value_string_bytes(&args[0], &encoded[0], encoded.size()) == FVM_OK);
    CHECK(fvm_function_invoke(context, function, 0, 2, args, &output) == FVM_OK &&
        output.type == FVM_VALUE_OBJECT && output.object);
    CHECK(fvm_gc_pin(context, output.object) == FVM_OK);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    fvm_value_number(coords, 0);
    fvm_value_number(coords + 1, 0);
    CHECK(fvm_object_call(context, output.object, "getPixel32", 2, coords, &pixel) == FVM_OK &&
        pixel.type == FVM_VALUE_NUMBER && (pixel.number == -15584170.0 || pixel.number == 4279383126.0));
    const char invalid[] = {'Z', 'g', '=', 0};
    CHECK(fvm_value_string_bytes(&args[0], invalid, sizeof(invalid)) == FVM_OK);
    CHECK(fvm_function_invoke(context, function, 0, 2, args, &output) == FVM_OK &&
        output.type == FVM_VALUE_UNDEFINED);
    CHECK(fvm_value_string(&args[0], "AAAAZh==") == FVM_OK);
    CHECK(fvm_function_invoke(context, function, 0, 2, args, &output) == FVM_OK &&
        output.type == FVM_VALUE_UNDEFINED);
    CHECK(fvm_execution_get_stats(context, &after) == FVM_OK);
    if (mode == FVM_EXECUTION_JIT)
    {
        CHECK(after.native_entries > before.native_entries && after.fallbacks == before.fallbacks &&
            after.interpreter_entries == before.interpreter_entries);
    }
    else
    {
        CHECK(after.interpreter_entries > before.interpreter_entries && after.native_entries == before.native_entries);
    }
    std::printf("BitmapData binary text engine %d: PASS native=%lu fallback=%lu\n",
        static_cast<int>(mode), after.native_entries - before.native_entries, after.fallbacks - before.fallbacks);
    fvm_context_destroy(context);
    return true;
}


/* EN: Build the fixture at runtime and execute on each available engine.
 * RU: Собрать fixture при запуске и проверить каждый доступный движок. */
int main()
{
    std::vector<char> encoded;
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (!encode_pixel(encoded) || fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    bool ok = exercise(runtime, FVM_EXECUTION_INTERPRETER, encoded);
    if (fvm_jit_available())
    {
        ok = exercise(runtime, FVM_EXECUTION_JIT, encoded) && ok;
    }
    else
    {
        std::puts("BitmapData binary text native JIT unavailable in this build");
    }
    fvm_runtime_destroy(runtime);
    return ok ? 0 : 1;
}
