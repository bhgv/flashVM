/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise indexed returns, relocated Vector storage and exact side exits.
 * RU: Проверить возвраты с индексами, перенос буфера Vector и точные боковые выходы.
 */


/* EN: Build a Vector.<Number> of length one and expose it in the first
 * script slot. The method copies its receiver twice and alternates between
 * two update paths. With rounds, warm up once before the timed calls.
 * RU: Создать Vector.<Number> длины один в первом слоте скрипта. Метод
 * дважды копирует получателя и чередует два пути обновления. При ненулевом
 * rounds выполнить один прогрев перед измеряемыми вызовами. */
Bytes indexed_vector_movie(unsigned long visits, unsigned long rounds)
{
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 0, 7};
    Bytes abc(pools, pools + sizeof(pools));
    string(abc, "trace");
    string(abc, "Vector");
    string(abc, "__AS3__.vec");
    string(abc, "Number");
    string(abc, "watched");
    string(abc, "start");
    const unsigned char tables[] = {
        3, 0x16, 0, 0x16, 3, 2, 1, 1,
        7, 7, 1, 1, 7, 2, 2, 0x1b, 1, 7, 1, 4, 0x1d, 2, 1, 4, 7, 1, 5,
        2, 0, 0, 0, 0, 2, 4, 5, 4, 0, 0,
        0, 0, 1, 0, 1, 6, 0, 1, 5, 0, 2
    };
    append(abc, tables);
    const unsigned char make[] = {0xd0, 0x30, 0x60, 5, 0x24, 1, 0x27, 0x42, 2, 0xd5, 0xd0, 0xd1, 0x61, 6};
    Bytes entry(make, make + sizeof(make));
    const unsigned char inputs[] = {0xd0, 0xd1, 0x25};
    Bytes call(inputs, inputs + sizeof(inputs));
    u30(call, visits);
    const unsigned char invoke[] = {0x44, 1, 2};
    append(call, invoke);
    for (size_t i = 0; i < rounds; ++i)
    {
        entry.insert(entry.end(), call.begin(), call.end());
        entry.push_back(0x29);
        if (!i)
        {
            const unsigned char start[] = {0x5d, 1, 0x2c, 6, 0x4f, 1, 1};
            append(entry, start);
        }
    }
    const unsigned char trace[] = {0x5d, 1};
    const unsigned char done[] = {0x4f, 1, 1, 0x47};
    append(entry, trace);
    entry.insert(entry.end(), call.begin(), call.end());
    append(entry, done);
    body(abc, 0, 4, 2, 0, 1, &entry[0], entry.size());

    const unsigned char setup[] = {0xd0, 0x30, 0xd1, 0xd7, 0xd3, 0x63, 4};
    Bytes code(setup, setup + sizeof(setup));
    const size_t head = code.size();
    const unsigned char test[] = {0xd2, 0x24, 1, 0xa8};
    append(code, test);
    const size_t odd = branch(code, 0x11);
    const unsigned char even_update[] = {0x62, 4, 0x24, 0, 0xd3, 0x24, 0, 0x66, 3, 0x24, 1, 0xa0, 0x61, 3};
    append(code, even_update);
    const size_t skip = branch(code, 0x10);
    link(code, odd, code.size());
    const unsigned char odd_update[] = {0xd3, 0x24, 0, 0x62, 4, 0x24, 0, 0x66, 3, 0x24, 3, 0xa0, 0x61, 3};
    append(code, odd_update);
    link(code, skip, code.size());
    const unsigned char advance[] = {0xc3, 2, 0xd2, 0x24, 0};
    append(code, advance);
    link(code, branch(code, 0x17), head);
    const unsigned char result[] = {0x62, 4, 0x24, 0, 0x66, 3, 0x48};
    append(code, result);
    body(abc, 1, 4, 5, 0, 1, &code[0], code.size());
    return movie(abc, 0, false, 10);
}


/* [GC:] EN: Record published work and a single owner mutation.
 * RU: Запомнить опубликованную работу и однократное изменение владельцем. */
