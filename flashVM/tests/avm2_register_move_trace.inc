/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise a local transfer trace across both directions of ABC jump.
 * RU: Проверить трассу локальных пересылок с прямым и обратным переходами ABC.
 */

/* [GC:] EN: Carry a Number beneath two copies of a rooted receiver. The
 * first jump goes to the first copy and the second jumps back to its consumer.
 * RU: Сохранить число под двумя пересылками удерживаемого получателя. Первый
 * переход ведёт к первой пересылке, второй возвращает к её потребителю. */
bool verify_move_trace(bool require)
{
    const unsigned char setup[] = {0xd0, 0x30, 0x24, 10};
    Bytes code(setup, setup + sizeof(setup));
    const size_t first = branch(code, 0x10);
    const size_t consumer = code.size();
    const unsigned char consume[] = {0x62, 4, 0xd7, 0xd3, 0x2b, 0x2b, 0x66, 5, 0xa0, 0x48};
    append(code, consume);
    link(code, first, code.size());
    const unsigned char copy[] = {0xd0, 0x63, 4};
    append(code, copy);
    link(code, branch(code, 0x10), consumer);
    const Bytes swf = sliced_field_movie(SlicedLinearCall, false, 1, 0, &code, false, 0, 5, 0, 2);
    const Outcome base = play(swf, Modes[0], 0);
    const char *const expected[] = {"20", "10", "20"};
    const Outcome native = play(swf, Modes[2], 0);
    const Outcome observed = play(swf, Modes[2], 0, install_source_probe);
    if (base.status != FVM_OK || base.lines != std::vector<std::string>(expected, expected + 3) ||
        !general_same_outcome(base, native) || !general_same_outcome(base, observed) ||
        (require && (native.regions != 1 || observed.regions != 0)))
    {
        std::fprintf(stderr, "move trace status %d/%d/%d work %lu/%lu/%lu regions %lu/%lu\n",
            base.status, native.status, observed.status, base.work, native.work, observed.work,
            native.regions, observed.regions);
        return false;
    }
    for (unsigned long limit = 1; limit <= base.work; ++limit)
    {
        const Outcome ref = play(swf, Modes[0], limit);
        if (!general_same_outcome(ref, play(swf, Modes[1], limit)) ||
            !general_same_outcome(ref, play(swf, Modes[2], limit)))
        {
            std::fprintf(stderr, "move trace cutoff %lu\n", limit);
            return false;
        }
    }
    return true;
}
