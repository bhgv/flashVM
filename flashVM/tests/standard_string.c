#include <stdio.h>
#include <stdlib.h>
#include "flashvm/standard.h"
#include "flashvm/gc.h"
#include "flashvm/transfer.h"
#include <string.h>


static void
text(FVM_Context *c, FVM_Object *s, const char *method, unsigned int count, FVM_Value *args, const char *expected)
{
    FVM_Value out;
    if (!(fvm_object_call(c, s, method, count, args, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(out.type == FVM_VALUE_STRING && !strcmp(out.string, expected)))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
}


static void
number(FVM_Context *c, FVM_Object *s, const char *method, unsigned int count, FVM_Value *args, double expected)
{
    FVM_Value out;
    if (!(fvm_object_call(c, s, method, count, args, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(out.type == FVM_VALUE_NUMBER && out.number == expected))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
}


/* EN: Exercise the original model-size ASCII buffer through public String
 * methods, including embedded NUL, indices near the end and a long slice.
 * RU: Проверить ASCII-строку размера модели через String: нулевой байт,
 * индексы около конца, поиск и большой срез. */
static void large_ascii(FVM_Context *c)
{
    size_t size = 27U * 1024U * 1024U + 17U;
    char *bytes = (char *)malloc(size);
    FVM_Value source, args[2], out;
    FVM_Object *box = 0;
    if (!bytes)
    {
        fprintf(stderr,"large ASCII test allocation failed\n");
        exit(EXIT_FAILURE);
    }
    memset(bytes,'a',size);
    bytes[0] = 'k';
    bytes[size-5] = 0;
    memcpy(bytes+size-4,"tail",4);
    if (!(fvm_value_string_bytes(&source,bytes,size) == FVM_OK &&
          fvm_construct(c,"String",1,&source,&box) == FVM_OK &&
          fvm_gc_pin(c,box) == FVM_OK))
    {
        fprintf(stderr,"large ASCII String construction failed\n");
        exit(EXIT_FAILURE);
    }
    free(bytes);
    fvm_value_number(args,0);
    text(c,box,"charAt",1,args,"k");
    fvm_value_number(args,(double)(size-5));
    number(c,box,"charCodeAt",1,args,0);
    fvm_value_number(args,(double)(size-1));
    text(c,box,"charAt",1,args,"l");
    fvm_value_string(args,"tail");
    fvm_value_number(args+1,(double)(size-10));
    number(c,box,"indexOf",2,args,(double)(size-4));
    number(c,box,"lastIndexOf",1,args,(double)(size-4));
    fvm_value_number(args,(double)(size-4));
    text(c,box,"substring",1,args,"tail");
    fvm_value_number(args,1);
    fvm_value_number(args+1,(double)size);
    if (!(fvm_object_call(c,box,"substring",2,args,&out) == FVM_OK &&
          out.type == FVM_VALUE_STRING && fvm_value_string_size(&out) == size-1 &&
          out.string[0] == 'a' && out.string[size-6] == 0 &&
          !memcmp(out.string+size-5,"tail",4)))
    {
        fprintf(stderr,"large ASCII substring changed counted bytes\n");
        exit(EXIT_FAILURE);
    }
    fvm_gc_unpin(c,box);
}


int main(void)
{
    FVM_Config cfg;
    FVM_Runtime *rt = 0;
    FVM_Context *c = 0, *other = 0;
    FVM_Object *s = 0, *empty = 0;
    FVM_Value input, args[3], out, klass, copy, ctor;
    FVM_Channel *channel = 0;
    double primitive;
    int matches;
    const char *sample = "A\320\221\360\237\230\200Z"; /* A, Cyrillic Be, emoji, Z: five UTF-16 units. */
    if (!(fvm_config_init(&cfg) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_runtime_create(&cfg, &rt) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_context_create(rt, &c) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_context_create(rt, &other) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_standard_install(c) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_standard_install(c) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_get_global(c, "String", &klass) == FVM_OK && klass.type == FVM_VALUE_OBJECT))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_construct(c, "String", 0, 0, &empty) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    text(c, empty, "valueOf", 0, 0, "");
    fvm_value_string(&input, sample);
    if (!(fvm_construct(c, "String", 1, &input, &s) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_object_get(c, s, "length", &out) == FVM_OK && out.number == 5))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_number(&out, 99);
    if (!(fvm_object_set(c, s, "length", &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_object_get(c, s, "length", &out) == FVM_OK && out.number == 5))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    text(c, s, "toString", 0, 0, sample);
    fvm_value_number(args, 1);
    text(c, s, "charAt", 1, args, "\320\221");
    number(c, s, "charCodeAt", 1, args, 1041);
    fvm_value_number(args, 2);
    number(c, s, "charCodeAt", 1, args, 0xd83d);
    if (!(fvm_object_call(c, s, "charAt", 1, args, &out) == FVM_OK && fvm_value_string_size(&out) == 3))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_number(args, 3);
    number(c, s, "charCodeAt", 1, args, 0xde00);
    fvm_value_number(args, 99);
    text(c, s, "charAt", 1, args, "");
    if (!(fvm_object_call(c, s, "charCodeAt", 1, args, &out) == FVM_OK && out.number != out.number))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_number(args, 2);
    fvm_value_number(args + 1, 4);
    text(c, s, "substring", 2, args, "\360\237\230\200");
    fvm_value_number(args, 4);
    fvm_value_number(args + 1, 1);
    text(c, s, "substring", 2, args, "\320\221\360\237\230\200");
    fvm_value_number(args, -3);
    fvm_value_number(args + 1, -1);
    text(c, s, "slice", 2, args, "\360\237\230\200");
    fvm_value_number(args, -3);
    fvm_value_number(args + 1, 2);
    text(c, s, "substr", 2, args, "\360\237\230\200");
    fvm_value_number(args, 4);
    fvm_value_undefined(args + 1);
    text(c, s, "slice", 2, args, "Z");
    text(c, s, "substr", 2, args, "Z");
    text(c, s, "substring", 2, args, "Z");
    fvm_value_string(args, "Z");
    number(c, s, "indexOf", 1, args, 4);
    fvm_value_string(args, "\360\237\230\200");
    number(c, s, "lastIndexOf", 1, args, 2);
    fvm_value_string(args, "missing");
    number(c, s, "lastIndexOf", 1, args, -1);
    fvm_value_string(args, "");
    number(c, s, "lastIndexOf", 1, args, 5);
    fvm_value_string(args, "!");
    text(c, s, "concat", 1, args, "A\320\221\360\237\230\200Z!");
    fvm_value_string(args, "a,,b,");
    if (!(fvm_construct(c, "String", 1, args, &empty) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_string(args, ",");
    if (!(fvm_object_call(c, empty, "split", 1, args, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_object_call(c, out.object, "join", 0, 0, &out) == FVM_OK && !strcmp(out.string, "a,,b,")))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_number(args + 1, 2);
    if (!(fvm_object_call(c, empty, "split", 2, args, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_object_get(c, out.object, "length", &out) == FVM_OK && out.number == 2))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_number(args + 1, 0);
    if (!(fvm_object_call(c, empty, "split", 2, args, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_object_get(c, out.object, "length", &out) == FVM_OK && out.number == 0))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_object_call(c, s, "split", 0, 0, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_object_get(c, out.object, "0", &out) == FVM_OK && !strcmp(out.string, sample)))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_string(args, "");
    if (!(fvm_object_call(c, s, "split", 1, args, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_object_get(c, out.object, "length", &out) == FVM_OK && out.number == 5))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_number(args, 65);
    fvm_value_number(args + 1, 0xd83d);
    fvm_value_number(args + 2, 0xde00);
    if (!(fvm_object_call(c, klass.object, "fromCharCode", 3, args, &out) == FVM_OK &&
          !strcmp(out.string, "A\360\237\230\200")))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_number(args, 0);
    if (!(fvm_object_call(c, klass.object, "fromCharCode", 1, args, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_number(args, 0xd800);
    if (!(fvm_object_call(c, klass.object, "fromCharCode", 1, args, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_undefined(&input);
    input.type = FVM_VALUE_OBJECT;
    input.object = s;
    if (!(fvm_value_instance_of(c, &input, &klass, &matches) == FVM_OK && matches))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_object_set(c, s, "self", &input) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_channel_create(&channel) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_channel_send_value(c, channel, &input, 0) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_channel_recv_value(other, channel, &copy, 0) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_gc_pin(other, copy.object) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_gc_collect(other, 0) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    text(other, copy.object, "valueOf", 0, 0, sample);
    if (!(fvm_object_get(other, copy.object, "length", &out) == FVM_OK && out.number == 5))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_object_get(other, copy.object, "constructor", &ctor) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_value_instance_of(other, &copy, &ctor, &matches) == FVM_OK && matches))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_object_get(other, copy.object, "self", &out) == FVM_OK && out.object == copy.object))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_string(&input, "123.5");
    if (!(fvm_construct(c, "String", 1, &input, &empty) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    input.type = FVM_VALUE_OBJECT;
    input.object = empty;
    if (!(fvm_value_to_number(c, &input, &primitive) == FVM_OK && primitive == 123.5))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_string(&input, "\300\200");
    if (!(fvm_construct(c, "String", 1, &input, &empty) == FVM_INVALID_ARGUMENT && !empty))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    large_ascii(c);
    fvm_value_undefined(&input);
    if (!(fvm_set_global(c, "String", &input) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_gc_collect(c, 0) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_construct(c, "String", 0, 0, &empty) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    text(c, empty, "valueOf", 0, 0, "");
    fvm_channel_destroy(channel);
    fvm_context_destroy(other);
    fvm_context_destroy(c);
    fvm_runtime_destroy(rt);
    return 0;
}
