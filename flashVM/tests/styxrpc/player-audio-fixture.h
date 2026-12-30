/* Copyright (c) 2026 bhgv
 * EN: Shared source-only PCM ramp and sound linkage fixture.
 * RU: Общий исходник PCM-образцов и связи Sound.
 */
#ifndef FVM_TEST_PAIRED_AUDIO_FIXTURE_H
#define FVM_TEST_PAIRED_AUDIO_FIXTURE_H
#include "flashvm/movieclip.h"
#include "flashvm/swf.h"
#include "flashvm/standard.h"
#include <stdlib.h>
#include <string.h>

/* EN: Build a one-frame source-only SWF containing 16 ramp samples and a
 * duplicate SyncNoMultiple event. No external asset or codec.
 * RU: Собрать однокадровый SWF из 16 отсчётов и повтора SyncNoMultiple.
 * Без внешнего ресурса или кодека. */
static void load_audio_movie(FVM_Runtime *runtime, FVM_StyxRpcPlayback *p, FVM_ExecutionMode mode)
{
    unsigned char swf[] = {
        'F','W','S',8, 67,0,0,0, 8,0, 0,12, 1,0,
        0xa7,0x03, 7,0,0x3e, 16,0,0,0,
        0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0,
        0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0,
        0x0b,0x0e, 1,0,7,0,'l','i','n','k','e','d',0,
        0xc3,0x03,7,0,0, 0xc3,0x03,7,0,16, 0x40,0, 0,0
    };
    unsigned i;
    swf[4] = sizeof(swf);
    for (i = 0; i < 16; ++i)
    {
        swf[23 + 2*i] = (unsigned char)(i + 1);
        swf[24 + 2*i] = 4;
    }
    CHECK(fvm_context_create(runtime, &p->context) == FVM_OK);
    CHECK(fvm_execution_set_mode(p->context, mode, 0) == FVM_OK);
    CHECK(fvm_load_memory(p->context, swf, sizeof(swf)) == FVM_OK);
    CHECK(fvm_standard_install(p->context) == FVM_OK);
    CHECK(fvm_swf_root(p->context, &p->root) == FVM_OK);
    ++p->scene_epoch;
    p->state = PLAYBACK_READY;
}

/* [GC:] EN: Construct a three-frame root containing a three-frame PCM sprite.
 * The root removes the child on frame three. Return the new movie in p.
 * RU: Создать трёхкадровый корень со спрайтом PCM; в третьем кадре корень
 * удаляет спрайт. Вернуть новый фильм в p. */
static void load_child_movie(FVM_Runtime *runtime, FVM_StyxRpcPlayback *p, FVM_ExecutionMode mode)
{
    unsigned char swf[] = {
        'F','W','S',8, 0,0,0,0, 8,0, 0,12, 3,0,
        0xff,0x09, 88,0,0,0, 7,0, 3,0,
        0x44,0x0b, 12,0x3e, 16,0,
        0xe0,0x04, /* SoundStreamBlock, 16 S16LE samples. */
        1,4, 2,4, 3,4, 4,4, 5,4, 6,4, 7,4, 8,4,
        9,4, 10,4, 11,4, 12,4, 13,4, 14,4, 15,4, 16,4,
        0x40,0,
        0xd0,0x04, 17,4, 18,4, 19,4, 20,4, 21,4, 22,4, 23,4, 24,4,
        0x40,0,
        0xd0,0x04, 25,4, 26,4, 27,4, 28,4, 29,4, 30,4, 31,4, 32,4,
        0x40,0, 0,0,
        0x8c,0x06, 0x26, 1,0, 7,0, 0, 'c','h','i','l','d',0,
        0x40,0, 0x40,0,
        0x02,0x07, 1,0, 0x40,0, 0,0
    };
    swf[4] = sizeof(swf);
    CHECK(fvm_context_create(runtime, &p->context) == FVM_OK);
    CHECK(fvm_execution_set_mode(p->context, mode, 0) == FVM_OK);
    CHECK(fvm_load_memory(p->context, swf, sizeof(swf)) == FVM_OK);
    CHECK(fvm_standard_install(p->context) == FVM_OK);
    CHECK(fvm_swf_root(p->context, &p->root) == FVM_OK);
    ++p->scene_epoch;
    p->state = PLAYBACK_READY;
}


/* EN: Allocate a canonical root timeline with 16/8/8 PCM samples per frame.
 * Caller transfers the malloc allocation to playback_start_local.
 * RU: Выделить каноническую шкалу корня, 16/8/8 PCM-отсчётов по кадрам.
 * Вызвавший передаёт память malloc в playback_start_local. */
static unsigned char *root_pcm_movie(size_t *size, int malformed)
{
    unsigned char swf[] = {
        'F','W','S',8, 0,0,0,0, 8,0, 0,12, 3,0,
        0x44,0x0b, 12,0x3e, 16,0,
        0xe0,0x04, 1,4, 2,4, 3,4, 4,4, 5,4, 6,4, 7,4, 8,4,
        9,4, 10,4, 11,4, 12,4, 13,4, 14,4, 15,4, 16,4, 0x40,0,
        0xd0,0x04, 17,4, 18,4, 19,4, 20,4, 21,4, 22,4, 23,4, 24,4, 0x40,0,
        0xd0,0x04, 25,4, 26,4, 27,4, 28,4, 29,4, 30,4, 31,4, 32,4, 0x40,0,
        0,0
    };
    unsigned char *out = malloc(sizeof(swf));
    CHECK(out);
    swf[4] = sizeof(swf);
    if (malformed)
    {
        swf[20] = 0xdf; /* Incorrect first block length. */
    }
    memcpy(out, swf, sizeof(swf));
    *size = sizeof(swf);
    return out;
}

#endif