struct IndexedVectorProbe
{
    GeneralReturnProbe work; /* Work observed at native boundaries. */
    bool shrink;             /* Remove the element after moving its storage. */
    bool changed;            /* The owner has invalidated the old view. */
};


/* [GC:] EN: Move the element buffer after the first work quantum. An
 * unchanged length must expose the new value. Shrinking forces ABC to raise
 * the ordinary index error. Never read the stale address.
 * RU: Переместить буфер после первого кванта. При прежней длине должно быть
 * видно новое число. Сокращение длины передаёт ошибку индекса в ABC.
 * Не читать по старому адресу. */
FVM_Result change_indexed_vector(void *data, bool &pause)
{
    IndexedVectorProbe &probe = *static_cast<IndexedVectorProbe *>(data);
    const FVM_Result status = observe_general_return(&probe.work, pause);
    FVM_Context &context = *probe.work.context;
    if (status != FVM_OK || probe.changed || context.avm1_steps < FVM_AVM2_REGISTER_POLL_WORK)
    {
        return status;
    }
    FVM_AVM2Movie *const movie = fvm_avm2_domain_plan(context.avm2_calling_movie);
    if (!movie || movie->entries.empty() || movie->entries[0].state.values.size() <= 1)
    {
        return FVM_ERROR;
    }
    fvm_avm2::VectorValue *const vector = fvm_avm2::vector_value(&context, movie->entries[0].state.values[1]);
    if (!vector || vector->elements.size() != 1)
    {
        return FVM_ERROR;
    }
    vector->elements.reserve(vector->elements.capacity() + 1);
    if (probe.shrink)
    {
        vector->elements.resize(0);
    }
    else
    {
        vector->elements.set_number(0, vector->elements[0].number + 100);
    }
    probe.changed = true;
    return FVM_OK;
}


/* EN: Observe a running script without arming a source stop.
 * RU: Наблюдать исполнение скрипта без остановки на строке. */
FVM_Result install_vector_probe(FVM_Context *context, void *data)
{
    static_cast<IndexedVectorProbe *>(data)->work.context = context;
    fvm_debug_set_checkpoint_probe(context, change_indexed_vector, data);
    return FVM_OK;
}


/* EN: Verify exact cutoffs, checkpoint rebinding, bounds failure and
 * cancellation. With require, also demand actual full native passages.
 * RU: Сверить точные отсечки, повторную привязку, выход за границу и
 * отмену. При require также потребовать реальные полные машинные порции. */
bool verify_indexed_vector(bool require)
{
    const Bytes small = indexed_vector_movie(3, 0);
    const Outcome base = play(small, Modes[0], 0);
    if (base.status != FVM_OK || base.lines != std::vector<std::string>(1, "7"))
    {
        std::fprintf(stderr, "indexed vector setup status %d work %lu\n", base.status, base.work);
        return false;
    }
    for (unsigned long limit = 0; limit <= base.work; ++limit)
    {
        const Outcome ref = limit ? play(small, Modes[0], limit) : base;
        for (size_t i = 1; i < sizeof(Modes) / sizeof(*Modes); ++i)
        {
            const Outcome out = play(small, Modes[i], limit);
            if (!general_same_outcome(ref, out) || (require && !limit && i == 2 && out.regions != 1))
            {
                std::fprintf(stderr, "indexed vector limit %lu mode %d work %lu/%lu regions %lu\n",
                    limit, Modes[i], out.work, ref.work, out.regions);
                return false;
            }
        }
    }
    const Bytes large = indexed_vector_movie(1600, 0);
    const Outcome complete = play(large, Modes[0], 0);
    const Outcome compiled = play(large, Modes[2], 0);
    if (complete.status != FVM_OK || complete.lines != std::vector<std::string>(1, "3200") ||
        !general_same_outcome(complete, compiled))
    {
        std::fprintf(stderr, "indexed vector long run work %lu/%lu\n", compiled.work, complete.work);
        return false;
    }
    if (!require && !compiled.regions)
    {
        /* EN: Relocation targets the native borrow only.
         * RU: Перенос буфера проверяет именно машинное заимствование. */
        return true;
    }
    for (size_t i = 0; i < 3; ++i)
    {
        IndexedVectorProbe probe = IndexedVectorProbe();
        probe.shrink = i == 1;
        probe.work.cancel_at = i == 2 ? GeneralReturnRequest : 0;
        const Outcome out = play(large, Modes[2], 0, install_vector_probe, &probe);
        const bool ok = i == 0 ? out.status == FVM_OK && out.work == complete.work &&
            out.lines == std::vector<std::string>(1, "3300") :
            i == 1 ? out.status == FVM_EXCEPTION && out.error == FVM_AVM2_VECTOR_INDEX_ERROR && out.lines.empty() :
            out.status != FVM_OK && out.work == probe.work.canceled && out.work >= GeneralReturnRequest;
        if (!ok || (i != 2 && !probe.changed) || (require && !full_general_doses(probe.work, i == 1 ? 1 : 2)))
        {
            std::fprintf(stderr, "indexed vector mode %d status %d error %.0f work %lu regions %lu changed %d result %s\n",
                static_cast<int>(i), out.status, out.error, out.work, out.regions, probe.changed,
                out.lines.empty() ? "" : out.lines.back().c_str());
            return false;
        }
    }
    return true;
}


