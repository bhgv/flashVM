/* Copyright (c) 2027 bhgv
 * EN: Emit and serialize the ABI for a verified native region.
 * RU: Выпускать машинный участок и сохранять его проверенные описания обмена.
 */


/* EN: Own one emitted region and store the data needed by its guarded entry.
 * RU: Удержать выпущенный участок и записать данные, необходимые для проверок на входе. */
void emit_register_region(RegisterLowering &state, FVM_JitCode &parent, RegisterLoopGate &gate,
                 size_t first, size_t exit, size_t &available_actions, size_t &code_left)
{
    RegisterLoop &loop = state.loop;
    fvm_detail::vector<unsigned int> resume_pcs;
    for (size_t i = 0; i < loop.index_exits.size(); ++i)
    {
        const unsigned int pc = static_cast<unsigned int>(loop.index_exits[i].pc);
        /* EN: A miss at entry falls through to the original instruction. A
         * route to first would retry the same gate without guest progress.
         * RU: При отказе на входе выполняется исходная команда. Переход на
         * first повторил бы вход в участок без выполнения гостевых команд. */
        if (pc != first && (resume_pcs.empty() || resume_pcs.back() != pc))
        {
            resume_pcs.push_back(pc);
        }
    }
    if (!loop.blocks.empty() && loop.blocks[0].resume_pc)
    {
        resume_pcs.push_back(loop.blocks[0].resume_pc);
    }
    for (size_t i = 1; i < loop.slices.size(); ++i)
    {
        if (loop.slices[i].work)
        {
            resume_pcs.push_back(loop.slices[i].pc);
        }
    }
    for (size_t i = 0; i < loop.nested_exits.size(); ++i)
    {
        const unsigned int pc = static_cast<unsigned int>(loop.nested_exits[i].next);
        if (pc != exit && std::find(resume_pcs.begin(), resume_pcs.end(), pc) == resume_pcs.end())
        {
            resume_pcs.push_back(pc);
        }
    }
    const size_t resumes = resume_pcs.size();
    if (resumes >= available_actions)
    {
        return;
    }
    if (!loop.sliced)
    {
        prepare_register_fields(loop);
    }
    if (loop.binary64)
    {
        assign_word_homes(loop);
        if (loop.sliced)
        {
            propagate_sliced_words(state);
            forward_sliced_locals(loop);
        }
    }
    fold_word_literals(loop);
    const size_t child_index = parent.blocks.size();
    parent.blocks.push_back(FVM_JitBlock(0, first));
    FVM_JitCode *child = new FVM_JitCode;
    parent.blocks.back().code = child;
    const bool deferred_calls = loop.once && !loop.sliced && !loop.calls.empty() && resumes == 0 && !loop.indexed &&
        loop.fields.empty() && loop.borrows.empty() && loop.texts.empty() && !loop.unary && !loop.binary;
    const RegisterClassVersion general = RegisterClassVersion();
    RegisterLoopHeader header = {exit, loop.maximum_work, 0, loop.homes.size(), loop.binary64,
                                 loop.fields.size(), loop.field_uses.size(), loop.calls.size(), loop.inline_labels ? 1 : loop.inline_work,
                                 loop.inline_bytes, loop.inline_depth, loop.borrows.size(),
                                 !loop.blocks.empty(), loop.once, loop.unary || loop.binary, deferred_calls,
                                 loop.returns, loop.return_cell, loop.texts.size(),
                                 !loop.inline_cycles.empty(), loop.count_ranges.size(), loop.work_expressions.size(),
                                 0, 0, loop.indexed, 0, 0, loop.sliced, 0, state.forward_receivers != 0,
                                 !state.receiver_choices.empty(), state.specialization ? *state.specialization : general, 0, 0};
    /* EN: Verification appends marks in body order. An inherited line has no stop
     * at this opcode. A debugfile change may clear the source before the region ends.
     * RU: Верификатор добавляет метки по порядку тела. Наследование строки не создаёт
     * точки остановки на команде. Смена файла может обнулить источник до конца участка. */
    for (size_t pc = first; pc < exit; ++pc)
    {
        const Instruction &ins = state.movie.instructions[state.method.first + pc];
        if (ins.source && state.movie.source_locations[ins.source - 1].offset == ins.offset)
        {
            if (!header.first_mark)
            {
                header.first_mark = ins.source;
            }
            header.last_mark = ins.source;
        }
    }
    const bool emitted = loop.binary64 ? emit_number_loop(loop, *child, header.words, code_left) :
        emit_register_loop(loop, *child, header.words, code_left);
    if (!emitted)
    {
        delete child;
        parent.blocks.pop_back();
        return;
    }
    code_left -= child->bytes;
    available_actions -= resumes + 1;
    const size_t homes = loop.homes.size() * sizeof(RegisterHome);
    const size_t fields = loop.fields.size() * sizeof(RegisterField);
    const size_t uses = loop.field_uses.size() * sizeof(RegisterFieldUse);
    const size_t calls = loop.calls.size() * sizeof(RegisterCall);
    const size_t borrows = loop.borrows.size() * sizeof(RegisterBorrow);
    const size_t texts = loop.texts.size() * sizeof(RegisterText);
    const size_t ranges = loop.count_ranges.size() * sizeof(RegisterCountRange);
    const size_t prices = loop.work_expressions.size() * sizeof(RegisterWorkExpression);
    const size_t fixed = sizeof(header) + homes + fields + uses + calls + borrows + texts;
    fvm_detail::vector<RegisterPublication> publication_map;
    register_publications(loop, publication_map);
    const size_t publication_offset = fixed + ranges + prices;
    const size_t publications = publication_map.size() * sizeof(RegisterPublication);
    const size_t nested_offset = publication_offset + publications;
    const size_t exits = loop.nested_exits.size() * sizeof(RegisterNestedExit);
    const size_t nested_locals = loop.nested_locals.size() * sizeof(RegisterNestedLocal);
    const size_t resume_offset = nested_offset + exits + nested_locals;
    header.publication_offset = static_cast<unsigned int>(publication_offset);
    header.publications = static_cast<unsigned int>(publication_map.size());
    header.nested_offset = static_cast<unsigned int>(nested_offset);
    header.nested_exits = static_cast<unsigned int>(loop.nested_exits.size());
    child->source.resize(resume_offset + resumes * sizeof(unsigned int));
    unsigned char *const source = child->source.begin();
    std::memcpy(source, &header, sizeof(header));
    if (homes)
    {
        std::memcpy(source + sizeof(header), loop.homes.begin(), homes);
    }
    if (fields)
    {
        std::memcpy(source + sizeof(header) + homes, loop.fields.begin(), fields);
    }
    if (uses)
    {
        std::memcpy(source + sizeof(header) + homes + fields, loop.field_uses.begin(), uses);
    }
    if (calls)
    {
        std::memcpy(source + sizeof(header) + homes + fields + uses, loop.calls.begin(), calls);
    }
    if (borrows)
    {
        std::memcpy(source + sizeof(header) + homes + fields + uses + calls, loop.borrows.begin(), borrows);
    }
    if (texts)
    {
        std::memcpy(source + sizeof(header) + homes + fields + uses + calls + borrows, loop.texts.begin(), texts);
    }
    if (ranges)
    {
        std::memcpy(source + fixed, loop.count_ranges.begin(), ranges);
    }
    if (prices)
    {
        std::memcpy(source + fixed + ranges, loop.work_expressions.begin(), prices);
    }
    if (publications)
    {
        std::memcpy(source + publication_offset, publication_map.begin(), publications);
    }
    if (exits)
    {
        std::memcpy(source + nested_offset, loop.nested_exits.begin(), exits);
        std::memcpy(source + nested_offset + exits, loop.nested_locals.begin(), nested_locals);
    }
    if (resumes)
    {
        std::memcpy(source + resume_offset, resume_pcs.begin(), resumes * sizeof(unsigned int));
    }
    gate.resumes = resumes;
    gate.exit = header.exit;
    gate.child = child_index;
    if (!state.specialization && loop.sliced && !loop.calls.empty() && !state.forward_receivers && (loop.returns || !loop.once))
    {
        compile_register_versions(state, *child, gate, first, available_actions, code_left);
    }
}
