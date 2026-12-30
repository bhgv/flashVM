/* Copyright (c) 2026 bhgv
 * EN: Canonical SWF root PCM through the actual paired playback admission.
 * RU: PCM канонического корня SWF через реальное принятие фильма плеером.
 */


/* [GC:] EN: Exercise explicit root admission, invalid replacement, play/stop
 * and seek across the actual root timeline and acknowledged mixer.
 * RU: Проверить явный допуск корня, плохую замену, play/stop и seek
 * на настоящей шкале корня и подтверждаемом микшере. */
static void root_suite(FVM_ExecutionMode mode)
{
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_StyxRpcPlaybackSpec spec = {0};
    FVM_StyxRpcPlayback *p = NULL;
    FVM_PairedAudio a = {0};
    FVM_Value frame;
    unsigned char *swf;
    size_t size;
    unsigned long epoch;
    char *args[] = {"dev/queue", "44100", "1"};
    CHECK(fvm_paired_audio_parse(&a.source, args));
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK);
    spec.runtime = runtime;
    spec.upload_limit = 4096;
    spec.mode = mode;
    CHECK(fvm_styxrpc_playback_create(&spec, &p) == FVM_OK);
    swf = root_pcm_movie(&size, 0);
    CHECK(!fvm_styxrpc_playback_start_local(p, swf, size) && !p->context);
    p->retain_root_pcm = 1;
    swf = root_pcm_movie(&size, 0);
    CHECK(fvm_styxrpc_playback_start_local(p, swf, size) && p->context);
    epoch = p->scene_epoch;
    swf = root_pcm_movie(&size, 1);
    CHECK(!fvm_styxrpc_playback_start_local(p, swf, size) && p->scene_epoch == epoch);
    CHECK(poll(&a, p) == -1);
    CHECK(fvm_styxrpc_playback_tick(p, 1) == FVM_OK && poll(&a, p) == 10);
    ready();
    poll(&a, p);
    complete(FVM_STYX_QUEUE_RESUME, FVM_OK, 0, 0);
    poll(&a, p);
    expect_block(1);
    invoke(p->context, p->root, "stop", 0, NULL);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 0, 0);
    CHECK(poll(&a, p) == -1 && a.mixed_frames == 8);
    invoke(p->context, p->root, "play", 0, NULL);
    poll(&a, p);
    expect_block(9);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 0, 0);
    CHECK(poll(&a, p) == -1);
    CHECK(fvm_styxrpc_playback_tick(p, 1) == FVM_OK);
    poll(&a, p);
    expect_block(17);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 0, 0);
    CHECK(poll(&a, p) == -1);
    fvm_value_number(&frame, 3);
    invoke(p->context, p->root, "gotoAndPlay", 1, &frame);
    CHECK(poll(&a, p) == -1);
    CHECK(fvm_styxrpc_playback_tick(p, 1) == FVM_OK);
    poll(&a, p);
    expect_block(25);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 0, 0);
    CHECK(poll(&a, p) == -1);
    /* EN: Ordinary loop must restart the first block, not append to sealed PCM.
     * RU: Обычный цикл заново начинает первый блок, не пополняет закрытый PCM. */
    CHECK(fvm_styxrpc_playback_tick(p, 1) == FVM_OK);
    poll(&a, p);
    expect_block(1);
    fvm_paired_audio_cancel(&a);
    closed();
    fvm_styxrpc_playback_destroy(p);
    fvm_paired_audio_destroy(&a);
    fvm_runtime_destroy(runtime);
}
