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
    *count = c->crash.symbols ? c->crash.symbols->data.modules.size() : 0;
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
    if (!c->crash.symbols || index >= c->crash.symbols->data.modules.size())
    {
        return FVM_NOT_FOUND;
    }
    const Module &m = c->crash.symbols->data.modules[index];
    *id = m.id;
    *name = m.name.data();
    *name_size = m.name.size();
    *text = m.text.data();
    *text_size = m.text.size();
    return FVM_OK;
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
    const FVM_DebugSourceData &s = c->crash.symbols->data;
    const Line *line;
    size_t start = 0;
    FVM_Result result = find(s, body, size, offset, line, start);
    if (result != FVM_OK)
    {
        return result;
    }
    const Module *m = module(s, line->module);
    FVM_DebugSourcePosition p;
    p.module_id = m->id;
    p.source = m->name.data();
    p.source_size = m->name.size();
    p.line = line->line;
    if (!line_text(*m, line->line, p.line_text, p.line_size))
    {
        return FVM_NOT_FOUND;
    }
    *out = p;
    return FVM_OK;
}


/* EN/RU: See crash_internal.hpp. / См. crash_internal.hpp. */
FVM_Result fvm_debug_frame_source(const FVM_Context *c, const FVM_CrashActivation *frame,
                                  unsigned long offset, FVM_DebugSourcePosition *out)
{
    if (!c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!c->crash.symbols || !frame || frame->external)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_DebugSourceData &data = c->crash.symbols->data;
    const Line *line = live_line(data, frame, offset);
    if (!line)
    {
        return FVM_NOT_FOUND;
    }
    const Module *source = module(data, line->module);
    FVM_DebugSourcePosition position;
    position.module_id = source->id;
    position.source = source->name.data();
    position.source_size = source->name.size();
    position.line = line->line;
    if (!line_text(*source, line->line, position.line_text, position.line_size))
    {
        return FVM_NOT_FOUND;
    }
    *out = position;
    return FVM_OK;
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
    if (!c->crash.symbols)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_DebugSourceData &s = c->crash.symbols->data;
    size_t start = 0;
    FVM_CrashActivation *frame = c->crash.active;
    if (frame && frame->source == body && frame->source_size == size)
    {
        if (!live_line(s, frame, offset))
        {
            return FVM_NOT_FOUND;
        }
        start = frame->source_origin;
    }
    else
    {
        const Line *line;
        const FVM_Result result = find(s, body, size, offset, line, start, true);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const Register *best = 0;
    bool ambiguous = false;
    for (size_t i = 0; i < s.registers.size(); ++i)
    {
        const Register &r = s.registers[i];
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
