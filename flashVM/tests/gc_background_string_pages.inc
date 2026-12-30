/* Copyright (c) 2026 bhgv
 * EN: Check that compacted string arenas preserve immutable snapshots.
 * RU: Проверить сохранность неизменяемых снимков после уплотнения строк.
 */


/* [GC:] EN: Verify that branching after rollback cannot overwrite an older
 * view. Keep the records of both branches past destruction of their writer.
 * RU: Убедиться, что запись после отката не меняет старый снимок. Прочитать
 * записи обеих ветвей после уничтожения владельца. */
bool string_pages()
{
    char bytes[] = "abc";
    FVM_GCStringPages prior, latest, compacted;
    {
        FVM_GCStringPages writer;
        for (size_t i = 0; i < 95; ++i)
        {
            writer.append(bytes, 3);
        }
        if (writer.size() != 95)
        {
            return writer.size() == static_cast<size_t>(-1);
        }
        FVM_GCStringPages checkpoint(writer);
        writer.append(bytes + 1, 2);
        FVM_GCStringPages first_branch(writer);
        first_branch.swap(prior);
        for (size_t i = 0; i < 80; ++i)
        {
            writer.append(bytes + 1, 2);
        }
        FVM_GCStringPages prefix(writer, 95);
        prefix.append(bytes, 1);
        prefix.swap(compacted);
        writer.swap(checkpoint);
        writer.append(bytes + 2, 1);
        writer.swap(latest);
    }
    fvm_detail::vector<FVM_ContextString> first, second, third;
    FVM_StringGCRanges first_ranges, second_ranges, third_ranges;
    const size_t origin = reinterpret_cast<size_t>(bytes);
    prior.materialize(origin, first_ranges, &first);
    latest.materialize(origin, second_ranges, &second);
    compacted.materialize(origin, third_ranges, &third);
    return first.size() == 96 && second.size() == 96 && third.size() == 96 &&
        first[0].data == bytes && second[64].length == 3 &&
        first[95].data == bytes + 1 && first[95].length == 2 &&
        second[95].data == bytes + 2 && second[95].length == 1 &&
        third[94].length == 3 && third[95].data == bytes && third[95].length == 1 &&
        first_ranges[95].offset == 1 && second_ranges[95].offset == 2 && third_ranges[95].offset == 0;
}
