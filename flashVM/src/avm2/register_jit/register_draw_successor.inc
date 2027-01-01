/* Copyright (c) 2027 bhgv
 * EN: Select a numeric drawing successor on a verified normal loop exit.
 * RU: Выбирать числовое продолжение рисования на штатном выходе цикла.
 */


/* EN: Index the first instruction of each site so that a branch into the
 * middle never picks up a producer that has not run.
 * RU: Выбирать участок по первой команде. Переход внутрь участка не может
 * использовать результаты цикла, который не выполнялся. */
const RegisterDirectSite *draw_at_exit(const fvm_detail::vector<RegisterDirectSite> &sites, size_t exit)
{
    size_t low = 0;
    size_t high = sites.size();
    while (low < high)
    {
        const size_t mid = low + (high - low) / 2;
        if (sites[mid].first < exit)
        {
            low = mid + 1;
        }
        else
        {
            high = mid;
        }
    }
    return low < sites.size() && sites[low].first == exit && sites[low].pen != fvm_pen::None ?
        &sites[low] : 0;
}


/* EN: Map unconditional numeric writes only. A conditional store, a Boolean
 * or an alias of the same slot must use the committed VM frame.
 * RU: Сопоставлять только безусловную запись числа. Условные записи, флаги
 * и другие представления того же слота требуют чтения из кадра VM. */
void draw_map_cells(const unsigned char *homes, size_t count, size_t *cells, bool clear)
{
    for (size_t i = 0; i < count; ++i)
    {
        RegisterHome home;
        std::memcpy(&home, homes + i * sizeof(home), sizeof(home));
        if (home.written && home.source == LocalSource && home.slot != NoRegisterValue)
        {
            cells[home.slot] = clear ? 0 : i + 1;
        }
    }
    if (!clear)
    {
        for (size_t i = 0; i < count; ++i)
        {
            RegisterHome home;
            std::memcpy(&home, homes + i * sizeof(home), sizeof(home));
            if (home.written && home.slot != NoRegisterValue &&
                (home.source == TrueLocalSource || home.source == FalseLocalSource ||
                 home.source == BooleanSource || home.source == IndexAliasSource))
            {
                cells[home.slot] = 0;
            }
        }
    }
}


/* EN: Append another exact continuation after existing bailout targets.
 * RU: Дописать точное продолжение после существующих адресов выхода. */
void append_draw_route(FVM_JitCode &child, RegisterLoopGate &gate, size_t pc)
{
    const unsigned int target = static_cast<unsigned int>(pc);
    const size_t offset = child.source.size();
    child.source.resize(offset + sizeof(target));
    std::memcpy(child.source.begin() + offset, &target, sizeof(target));
    ++gate.resumes;
}


/* [GC:] EN: Specialize a second entry for the edge from the loop. The original
 * entry still reads rooted locals. RX code contains cell offsets only.
 * RU: Создать отдельный вход со стороны цикла. Обычный вход читает локальные
 * корни. В исполняемый код попадают только смещения ячеек. */
void link_draw_successors(const FVM_AVM2Movie &movie, const Method &method, const Instruction *code,
                          fvm_detail::vector<RegisterLoopGate> &gates,
                          const fvm_detail::vector<RegisterDirectSite> &sites, size_t &actions,
                          FVM_JitCode &parent, FVM_JitCode *&group, register_x64::Bytes &bytes)
{
    fvm_detail::vector<size_t> cells;
    for (size_t i = 0; i < gates.size() && actions < FVM_JIT_MAX_ACTIONS; ++i)
    {
        RegisterLoopGate &gate = gates[i];
        if (!gate.exit || gate.exit >= method.length)
        {
            continue;
        }
        const RegisterDirectSite *candidate = draw_at_exit(sites, gate.exit);
        if (!candidate || (candidate->branch && actions + 1 >= FVM_JIT_MAX_ACTIONS))
        {
            continue;
        }
        FVM_JitCode &child = *parent.blocks[gate.child].code;
        RegisterLoopHeader header;
        std::memcpy(&header, child.source.begin(), sizeof(header));
        if (header.returns || header.sliced || header.once || !header.homes)
        {
            continue;
        }
        size_t ends[FVM_GRAPHICS_NUMERIC_SLOTS];
        RegisterDirectSite site = *candidate;
        const size_t receiver = draw_arguments(movie, code, site.call, site.pen, ends);
        if (receiver == site.call)
        {
            continue;
        }
        if (cells.empty())
        {
            cells.resize(method.locals);
            std::memset(cells.begin(), 0, method.locals * sizeof(size_t));
        }
        const unsigned char *homes = child.source.begin() + sizeof(header);
        draw_map_cells(homes, header.homes, cells.begin(), false);
        DrawLoopInputs inputs = {cells.begin(), homes, header.binary64, false};
        const bool linked = record_draw_leaf(parent, group, bytes, code, site, receiver, ends, &inputs);
        draw_map_cells(homes, header.homes, cells.begin(), true);
        if (linked)
        {
            header.draw = site.leaf;
            std::memcpy(child.source.begin(), &header, sizeof(header));
            append_draw_route(child, gate, site.exit);
            ++actions;
            if (site.branch)
            {
                append_draw_route(child, gate, site.branch);
                ++actions;
            }
        }
    }
}
