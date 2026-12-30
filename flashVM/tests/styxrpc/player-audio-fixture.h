/* Copyright (c) 2026 bhgv
 * EN: Shared source-only PCM ramp and sound linkage fixture.
 * RU: Общий исходник PCM-образцов и связи Sound.
 */
#ifndef FVM_TEST_PAIRED_AUDIO_FIXTURE_H
#define FVM_TEST_PAIRED_AUDIO_FIXTURE_H
#include "flashvm/movieclip.h"
#include "flashvm/swf.h"
#include "flashvm/standard.h"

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

#endif
