/* Copyright (c) 2027 bhgv
 * EN: Check integer copies and mixed Number uses at wrapping boundaries.
 * RU: Проверить целые копии и смешанные обращения к Number на границах переполнения.
 */


/* EN: Keep the exact Number and its converted word alive together.
 * The loop alternates the source of a copy chain. If fraction is set,
 * one predecessor writes a noninteger and its successors must keep it.
 * RU: Одновременно сохранить точный Number и его целочисленное приведение.
 * Цикл меняет источник цепочки копий. При fraction один из предшественников
 * записывает дробь, которую необходимо сохранить на последующих копиях. */
Bytes sliced_word_movie(bool fraction, bool subtract)
{
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 3};
    Bytes abc(pools, pools + sizeof(pools));
    number(abc, subtract ? -2147483648.0 : 2147483647.0);
    number(abc, fraction ? 1.5 : 1);
    abc.push_back(3);
    string(abc, "trace");
    string(abc, "Number");
    const unsigned char tables[] = {2, 0x16, 0, 0, 3, 7, 1, 1, 7, 1, 2,
        2, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 1, 0, 0, 2};
    append(abc, tables);
    const unsigned char entry[] = {0xd0, 0x30, 0x5d, 1, 0xd0, 0x44, 1, 0, 0x4f, 1, 1, 0x47};
    body(abc, 0, 2, 1, 0, 1, entry, sizeof(entry));
    const unsigned char setup[] = {0xd0, 0x30, 0x24, 2, 0xd5, 0x24, 1, 0xd6};
    Bytes code(setup, setup + sizeof(setup));
    const size_t head = code.size();
    const unsigned char condition[] = {0xd1, 0x24, 1};
    append(code, condition);
    const size_t skip = branch(code, 0x14);
    const unsigned char replace[] = {0x2f, 2, 0xd6};
    append(code, replace);
    link(code, skip, code.size());
    const unsigned char transfer[] = {0xd2, 0xd7, 0xd3, 0x63, 4, 0xc3, 1, 0xd1, 0x24, 0};
    append(code, transfer);
    link(code, branch(code, 0x17), head);
    const unsigned char result[] = {0x2f, 1, 0x62, 4, static_cast<unsigned char>(subtract ? 0xa1 : 0xa0),
        0x2a, 0x73, 0xa0, 0x48}; /* exact + int(exact) */
    append(code, result);
    body(abc, 1, 2, 5, 0, 1, &code[0], code.size());
    return movie(abc, 0);
}


/* EN: Compare both signs and the mixed predecessor in all modes.
 * RU: Сверить оба знака и дробную ветвь во всех режимах. */
bool verify_sliced_words(bool require)
{
    const char *answers[] = {"0", "-2", "0.5", "-2.5"};
    for (size_t scenario = 0; scenario < sizeof(answers) / sizeof(*answers); ++scenario)
    {
        const Bytes swf = sliced_word_movie(scenario >= 2, (scenario & 1) != 0);
        const Outcome ref = play(swf, Modes[0], 0);
        for (size_t i = 1; i < sizeof(Modes) / sizeof(*Modes); ++i)
        {
            const Outcome out = play(swf, Modes[i], 0);
            if (ref.status != FVM_OK || ref.lines != std::vector<std::string>(1, answers[scenario]) ||
                !general_same_outcome(ref, out) || (require && i == 2 && out.regions != 1))
            {
                std::fprintf(stderr, "word copy case %d status %d/%d work %lu/%lu regions %lu result %s/%s\n",
                    static_cast<int>(scenario), out.status, ref.status, out.work, ref.work, out.regions,
                    out.lines.empty() ? "" : out.lines.front().c_str(), ref.lines.empty() ? "" : ref.lines.front().c_str());
                return false;
            }
        }
    }
    return true;
}
