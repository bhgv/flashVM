#include <stdio.h>
#include <stdlib.h>
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/transfer.h"
#include "flashvm/serialization.h"
#include "flashvm/gc.h"
#include "../src/details/vector.hpp"
#include "zlib.h"
#include <cstring>
#include <cstdio>

typedef fvm_detail::vector<unsigned char> Bytes;


static void u16(Bytes &b, unsigned int n)
{
    b.push_back((unsigned char)n);
    b.push_back((unsigned char)(n >> 8));
}


static void u32(Bytes &b, unsigned long n)
{
    for (int i = 0; i < 4; ++i)
    {
        b.push_back((unsigned char)n);
        n >>= 8;
    }
}


static void text(Bytes &b, const char *s)
{
    b.push_back(0x96);
    u16(b, (unsigned int)std::strlen(s) + 2);
    b.push_back(0);
    do
    {
        b.push_back((unsigned char)*s);
    } while (*s++);
}


static void tag(Bytes &b, unsigned int code, const Bytes &data)
{
    if (data.size() < 63)
    {
        u16(b, (code << 6) | (unsigned int)data.size());
    }
    else
    {
        u16(b, (code << 6) | 63);
        u32(b, (unsigned long)data.size());
    }
    for (size_t i = 0; i < data.size(); ++i)
    {
        b.push_back(data[i]);
    }
}


static Bytes action(unsigned int n)
{
    Bytes b;
    text(b, "this");
    b.push_back(0x1c);
    text(b, "seen");
    b.push_back(0x96);
    u16(b, 5);
    b.push_back(7);
    u32(b, n);
    b.push_back(0x4f);
    b.push_back(0);
    return b;
}


static Bytes movie(const Bytes &tags, unsigned int frames)
{
    Bytes b;
    b.push_back('F');
    b.push_back('W');
    b.push_back('S');
    b.push_back(8);
    u32(b, (unsigned long)tags.size() + 14);
    b.push_back(8);
    b.push_back(0);
    u16(b, 12 * 256);
    u16(b, frames);
    for (size_t i = 0; i < tags.size(); ++i)
    {
        b.push_back(tags[i]);
    }
    return b;
}


