/* Loaded enumeration accepts primitives, stringifies names once and uses an undefined sentinel. */
#define FVM_VALUE_CALLBACKS_FIXTURE_ONLY
#include <stdio.h>
#include <stdlib.h>
#include "execution_value_callbacks.cpp"
#include "../src/core/runtime.hpp"
#include "../src/capi/graph_constants.h"
#include "flashvm/property.h"
#include "flashvm/serialization.h"
#include "flashvm/table.h"

static unsigned names;
static bool name_failure;


static FVM_Result name_value(FVM_Context *c, const FVM_ScriptFrame *frame, FVM_Value *out, void *)
{
    ++names;
    if (!(fvm_gc_collect(c, 0) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    FVM_Value v;
    if (!(fvm_object_get(c, frame->receiver, "alive", &v) == FVM_OK && v.number == 17))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (name_failure)
    {
        fvm_value_number(out, 77);
        return fvm_exception_raise(c, out);
    }
    return fvm_value_string(out, "target");
}


static FVM_Result forbidden_box(FVM_Context *, const FVM_ScriptFrame *, FVM_Value *, void *)
{
    if (!(0))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    return FVM_ERROR;
}


static void run(FVM_Context *c, Bytes &code)
{
    code.push_back(0);
    if (!(fvm_avm1_execute(c, code.begin(), code.size()) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
}


/* EN: Check the published order of interleaved Rectangle members in SWF 8.
 * RU: Сверить порядок методов и свойств Rectangle в загруженном SWF 8. */
static void rectangle_members(FVM_Context *context)
{
    const char *names[] = {"toString", "equals", "union", "intersects", "intersection", "containsRectangle",
        "containsPoint", "contains", "offsetPoint", "offset", "inflatePoint", "inflate", "size", "bottomRight",
        "topLeft", "bottom", "top", "right", "left", "isEmpty", "setEmpty", "clone", "x", "y", "width", "height"};
    FVM_Value input, keys;
    fvm_value_undefined(&input);
    input.type = FVM_VALUE_OBJECT;
    size_t count = 0;
    if (fvm_construct(context, "flash.geom.Rectangle", 0, 0, &input.object) != FVM_OK ||
        fvm_exec_enumerate(context, &input, &keys) != FVM_OK || keys.type != FVM_VALUE_OBJECT ||
        fvm_table_indexed_count(context, keys.object, &count) != FVM_OK || count != sizeof(names) / sizeof(*names))
    {
        fprintf(stderr, "%s: unexpected Rectangle enumeration count\n", __FILE__);
        exit(EXIT_FAILURE);
    }

    for (size_t i = 0; i < count; ++i)
    {
        FVM_Value key;
        if (fvm_table_get_index(context, keys.object, static_cast<unsigned long>(i), &key) != FVM_OK ||
            key.type != FVM_VALUE_STRING || std::strcmp(key.string, names[i]))
        {
            fprintf(stderr, "%s: Rectangle enumeration expected %s at index %lu\n",
                __FILE__, names[i], (unsigned long)i);
            exit(EXIT_FAILURE);
        }
    }
}


/* EN: Fail the test with the current Array operation if it does not succeed.
 * RU: При ошибке завершить проверку с названием операции над Array. */
static void check_array(bool passed, const char *operation)
{
    if (!passed)
    {
        fprintf(stderr, "%s: Array %s\n", __FILE__, operation);
        exit(EXIT_FAILURE);
    }
}


/* EN: Compare script or C enumeration of array to all expected keys.
 * RU: Сравнить перечисление array в скрипте или API C со всеми ожидаемыми ключами. */
static void array_keys(FVM_Context *context,
                       const FVM_Value &array,
                       const char *const *expected,
                       size_t count,
                       bool script = true)
{
    FVM_Value keys;
    fvm_value_undefined(&keys);
    keys.type = FVM_VALUE_OBJECT;
    FVM_Result status = script ? fvm_exec_enumerate(context, &array, &keys)
                               : fvm_object_enumerate(context, array.object, 0, &keys.object);
    size_t actual = 0;
    check_array(status == FVM_OK && keys.type == FVM_VALUE_OBJECT &&
                    fvm_table_indexed_count(context, keys.object, &actual) == FVM_OK && actual == count,
                "enumeration size");
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Value key;
        if (fvm_table_get_index(context, keys.object, (unsigned long)i, &key) != FVM_OK ||
            key.type != FVM_VALUE_STRING || std::strcmp(key.string, expected[i]))
        {
            fprintf(stderr, "%s: Array %s key at %lu: expected %s, got %s\n", __FILE__, script ? "script" : "C",
                (unsigned long)i, expected[i], key.type == FVM_VALUE_STRING ? key.string : "<non-string>");
            exit(EXIT_FAILURE);
        }
    }
}


/* EN: Compare mixed Array insertion, replacement, deletion and transport with the Flash 8 trace.
 * RU: Сверить вставку, замену, удаление и перенос смешанных ключей Array с трассой Flash 8. */
static void array_members(FVM_Context *context)
{
    FVM_Value array, data, copy;
    fvm_value_undefined(&array);
    array.type = FVM_VALUE_OBJECT;
    fvm_value_number(&data, 1);
    check_array(fvm_construct(context, "Array", 0, 0, &array.object) == FVM_OK &&
                    fvm_table_set_index(context, array.object, 1, &data) == FVM_OK &&
                    fvm_object_set(context, array.object, "a", &data) == FVM_OK,
                "initial slots");

    unsigned char *wire = 0;
    size_t bytes = 0;
    check_array(fvm_value_serialize(context, &array, &wire, &bytes) == FVM_OK &&
                    bytes > FVM_GRAPH_VERSION_OFFSET && wire[FVM_GRAPH_VERSION_OFFSET] == FVM_GRAPH_BASE_WIRE_VERSION &&
                    fvm_value_deserialize(context, wire, bytes, &copy) == FVM_OK,
                "base graph compatibility");
    fvm_serialized_free(wire);
    const char *initial[] = {"a", "1"};
    array_keys(context, copy, initial, sizeof(initial) / sizeof(*initial));

    const char *additions[] = {"3", "b", "-5", "2147483648"};
    for (size_t i = 0; i < sizeof(additions) / sizeof(*additions); ++i)
    {
        check_array(fvm_object_set(context, array.object, additions[i], &data) == FVM_OK, additions[i]);
    }
    check_array(fvm_object_set(context, array.object, "a", &data) == FVM_OK &&
                    fvm_object_set(context, array.object, "1", &data) == FVM_OK,
                "data overwrite");
    const char *overwritten[] = {"2147483648", "-5", "b", "3", "a", "1"};
    array_keys(context, array, overwritten, sizeof(overwritten) / sizeof(*overwritten));

    int deleted = 0;
    check_array(fvm_object_delete(context, array.object, "a", &deleted) == FVM_OK && deleted &&
                    fvm_object_set(context, array.object, "a", &data) == FVM_OK,
                "delete and reinsert");
    FVM_Value args[3];
    fvm_value_undefined(args + 1);
    args[1].type = FVM_VALUE_OBJECT;
    fvm_value_undefined(args + 2);
    args[2].type = FVM_VALUE_NULL;
    const unsigned char body[] = {0x96, 5, 0, 7, 42, 0, 0, 0, 0x3e, 0};
    check_array(fvm_function_create_avm1(context, body, sizeof(body), 0, 0, 0, &args[1].object) == FVM_OK,
                "getter function");
    const char *accessors[] = {"acc", "1", "b"};
    for (size_t i = 0; i < sizeof(accessors) / sizeof(*accessors); ++i)
    {
        FVM_Value result;
        check_array(fvm_value_string(args, accessors[i]) == FVM_OK &&
                        fvm_object_call(context, array.object, "addProperty", 3, args, &result) == FVM_OK &&
                        result.type == FVM_VALUE_BOOLEAN && result.boolean,
                    accessors[i]);
    }
    FVM_Value getter_value;
    check_array(fvm_object_get(context, array.object, "1", &getter_value) == FVM_OK &&
                    getter_value.type == FVM_VALUE_NUMBER && getter_value.number == 42,
                "numeric getter body");
    check_array(fvm_table_set_index(context, array.object, 2, &data) == FVM_OK, "new numeric slot");
    const char *own[] = {"2", "acc", "a", "2147483648", "-5", "b", "3", "1"};
    array_keys(context, array, own, sizeof(own) / sizeof(*own));

    FVM_Object *prototype = 0;
    check_array(fvm_construct(context, "Object", 0, 0, &prototype) == FVM_OK &&
                    fvm_object_set(context, prototype, "base", &data) == FVM_OK &&
                    fvm_object_set(context, prototype, "a", &data) == FVM_OK &&
                    fvm_object_set_prototype(context, array.object, prototype) == FVM_OK,
                "prototype slots");
    const char *inherited[] = {"base", "2", "acc", "a", "2147483648", "-5", "b", "3", "1"};
    const char *host[] = {"3", "2147483648", "2", "-5", "a", "acc", "1", "b"};
    array_keys(context, array, inherited, sizeof(inherited) / sizeof(*inherited));
    array_keys(context, array, host, sizeof(host) / sizeof(*host), false);

    check_array(fvm_value_serialize(context, &array, &wire, &bytes) == FVM_OK &&
                    wire[FVM_GRAPH_VERSION_OFFSET] == FVM_GRAPH_BASE_WIRE_VERSION &&
                    fvm_value_deserialize(context, wire, bytes, &copy) == FVM_OK,
                "legacy graph format");
    fvm_serialized_free(wire);
    const char *grouped[] = {"base", "b", "1", "acc", "a", "-5", "2", "2147483648", "3"};
    array_keys(context, copy, grouped, sizeof(grouped) / sizeof(*grouped));
    array_keys(context, copy, host, sizeof(host) / sizeof(*host), false);

    FVM_Channel *channel = 0;
    check_array(fvm_channel_create(&channel) == FVM_OK &&
                    fvm_channel_send_value(context, channel, &array, 0) == FVM_OK &&
                    fvm_channel_recv_value(context, channel, &copy, 0) == FVM_OK,
                "channel value");
    fvm_channel_destroy(channel);
    array_keys(context, copy, grouped, sizeof(grouped) / sizeof(*grouped));
    check_array(fvm_table_set_index(context, copy.object, 6, &data) == FVM_OK, "mutation after restore");
    const char *restored[] = {"base", "6", "b", "1", "acc", "a", "-5", "2", "2147483648", "3"};
    array_keys(context, copy, restored, sizeof(restored) / sizeof(*restored));
}


int main()
{
    FVM_Config cfg;
    FVM_Runtime *rt = 0;
    if (!(fvm_config_init(&cfg) == FVM_OK && fvm_runtime_create(&cfg, &rt) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    for (unsigned version = 4; version <= 8; ++version)
    {
        FVM_Context *c = 0;
        FVM_Value value, out;
        unsigned char swf[] = {'F', 'W', 'S', 8, 16, 0, 0, 0, 8, 0, 0, 12, 1, 0, 0, 0};
        swf[3] = (unsigned char)version;
        if (!(fvm_context_create(rt, &c) == FVM_OK && fvm_load_memory(c, swf, sizeof(swf)) == FVM_OK &&
              fvm_standard_install(c) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (version == 8)
        {
            rectangle_members(c);
            array_members(c);
        }
        attach(c, c->global, "Number", forbidden_box, 0);
        attach(c, c->global, "Boolean", forbidden_box, 0);
        attach(c, c->global, "String", forbidden_box, 0);
        for (unsigned kind = 0; kind < 5; ++kind)
        {
            fvm_value_undefined(&value);
            if (kind == 1)
            {
                value.type = FVM_VALUE_NULL;
            }
            if (kind == 2)
            {
                fvm_value_number(&value, 17);
            }
            if (kind == 3)
            {
                fvm_value_boolean(&value, 1);
            }
            if (kind == 4)
            {
                if (!(fvm_value_string(&value, "abc") == FVM_OK))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
            }
            if (!(fvm_set_global(c, "input", &value) == FVM_OK))
            {
                fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                exit(EXIT_FAILURE);
            }
            Bytes code;
            text(code, "sentinel");
            variable(code, "input");
            code.push_back(0x55);
            code.push_back(0x1d);
            run(c, code);
            if (!(fvm_get_global(c, "sentinel", &out) == FVM_OK && out.type == FVM_VALUE_UNDEFINED))
            {
                fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                exit(EXIT_FAILURE);
            }
        }
        Bytes empty;
        empty.push_back(0x55);
        text(empty, "empty_sentinel");
        empty.push_back(0x4d);
        empty.push_back(0x1d);
        run(c, empty);
        if (!(fvm_get_global(c, "empty_sentinel", &out) == FVM_OK && out.type == FVM_VALUE_UNDEFINED))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        FVM_Object *target = 0, *name_object = 0;
        if (!(fvm_object_create(c, &target) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        fvm_value_number(&value, 1);
        if (!(fvm_object_set(c, target, "a", &value) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        value.type = FVM_VALUE_OBJECT;
        value.object = target;
        if (!(fvm_set_global(c, "target", &value) == FVM_OK && fvm_set_global(c, "17", &value) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(fvm_object_create(c, &name_object) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        fvm_value_number(&value, 17);
        if (!(fvm_object_set(c, name_object, "alive", &value) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        attach(c, name_object, "toString", name_value, 0);
        fvm_value_undefined(&value);
        value.type = FVM_VALUE_OBJECT;
        value.object = name_object;
        if (!(fvm_set_global(c, "input", &value) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        Bytes failed;
        variable(failed, "input");
        failed.push_back(0x46);
        failed.push_back(0);
        name_failure = true;
        if (!(fvm_avm1_execute(c, failed.begin(), failed.size()) == FVM_EXCEPTION))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(fvm_exception_clear(c) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        name_failure = false;
        for (unsigned mode = 0; mode < 2; ++mode)
        {
            if (mode)
            {
                fvm_value_number(&value, 17);
                if (!(fvm_set_global(c, "input", &value) == FVM_OK))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
            }
            Bytes code;
            text(code, "sentinel");
            variable(code, "input");
            code.push_back(0x46);
            text(code, "key");
            code.push_back(0x4d);
            code.push_back(0x1d);
            code.push_back(0x1d);
            run(c, code);
            if (!(fvm_get_global(c, "key", &out) == FVM_OK && out.type == FVM_VALUE_STRING &&
                  !std::strcmp(out.string, "a")))
            {
                fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                exit(EXIT_FAILURE);
            }
            if (!(fvm_get_global(c, "sentinel", &out) == FVM_OK && out.type == FVM_VALUE_UNDEFINED))
            {
                fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                exit(EXIT_FAILURE);
            }
        }
        FVM_Object *parent = 0;
        if (fvm_object_create(c, &parent) != FVM_OK)
        {
            return EXIT_FAILURE;
        }
        fvm_value_number(&value, 1);
        target->prototype = parent;
        if (fvm_object_set(c, parent, "first", &value) != FVM_OK ||
            fvm_object_set(c, parent, "a", &value) != FVM_OK ||
            fvm_object_set(c, parent, "last", &value) != FVM_OK ||
            fvm_object_set(c, target, "newest", &value) != FVM_OK)
        {
            return EXIT_FAILURE;
        }
        const char *names[] = {"key1", "key2", "key3", "key4"};
        const char *expected[] = {"last", "first", "newest", "a"};
        Bytes order;
        variable(order, "target");
        order.push_back(0x55);
        for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
        {
            text(order, names[i]);
            order.push_back(0x4d);
            order.push_back(0x1d);
        }
        run(c, order);
        for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
        {
            if (fvm_get_global(c, names[i], &out) != FVM_OK || out.type != FVM_VALUE_STRING ||
                std::strcmp(out.string, expected[i]))
            {
                fprintf(stderr, "SWF %u: unexpected key at index %lu\n", version, (unsigned long)i);
                return EXIT_FAILURE;
            }
        }
        fvm_context_destroy(c);
    }
    if (!(names == 10))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_runtime_destroy(rt);
    return 0;
}