/* EN: Both calls change the field. The first call and array update must
 * survive the failed read. The second call must not be charged early.
 * RU: Оба вызова меняют поле. Первый вызов и запись массива должны
 * сохраниться при отказе чтения. Второй вызов нельзя учитывать заранее. */
bool verify_indexed_calls(bool require)
{
    const unsigned char setup[] = {0xd0, 0x30, 0xd2, 0x63, 4};
    const unsigned char call[] = {0xd0, 0x24, 1, 0x4f, 6, 1};
    const unsigned char store[] = {0x62, 4, 0x24, 0, 0xd2, 0x24, 0, 0x66, 10, 0x24, 1, 0xa0, 0x61, 10};
    const unsigned char read[] = {0x62, 4, 0x24, 0, 0x66, 10, 0x63, 5,
        0x62, 5, 0x62, 4, 0xd3, 0x24, 0, 0xc5, 0x66, 10, 0x73, 0xa0, 0x63, 5};
    const unsigned char result[] = {0x62, 5, 0xd0, 0x6c, 1, 0xa0, 0x48};
    Bytes code(setup, setup + sizeof(setup));
    append(code, call);
    append(code, store);
    append(code, read);
    append(code, call);
    append(code, result);
    for (unsigned char key = 0; key < 2; ++key)
    {
        for (size_t route = 0; route < 2; ++route)
        {
            const SlicedFieldWrite shape = route ? SlicedBranchCall : SlicedLinearCall;
            const Bytes swf = sliced_field_movie(shape, true, key, 0, &code, true);
            const Outcome ref = play(swf, Modes[0], 0);
            std::vector<std::string> expected(3, route ? "14" : "12");
            expected[0] = route ? (key ? "20" : "26") : (key ? "18" : "24");
            for (size_t i = 1; i < sizeof(Modes) / sizeof(*Modes); ++i)
            {
                const Outcome out = play(swf, Modes[i], 0);
                const unsigned long frames = key ? 5 : 4;
                if (ref.status != FVM_OK || ref.lines != expected || !general_same_outcome(ref, out) ||
                    (require && i == 2 && (out.native - out.regions != frames || !out.regions)))
                {
                    std::fprintf(stderr, "indexed call route %d key %d mode %d status %d/%d work %lu/%lu "
                        "native %lu regions %lu result %s/%s\n", static_cast<int>(route), key, Modes[i],
                        out.status, ref.status, out.work, ref.work, out.native, out.regions,
                        out.lines.empty() ? "" : out.lines.front().c_str(),
                        ref.lines.empty() ? "" : ref.lines.front().c_str());
                    return false;
                }
            }
        }
    }
    return true;
}