static void number(FVM_Context *c, FVM_Object *clip, const char *key, double expected)
{
    FVM_Value v;
    if (!(fvm_object_get(c, clip, key, &v) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (v.type != FVM_VALUE_NUMBER || v.number != expected)
    {
        std::fprintf(stderr, "%s: type %d value %g expected %g\n", key, (int)v.type, v.number, expected);
    }
    if (!(v.type == FVM_VALUE_NUMBER && v.number == expected))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
}


int main()
{
    FVM_Config cfg;
    FVM_Runtime *rt = 0;
    FVM_Context *c = 0, *other = 0;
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
    Bytes tags, empty, label;
    const char *name = "second";
    do
    {
        label.push_back((unsigned char)*name);
    } while (*name++);
    tag(tags, 12, action(1));
    tag(tags, 12, action(2));
    tag(tags, 1, empty);
    tag(tags, 43, label);
    tag(tags, 12, action(3));
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes swf = movie(tags, 2);
    FVM_Object *clip = 0;
    if (!(fvm_movieclip_load_swf(c, swf.begin(), swf.size(), "root", &clip) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_gc_pin(c, clip) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_gc_collect(c, 0) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    FVM_Value v;
    if (!(fvm_object_get(c, clip, "seen", &v) == FVM_OK && v.type == FVM_VALUE_UNDEFINED))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_movieclip_advance(c, clip, 1) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    number(c, clip, "seen", 2);
    number(c, clip, "_currentframe", 1);
    if (!(fvm_movieclip_advance(c, clip, 1) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    number(c, clip, "seen", 3);
    number(c, clip, "_currentframe", 2);
    if (!(fvm_movieclip_advance(c, clip, 1) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    number(c, clip, "seen", 2);
    fvm_value_string(&v, "second");
    FVM_Value out;
    if (!(fvm_object_call(c, clip, "gotoAndStop", 1, &v, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_movieclip_advance(c, clip, 2) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    number(c, clip, "seen", 3);
    FVM_Channel *ch = 0;
    if (!(fvm_channel_create(&ch) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_undefined(&v);
    v.type = FVM_VALUE_OBJECT;
    v.object = clip;
    if (!(fvm_channel_send_value(c, ch, &v, 0) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_channel_recv_value(other, ch, &out, 0) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    FVM_Object *copy = out.object;
    if (!(fvm_gc_pin(other, copy) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_gc_collect(other, 0) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_object_call(other, copy, "play", 0, 0, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_movieclip_advance(other, copy, 1) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    number(other, copy, "seen", 2);
    unsigned char *snapshot = 0;
    size_t snapshot_size = 0;
    if (!(fvm_value_serialize(c, &v, &snapshot, &snapshot_size) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_value_deserialize(other, snapshot, snapshot_size, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_serialized_free(snapshot);
    FVM_Object *restored = out.object;
    if (!(fvm_object_call(other, restored, "play", 0, 0, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_movieclip_advance(other, restored, 1) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    number(other, restored, "seen", 2);
    FVM_Channel *file = 0;
    FVM_Result file_result = fvm_channel_open_file("flashvm-timeline-test.bin", "w", &file);
    if (file_result == FVM_OK)
    {
        if (!(fvm_channel_send_value(c, file, &v, 0) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        fvm_channel_destroy(file);
        if (!(fvm_channel_open_file("flashvm-timeline-test.bin", "r", &file) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(fvm_channel_recv_value(other, file, &out, 0) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        fvm_channel_destroy(file);
        if (!(std::remove("flashvm-timeline-test.bin") == 0))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        restored = out.object;
        if (!(fvm_object_call(other, restored, "play", 0, 0, &out) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(fvm_movieclip_advance(other, restored, 1) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        number(other, restored, "seen", 2);
    }
    else
    {
        if (!(file_result == FVM_UNSUPPORTED))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
    }
    /* SWF9 with ActionScript3 clear plays the same timeline through both encodings. */
    Bytes avm1_tags;
    tag(avm1_tags, 69, Bytes(4));
    for (size_t i = 0; i < tags.size(); ++i)
    {
        avm1_tags.push_back(tags[i]);
    }
    Bytes avm1_v9 = movie(avm1_tags, 2);
    avm1_v9[3] = 9;
    Bytes avm1_cws;
    const size_t header = 8;
    for (size_t i = 0; i < header; ++i)
    {
        avm1_cws.push_back(avm1_v9[i]);
    }
    avm1_cws[0] = 'C';
    uLongf bound = compressBound((uLong)avm1_v9.size() - 8);
    avm1_cws.resize(header + bound);
    if (compress2(avm1_cws.begin() + header, &bound, avm1_v9.begin() + 8,
                  (uLong)avm1_v9.size() - 8, 9) != Z_OK)
    {
        std::fputs("Could not compress SWF9 AVM1 fixture\n", stderr);
        return EXIT_FAILURE;
    }
    avm1_cws.resize(header + bound);
    const Bytes *encodings[] = {&avm1_v9, &avm1_cws};
    FVM_Object *avm1_clip = 0;
    for (size_t i = 0; i < sizeof(encodings) / sizeof(encodings[0]); ++i)
    {
        if (fvm_movieclip_load_swf(c, encodings[i]->begin(), encodings[i]->size(), "swf9", &avm1_clip) != FVM_OK ||
            fvm_movieclip_advance(c, avm1_clip, 1) != FVM_OK)
        {
            std::fputs("Could not play SWF9 AVM1 fixture\n", stderr);
            return EXIT_FAILURE;
        }
        number(c, avm1_clip, "seen", 2);
    }
    FVM_Channel *swf9_channel = 0;
    fvm_value_undefined(&v);
    v.type = FVM_VALUE_OBJECT;
    v.object = avm1_clip;
    if (fvm_channel_create(&swf9_channel) != FVM_OK ||
        fvm_channel_send_value(c, swf9_channel, &v, 0) != FVM_OK ||
        fvm_channel_recv_value(other, swf9_channel, &out, 0) != FVM_OK ||
        out.type != FVM_VALUE_OBJECT ||
        fvm_movieclip_advance(other, out.object, 1) != FVM_OK)
    {
        std::fputs("Could not transfer and play a SWF9 AVM1 clip\n", stderr);
        return EXIT_FAILURE;
    }
    number(other, out.object, "seen", 3);
    fvm_channel_destroy(swf9_channel);
    avm1_v9[3] = 10;
    FVM_Object *swf10_clip = 0;
    if (fvm_movieclip_load_swf(c, avm1_v9.begin(), avm1_v9.size(), "swf10", &swf10_clip) != FVM_UNSUPPORTED ||
        swf10_clip)
    {
        std::fputs("Admitted SWF10 outside the playback range\n", stderr);
        return EXIT_FAILURE;
    }

    FVM_Object *bad = clip;
    if (!(fvm_movieclip_load_swf(c, swf.begin(), swf.size() - 1, "bad", &bad) == FVM_INVALID_ARGUMENT && !bad))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    Bytes wrong = movie(tags, 3);
    if (!(fvm_movieclip_load_swf(c, wrong.begin(), wrong.size(), "bad", &bad) == FVM_INVALID_ARGUMENT && !bad))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    Bytes scene;
    tag(scene, 83, empty); /* DefineShape4 needs a complete shape record. */
    tag(scene, 1, empty);
    tag(scene, 0, empty);
    wrong = movie(scene, 1);
    if (!(fvm_movieclip_load_swf(c, wrong.begin(), wrong.size(), "bad", &bad) == FVM_INVALID_ARGUMENT && !bad))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    Bytes malformed, missing_label;
    missing_label.push_back('x');
    tag(malformed, 43, missing_label);
    tag(malformed, 1, empty);
    tag(malformed, 0, empty);
    wrong = movie(malformed, 1);
    if (!(fvm_movieclip_load_swf(c, wrong.begin(), wrong.size(), "bad", &bad) == FVM_INVALID_ARGUMENT && !bad))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    Bytes duplicate;
    tag(duplicate, 43, label);
    tag(duplicate, 43, label);
    tag(duplicate, 1, empty);
    tag(duplicate, 0, empty);
    wrong = movie(duplicate, 1);
    if (!(fvm_movieclip_load_swf(c, wrong.begin(), wrong.size(), "bad", &bad) == FVM_INVALID_ARGUMENT && !bad))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    Bytes truncated_action, invalid;
    truncated_action.push_back(0x96);
    truncated_action.push_back(1);
    tag(invalid, 12, truncated_action);
    tag(invalid, 1, empty);
    tag(invalid, 0, empty);
    wrong = movie(invalid, 1);
    if (!(fvm_movieclip_load_swf(c, wrong.begin(), wrong.size(), "bad", &bad) == FVM_INVALID_ARGUMENT && !bad))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    Bytes trailing;
    tag(trailing, 1, empty);
    tag(trailing, 12, action(5));
    tag(trailing, 0, empty);
    wrong = movie(trailing, 1);
    if (!(fvm_movieclip_load_swf(c, wrong.begin(), wrong.size(), "bad", &bad) == FVM_INVALID_ARGUMENT && !bad))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    Bytes isolated, push;
    push.push_back(0x96);
    u16(push, 5);
    push.push_back(7);
    u32(push, 42);
    push.push_back(0);
    tag(isolated, 12, push);
    Bytes pop;
    pop.push_back(0x17);
    pop.push_back(0);
    tag(isolated, 12, pop);
    tag(isolated, 1, empty);
    tag(isolated, 0, empty);
    wrong = movie(isolated, 1);
    if (!(fvm_movieclip_load_swf(c, wrong.begin(), wrong.size(), "isolated", &bad) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_movieclip_advance(c, bad, 1) == FVM_ERROR))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_channel_destroy(ch);
    fvm_context_destroy(other);
    fvm_context_destroy(c);
    fvm_runtime_destroy(rt);
    return 0;
}
