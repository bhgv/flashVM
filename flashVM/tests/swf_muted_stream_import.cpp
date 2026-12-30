/* Explicit stream omission is exact-source-bound and never relaxes strict imports. */
#include <stdio.h>
#include <stdlib.h>
#include "flashvm/movieclip.h"
#include "flashvm/swf.h"
#include "flashvm/swf_stream_sound.h"
#include "flashvm/gc.h"
#include "flashvm/standard.h"
#include "swf_sound_fixture.hpp"
#include "../src/swf/script_sound.h"

using namespace sound_fixture;


static Bytes source(bool malformed, bool sprite, bool malformed_child = false)
{
    Bytes tags, h, pcm, empty;
    h.push_back(12);
    h.push_back(0x3e);
    word(h, 1);
    word(pcm, 4096);
    if (malformed)
    {
        pcm.push_back(1);
    }
    tag(tags, 45, h);
    tag(tags, 19, pcm);
    if (sprite)
    {
        Bytes nested, controls;
        word(nested, 7);
        word(nested, 1);
        tag(controls, 45, h);
        Bytes child_pcm;
        word(child_pcm, 8192);
        if (malformed_child)
        {
            child_pcm.push_back(1);
        }
        tag(controls, 19, child_pcm);
        tag(controls, 1, empty);
        tag(controls, 0, empty);
        for (size_t i = 0; i < controls.size(); ++i)
        {
            nested.push_back(controls[i]);
        }
        tag(tags, 39, nested);
        Bytes place;
        place.push_back(0x26); /* Character, matrix and instance name. */
        word(place, 1);
        word(place, 7);
        place.push_back(0);
        const char name[] = "child";
        for (size_t i = 0; i < sizeof(name); ++i)
        {
            place.push_back(static_cast<unsigned char>(name[i]));
        }
        tag(tags, 26, place);
    }
    return movie(tags, 8);
}


/* EN: Capture the child's distinctive sample; the root's 4096 must not arrive.
 * RU: Принять отличимый отсчёт дочернего потока; значение 4096 корня недопустимо. */
static FVM_Result capture(FVM_Context *, FVM_Object *, FVM_ScriptSoundRequest *request, void *data)
{
    unsigned int &count = *static_cast<unsigned int *>(data);
    if (request->operation == FVM_SCRIPT_SOUND_TIMELINE)
    {
        if (request->pcm_frames != 1 || request->pcm_channels != 1 || !request->pcm ||
            request->pcm[0] != 8192)
        {
            return FVM_ERROR;
        }
        ++count;
    }
    return FVM_OK;
}


int main()
{
    FVM_Config cfg;
    FVM_Runtime *r = 0;
    FVM_Context *c = 0;
    FVM_Object *clip = 0;
    if (!(fvm_config_init(&cfg) == FVM_OK && fvm_runtime_create(&cfg, &r) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_context_create(r, &c) == FVM_OK && fvm_standard_install(c) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    Bytes good = source(false, false), bad = source(true, false), nested = source(false, true);
    if (!(fvm_movieclip_load_swf_ex(c, good.begin(), good.size(), "root", FVM_SWF_IMPORT_MUTE_ROOT_STREAMS, &clip) ==
              FVM_INVALID_ARGUMENT &&
          !clip))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_load_memory(c, good.begin(), good.size()) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    /* EN: Retained root PCM is explicit and exclusive, not an arbitrary import flag.
     * RU: Удержание PCM корня — явный несовместимый режим, не общий флаг импорта. */
    if (fvm_swf_root_ex(c, FVM_SWF_IMPORT_MUTE_ROOT_STREAMS | FVM_SWF_IMPORT_RETAIN_ROOT_STREAMS, &clip) !=
            FVM_INVALID_ARGUMENT || clip ||
        fvm_movieclip_load_swf_ex(c, good.begin(), good.size(), "root", FVM_SWF_IMPORT_RETAIN_ROOT_STREAMS, &clip) !=
            FVM_INVALID_ARGUMENT || clip)
    {
        fprintf(stderr, "%s:%d: invalid retained root policy accepted\n", __FILE__, __LINE__);
        return 1;
    }
    if (!(fvm_movieclip_load_swf(c, good.begin(), good.size(), "root", &clip) == FVM_UNSUPPORTED && !clip))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_movieclip_load_swf_ex(c, good.begin(), good.size(), "root", 2, &clip) == FVM_INVALID_ARGUMENT && !clip))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_movieclip_load_swf_ex(c, bad.begin(), bad.size(), "root", FVM_SWF_IMPORT_MUTE_ROOT_STREAMS, &clip) ==
              FVM_INVALID_ARGUMENT &&
          !clip))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_movieclip_load_swf_ex(c, good.begin(), good.size(), "root", FVM_SWF_IMPORT_MUTE_ROOT_STREAMS, &clip) ==
              FVM_OK &&
          clip))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_gc_pin(c, clip) == FVM_OK && fvm_movieclip_advance(c, clip, 1) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_gc_step(c, 0) == FVM_OK && fvm_movieclip_advance(c, clip, 1) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_gc_unpin(c, clip) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_load_memory(c, bad.begin(), bad.size()) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_movieclip_load_swf_ex(c, bad.begin(), bad.size(), "bad", FVM_SWF_IMPORT_MUTE_ROOT_STREAMS, &clip) ==
              FVM_INVALID_ARGUMENT &&
          !clip))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_load_memory(c, nested.begin(), nested.size()) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    unsigned int samples = 0;
    unsigned long stream_id = 1;
    int present = 0;
    if (fvm_movieclip_load_swf_ex(c, nested.begin(), nested.size(), "nested", FVM_SWF_IMPORT_MUTE_ROOT_STREAMS,
                                 &clip) != FVM_OK || !clip ||
        fvm_clip_pcm_stream_id(c, clip, &stream_id) != FVM_OK || stream_id != 0 ||
        fvm_clip_pcm_sprite_streams(clip, &present) != FVM_OK || !present ||
        fvm_gc_pin(c, clip) != FVM_OK || fvm_script_sound_set_streaming_callback(c, capture, &samples) != FVM_OK ||
        fvm_movieclip_advance(c, clip, 1) != FVM_OK || samples != 1)
    {
        fprintf(stderr, "%s:%d: child PCM was not preserved independently of muted root (%u samples)\n",
                __FILE__, __LINE__, samples);
        exit(EXIT_FAILURE);
    }
    fvm_gc_unpin(c, clip);
    Bytes bad_child = source(false, true, true);
    if (fvm_load_memory(c, bad_child.begin(), bad_child.size()) != FVM_OK ||
        fvm_movieclip_load_swf_ex(c, bad_child.begin(), bad_child.size(), "bad_child",
                                 FVM_SWF_IMPORT_MUTE_ROOT_STREAMS, &clip) != FVM_INVALID_ARGUMENT || clip)
    {
        fprintf(stderr, "%s:%d: malformed child PCM bypassed strict import\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_script_sound_set_streaming_callback(c, 0, 0);
    fvm_context_destroy(c);
    fvm_runtime_destroy(r);
    return 0;
}
