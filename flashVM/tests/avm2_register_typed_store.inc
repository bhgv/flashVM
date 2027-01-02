/* Copyright (c) 2027 bhgv
 * EN: Verify exact effects when a dynamic result reaches a typed local store.
 * RU: Сверять точные эффекты при записи динамического результата в типизированный слот.
 */

/* EN: Compare the admitted Number path and a guard miss requiring string
 * conversion. The dynamic method must update its field exactly once.
 * RU: Сверить путь Number и отказ с приведением к строке. Динамический
 * метод должен изменить поле ровно один раз. */
bool verify_typed_store(bool require)
{
    const unsigned char body_code[] = {0xd0, 0x30, 0xd0, 0x2a, 0x66, 5, 0xd1, 0xa0, 0x61, 5, 0xd0, 0x66, 5, 0x48};
    const Bytes bump(body_code, body_code + sizeof(body_code));
    for (unsigned int guarded = 0; guarded < 2; ++guarded)
    {
        const unsigned char call[] = {0xd0, 0x30, 0xd0, 0x63, 5, 0x62, 5, 0x24, 2, 0x46, 6, 1};
        Bytes run(call, call + sizeof(call));
        if (guarded)
        {
            run.push_back(0x85);
        }
        else
        {
            const unsigned char number[] = {0x80, 4};
            append(run, number);
        }
        const unsigned char sink[] = {0x63, 4, 0x62, 4, 0x48};
        append(run, sink);
        const Bytes swf = sliced_field_movie(SlicedLinearCall, false, 1, 0, &run, false, &bump, 6);
        const Outcome base = play(swf, Modes[0], 0);
        const Outcome native = play(swf, Modes[2], 0);
        const char *const expected[] = {"12", "12", "20"};
        if (base.status != FVM_OK || base.lines != std::vector<std::string>(expected, expected + 3) ||
            !general_same_outcome(base, native) || (require && native.regions != (guarded ? 2u : 3u)))
        {
            std::fprintf(stderr, "typed store guarded %u work %lu/%lu regions %lu\n",
                guarded, native.work, base.work, native.regions);
            return false;
        }
        for (unsigned long limit = 1; limit <= base.work; ++limit)
        {
            const Outcome ref = play(swf, Modes[0], limit);
            if (!general_same_outcome(ref, play(swf, Modes[1], limit)) ||
                !general_same_outcome(ref, play(swf, Modes[2], limit)))
            {
                std::fprintf(stderr, "typed store guarded %u cutoff %lu\n", guarded, limit);
                return false;
            }
        }
    }
    return true;
}
