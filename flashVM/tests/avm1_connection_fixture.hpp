/* Copyright (c) 2026 bhgv
 * EN: Shared setup for public AVM1 connection tests.
 * RU: Общая подготовка тестов соединений через открытые API AVM1.
 */
#ifndef FVM_TEST_AVM1_CONNECTION_FIXTURE_HPP
#define FVM_TEST_AVM1_CONNECTION_FIXTURE_HPP
#include "flashvm/avm1_connections.h"
#include "flashvm/gc.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace avm1_connection_test
{

/* EN: Stop at a failed condition. / RU: Завершить тест при нарушении условия. */
inline void check(bool accepted, const char *description)
{
    if (!accepted)
    {
        std::fprintf(stderr, "%s\n", description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Create one runtime for the test contexts. / RU: Создать runtime тестовых контекстов. */
inline FVM_Runtime *runtime()
{
    FVM_Config config;
    FVM_Runtime *out = 0;
    check(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &out) == FVM_OK, "create runtime");
    return out;
}


/* EN: Install standard classes and attach provenance to a single-frame movie.
 * RU: Установить стандартные классы и URL происхождения в однокадровом фильме. */
inline FVM_Context *context(FVM_Runtime *vm, const char *source, unsigned char version = 8)
{
    const unsigned char movie[] = {'F', 'W', 'S', version, 18, 0, 0, 0, 8, 0, 0, 1, 1, 0, 0x40, 0, 0, 0};
    FVM_Context *out = 0;
    FVM_Object *root = 0;
    check(fvm_context_create(vm, &out) == FVM_OK && fvm_load_memory(out, movie, sizeof(movie)) == FVM_OK &&
        fvm_standard_install(out) == FVM_OK && fvm_swf_root(out, &root) == FVM_OK &&
        fvm_movieclip_set_source(out, root, source, std::strlen(source)) == FVM_OK, "load sourced movie");
    return out;
}


/* EN: Retain an instance until context destruction. / RU: Удержать экземпляр до удаления контекста. */
inline FVM_Object *instance(FVM_Context *owner, const char *name)
{
    FVM_Object *out = 0;
    check(fvm_construct(owner, name, 0, 0, &out) == FVM_OK && fvm_gc_pin(owner, out) == FVM_OK, name);
    return out;
}


/* EN: Wrap borrowed test text. / RU: Обернуть заимствованный тестовый текст. */
inline FVM_Value text(const char *input)
{
    FVM_Value out;
    check(fvm_value_string(&out, input) == FVM_OK, "create string");
    return out;
}


/* EN: Compare counted output with expected text. / RU: Сравнить строку вывода с образцом. */
inline bool equal(const FVM_Value &value, const char *expected)
{
    const size_t count = std::strlen(expected);
    return value.type == FVM_VALUE_STRING && fvm_value_string_size(&value) == count &&
        std::memcmp(value.string, expected, count) == 0;
}


/* EN: Invoke a public method and require success. / RU: Вызвать открытый метод и проверить успех. */
inline FVM_Value call(FVM_Context *owner, FVM_Object *self, const char *method, unsigned int argc = 0,
    const FVM_Value *argv = 0)
{
    FVM_Value out;
    check(fvm_object_call(owner, self, method, argc, argv, &out) == FVM_OK, method);
    return out;
}
}
#endif
