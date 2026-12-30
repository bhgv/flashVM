/* Copyright (c) 2026 bhgv
 * EN: Source-only sprite PCM integration; real timeline, mixer and worker double.
 * RU: Исходный PCM спрайта; настоящая шкала, микшер и двойник worker.
 */


/* [GC:] EN: Check play/stop, navigation, contiguous PCM and detach on the owner.
 * RU: Проверить play/stop, навигацию, смежный PCM и удаление у владельца. */
static void child_suite(FVM_ExecutionMode mode)
{
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_StyxRpcPlayback p = {0};
    FVM_PairedAudio a = {0};
    FVM_Value child, frame;
    char *args[] = {"dev/queue", "44100", "1"};
    unsigned i;
    CHECK(fvm_paired_audio_parse(&a.source, args));
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK);
    load_child_movie(runtime, &p, mode);
    CHECK(poll(&a, &p) == -1);
    first_frame(&a, &p);
    CHECK(fvm_object_get(p.context, p.root, "child", &child) == FVM_OK && child.type == FVM_VALUE_OBJECT);
    ready();
    poll(&a, &p);
    complete(FVM_STYX_QUEUE_RESUME, FVM_OK, 0, 0);
    poll(&a, &p);
    expect_block(1);
    invoke(p.context, child.object, "stop", 0, NULL);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 0, 0);
    CHECK(poll(&a, &p) == -1 && a.mixed_frames == 8);
    CHECK(fvm_gc_step(p.context, 0) == FVM_OK);
    invoke(p.context, child.object, "play", 0, NULL);
    poll(&a, &p);
    expect_block(9);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 0, 0);
    CHECK(poll(&a, &p) == -1);
    CHECK(fvm_movieclip_advance(p.context, p.root, 1) == FVM_OK);
    poll(&a, &p);
    expect_block(17);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 0, 0);
    CHECK(poll(&a, &p) == -1);
    /* EN: Goto selects without emitting PCM before the next entered frame.
     * RU: Goto выбирает кадр без PCM до нового входа в кадр. */
    fvm_value_number(&frame, 1);
    invoke(p.context, child.object, "gotoAndPlay", 1, &frame);
    CHECK(poll(&a, &p) == -1);
    CHECK(fvm_movieclip_advance(p.context, child.object, 1) == FVM_OK);
    poll(&a, &p);
    expect_block(1);
    /* EN: Root removes the sprite while eight more frames still remain.
     * RU: Корень удаляет спрайт при наличии ещё восьми кадров PCM. */
    CHECK(fvm_movieclip_advance(p.context, p.root, 1) == FVM_OK);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 0, 0);
    CHECK(poll(&a, &p) == -1 && a.mixed_frames == 32);
    for (i = 0; i < FVM_SWF_SOUND_MIXER_MAX_VOICES; ++i)
    {
        CHECK(!a.children[i].clip);
    }
    CHECK(fvm_gc_step(p.context, 0) == FVM_OK);
    fvm_context_destroy(p.context);
    fvm_paired_audio_cancel(&a);
    closed();
    fvm_paired_audio_destroy(&a);
    fvm_runtime_destroy(runtime);
}


/* [GC:] EN: Cancel an open sprite run without restarting it on the next block.
 * RU: Отменить открытый поток спрайта без перезапуска на следующем блоке. */
static void child_stop_suite(FVM_ExecutionMode mode)
{
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_StyxRpcPlayback p = {0};
    FVM_PairedAudio a = {0};
    FVM_Value child, frame;
    char *args[] = {"dev/queue", "44100", "1"};
    CHECK(fvm_paired_audio_parse(&a.source, args));
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK);
    load_child_movie(runtime, &p, mode);
    CHECK(poll(&a, &p) == -1);
    first_frame(&a, &p);
    ready();
    poll(&a, &p);
    complete(FVM_STYX_QUEUE_RESUME, FVM_OK, 0, 0);
    poll(&a, &p);
    expect_block(1);
    CHECK(fvm_object_get(p.context, p.root, "child", &child) == FVM_OK && child.type == FVM_VALUE_OBJECT);
    CHECK(fvm_audio_stop_all(p.context) == FVM_OK);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 8, 0);
    poll(&a, &p);
    complete(FVM_STYX_QUEUE_CLEAR, FVM_OK, 0, 0);
    CHECK(poll(&a, &p) == -1 && !a.mixed_frames);
    CHECK(fvm_movieclip_advance(p.context, p.root, 1) == FVM_OK);
    CHECK(poll(&a, &p) == -1 && !a.mixed_frames);
    fvm_value_number(&frame, 1);
    invoke(p.context, child.object, "gotoAndPlay", 1, &frame);
    CHECK(fvm_movieclip_advance(p.context, child.object, 1) == FVM_OK);
    poll(&a, &p);
    expect_block(1);
    fvm_context_destroy(p.context);
    fvm_paired_audio_cancel(&a);
    closed();
    fvm_paired_audio_destroy(&a);
    fvm_runtime_destroy(runtime);
}
