/* Copyright (c) 2026 bhgv
 * EN: Expose source, register and frame locations from a loaded SWD.
 * RU: Предоставлять исходники, имена регистров и позиции кадров из загруженного SWD.
 */


/* EN: Write the number of embedded source modules in the context to count.
 * RU: Записать в count число встроенных модулей исходника в контексте. */
extern "C" FVM_Result fvm_debug_source_count(FVM_Context *c, size_t *count)
{
    if (!c || !count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *count = c->crash.symbols ? c->crash.symbols->set.units.size() : 0;
    return FVM_OK;
}


/* EN: Look up a module by index in the context's SWD. On success, return its
 * ID and borrow its name and text with byte lengths from the installed symbols.
 * RU: Найти модуль по индексу в SWD контекста. При успехе вернуть ID, имя
 * и текст с длинами в байтах. Имя и текст принадлежат загруженным символам. */
extern "C" FVM_Result fvm_debug_source_at(FVM_Context *c,
                                          size_t index,
                                          unsigned long *id,
                                          const char **name,
                                          size_t *name_size,
                                          const char **text,
                                          size_t *text_size)
{
    if (!c || !id || !name || !name_size || !text || !text_size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!c->crash.symbols)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_DebugSourceSet &set = c->crash.symbols->set;
    for (size_t i = 0; i < set.images.size(); ++i)
    {
        const fvm_detail::vector<Module> &modules = set.images[i]->modules;
        if (index < modules.size())
        {
            const Module &m = modules[index];
            const fvm_detail::string &label = source_label(m);
            *id = m.unit;
            *name = label.data();
            *name_size = label.size();
            *text = m.text.data();
            *text_size = m.text.size();
            return FVM_OK;
        }
        index -= modules.size();
    }
    return FVM_NOT_FOUND;
}


/* EN: Fill the published unit, path and source line from one resolved bundle.
 * RU: Заполнить номер модуля, путь и строку из найденной карты. */
static FVM_Result read_line(const FVM_DebugSourceData &data, const Line &line, FVM_DebugSourcePosition *out)
{
    const Module *source = module(data, line.module);
    FVM_DebugSourcePosition position;
    position.module_id = source->unit;
    const fvm_detail::string &label = source_label(*source);
    position.source = label.data();
    position.source_size = label.size();
    position.line = line.line;
    if (!line_text(*source, line.line, position.line_text, position.line_size))
    {
        return FVM_NOT_FOUND;
    }
    *out = position;
    return FVM_OK;
}


/* EN/RU: See source_origin.hpp. / См. source_origin.hpp. */
FVM_Result fvm_debug_block_source(const FVM_Context *context, const FVM_Value &code, FVM_DebugSourcePosition *out)
{
    const FVM_DebugSymbols *symbols = context->crash.symbols;
    const FVM_DebugOrigin origin = fvm_debug_block_origin(context, code);
    if (!symbols || !origin.image)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_DebugSourceData *data = bound_image(*symbols, origin.image);
    if (!data || origin.offset > data->swf.size() || origin.size > data->swf.size() - origin.offset)
    {
        return FVM_NOT_FOUND;
    }
    size_t low = 0, high = data->lines.size();
    while (low < high)
    {
        const size_t middle = low + (high - low) / 2;
        if (data->lines[middle].offset < origin.offset)
        {
            low = middle + 1;
        }
        else
        {
            high = middle;
        }
    }
    return low < data->lines.size() && data->lines[low].offset < origin.offset + origin.size ?
        read_line(*data, data->lines[low], out) : FVM_NOT_FOUND;
}


/* EN: Map an action offset within the supplied body when its byte range maps
 * unambiguously to the context's SWD. On success, out borrows symbol text.
 * RU: Сопоставить смещение в теле, если его байты однозначно определяют
 * позицию в SWD контекста. При успехе out заимствует текст символов. */
extern "C" FVM_Result fvm_debug_source_position(
    FVM_Context *c, const void *body, size_t size, unsigned long offset, FVM_DebugSourcePosition *out)
{
    if (!c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!c->crash.symbols)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_DebugSourceData *data = 0;
    const Line *line;
    size_t start = 0;
    const FVM_Result result = copied_location(c->crash.symbols->set, body, size, offset, false, data, line, start);
    if (result != FVM_OK)
    {
        return result;
    }
    return read_line(*data, *line, out);
}


/* EN/RU: See crash_internal.hpp. / См. crash_internal.hpp. */
FVM_Result fvm_debug_frame_source(const FVM_Context *c, const FVM_CrashActivation *frame,
                                  unsigned long offset, FVM_DebugSourcePosition *out, bool own_body)
{
    if (!c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!frame || frame->external)
    {
        return FVM_NOT_FOUND;
    }
    if (frame->embedded_source)
    {
        return frame->embedded_source(frame->source_data, offset, out);
    }
    if (!c->crash.symbols)
    {
        return FVM_NOT_FOUND;
    }
    const Line *line = live_line(*c->crash.symbols, frame, offset, own_body);
    return line ? read_line(*frame->source_image, *line, out) : FVM_NOT_FOUND;
}


/* EN: Map the active frame's current action on the context's owner thread.
 * On success, out borrows text from the installed symbols.
 * RU: Сопоставить текущее действие активного кадра в потоке-владельце.
 * При успехе out заимствует текст из загруженных символов. */
extern "C" FVM_Result fvm_debug_current_source(FVM_Context *context, FVM_DebugSourcePosition *out)
{
    if (!context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_debug_frame_source(context, context->crash.active, context->debug_offset, out);
}


/* EN: Look up the register slot at an offset within the supplied bytecode body.
 * If found in the context's SWD, return the borrowed name and its byte length.
 * RU: Найти имя слота регистра на смещении в указанном теле. При успехе
 * вернуть имя из SWD контекста и его длину в байтах. */
extern "C" FVM_Result fvm_debug_register_name(FVM_Context *c,
                                              const void *body,
                                              size_t size,
                                              unsigned long offset,
                                              unsigned int reg,
                                              const char **name,
                                              size_t *name_size)
{
    if (!c || !name || !name_size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (const FVM_CrashActivation *live = c->crash.active; live; live = live->previous)
    {
        if (live->embedded_register && live->source == body && live->source_size == size)
        {
            return live->embedded_register(live->source_data, offset, reg, name, name_size, 0);
        }
    }
    if (!c->crash.symbols)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_DebugSourceData *data = 0;
    size_t start = 0;
    FVM_CrashActivation *frame = c->crash.active;
    if (frame && frame->source == body && frame->source_size == size)
    {
        if (!live_line(*c->crash.symbols, frame, offset))
        {
            return FVM_NOT_FOUND;
        }
        start = frame->source_origin;
        data = frame->source_image;
    }
    else
    {
        const Line *line;
        const FVM_Result result = copied_location(c->crash.symbols->set, body, size, offset, true, data, line, start);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const Register *best = 0;
    bool ambiguous = false;
    for (size_t i = 0; i < data->registers.size(); ++i)
    {
        const Register &r = data->registers[i];
        if (r.slot != reg || r.offset < start || r.offset > start + offset)
        {
            continue;
        }
        if (!best || r.offset > best->offset)
        {
            best = &r;
            ambiguous = false;
        }
        else if (r.offset == best->offset && r.name != best->name)
        {
            ambiguous = true;
        }
    }
    if (!best || ambiguous)
    {
        return FVM_NOT_FOUND;
    }
    *name = best->name.data();
    *name_size = best->name.size();
    return FVM_OK;
}
