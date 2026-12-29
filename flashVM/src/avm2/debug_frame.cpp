/* Copyright (c) 2026 bhgv
 * [GC:] EN: Share verified ABC locations between debugger callbacks and crash reports.
 * RU: Использовать общие проверенные позиции ABC в отладчике и отчётах о сбоях.
 */
#include "debug_frame.hpp"
#include "debug_values.hpp"
#include "class_layout.hpp"
#include "domain_resource.hpp"
#include "external_classes.hpp"
#include "instance.hpp"
#include "../capi/table_index_binding.hpp"
#include "../core/runtime.hpp"
#include "../jit/internal.hpp"
#include "../jit/mode_internal.hpp"
#include <cstdio>

namespace fvm_avm2
{


/* [GC:] EN/RU: See debug_values.hpp. / См. debug_values.hpp. */
FVM_Result debug_declared_field(FVM_Object &receiver, const char *name, size_t size, FVM_Value &out)
{
    FVM_Value value;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = &receiver;
    const FVM_AVM2Movie *domain = fvm_avm2_class_domain(receiver.owner, value);
    const bool statics = domain != 0;
    if (!statics)
    {
        domain = instance_domain(receiver.owner, value);
    }
    if (!domain)
    {
        return FVM_NOT_FOUND;
    }
    const Instance target = statics ? Instance() : instance(*domain, value);
    const size_t klass = statics ? class_index(*domain, value) : target.index;
    if (klass == FVM_AVM2_NO_CLASS)
    {
        return FVM_NOT_FOUND;
    }
    const TraitKey key = {domain->public_namespace, name, size};
    const ClassMember *member = statics ? static_member(*domain, klass, FVM_AVM2_NO_CLASS, key, AnyMember) :
        inherited_public_member(*domain, klass, key, AnyMember);
    if (!member)
    {
        return FVM_NOT_FOUND;
    }
    if (member->binding != SlotBinding)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *storage = statics ? &receiver : instance(*member->domain, value).storage;
    if (!storage)
    {
        return FVM_UNSUPPORTED;
    }
    const FVM_Value *stored = stored_field(storage, member->target);
    if (stored && fvm_table_index_binding(*stored))
    {
        return FVM_UNSUPPORTED;
    }
    return read_field(*member->domain, storage, member->target, out);
}


namespace
{

/* EN: Choose a diagnostic name even when the compiler stripped method names.
 * RU: Выбрать имя для диагностики и для методов без имени в ABC. */
fvm_detail::string debug_name(const FVM_AVM2Movie &movie, const Method &method)
{
    if (method.name.type == FVM_VALUE_STRING && fvm_value_string_size(&method.name))
    {
        return fvm_detail::string(method.name.string, fvm_value_string_size(&method.name));
    }
    char fallback[32];
    std::sprintf(fallback, "abc#%lu", static_cast<unsigned long>(&method - movie.methods.begin()));
    return fvm_detail::string(fallback);
}
}


/* EN/RU: See debug_frame.hpp. / См. debug_frame.hpp. */
bool DebugFrame::enabled(const FVM_Context *context)
{
    return (context->crash.mode != FVM_CRASH_NONE || context->execution_mode.breakpoint_handler) &&
        !context->crash.busy && !context->execution_mode.replay_depth;
}


/* [GC:] EN/RU: See debug_frame.hpp. / См. debug_frame.hpp. */
DebugFrame::DebugFrame(FVM_Context *context, const FVM_AVM2Movie &movie, const Method &method,
                       const FVM_Value *locals, unsigned int argc, const FVM_Value *argv, const FVM_JitCode *native)
    : context_(context), movie_(movie), method_(method), name_(debug_name(movie, method)), saved_name_(name_),
      saved_offset_(context->debug_offset), saved_line_(context->debug_line), file_(0),
      scope_(context, &name_, method.code, method.code_size, argc, argv, 0, !name_.empty())
{
    FVM_CrashActivation *frame = scope_.frame();
    if (frame)
    {
        context_->debug_function.swap(saved_name_);
        context_->debug_source.swap(saved_source_);
        context_->debug_offset = context_->debug_line = 0;
        ++context_->script_depth;
        frame->source_data = this;
        frame->embedded_source = source;
        frame->registers = locals;
        frame->register_count = static_cast<unsigned int>(method.locals);
        if (method.debug_count)
        {
            frame->embedded_register = register_name;
            frame->embedded_register_limit = method.locals < FVM_ABC_DEBUG_LOCAL_LIMIT ?
                frame->register_count : FVM_ABC_DEBUG_LOCAL_LIMIT;
        }
        frame->receiver = locals[0].type == FVM_VALUE_OBJECT ? locals[0].object : 0;
        frame->jit = native != 0;
        frame->machine = native ? native->memory : 0;
        frame->machine_size = native ? native->bytes : 0;
    }
}


/* EN/RU: See debug_frame.hpp. / См. debug_frame.hpp. */
DebugFrame::~DebugFrame()
{
    if (active())
    {
        --context_->script_depth;
        context_->debug_function.swap(saved_name_);
        context_->debug_source.swap(saved_source_);
        context_->debug_offset = saved_offset_;
        context_->debug_line = saved_line_;
    }
}


/* EN/RU: See debug_frame.hpp. / См. debug_frame.hpp. */
void DebugFrame::locate(const Instruction &ins)
{
    const SourceLocation *position = ins.source ? &movie_.source_locations[ins.source - 1] : 0;
    context_->debug_offset = ins.offset;
    context_->debug_line = position ? position->line : 0;
    scope_.frame()->source_mark = position && position->offset == ins.offset;
    const char *path = position ? position->file.string : 0;
    if (path != file_)
    {
        if (path)
        {
            context_->debug_source = fvm_detail::string(path, fvm_value_string_size(&position->file));
        }
        else
        {
            context_->debug_source = fvm_detail::string();
        }
        file_ = path;
    }
}


/* EN/RU: See debug_frame.hpp. / См. debug_frame.hpp. */
bool DebugFrame::has_line_stop(unsigned int first, unsigned int last) const
{
    const FVM_AbcDebugPoints &points = context_->execution_mode.abc_source_points;
    if (!first || points.empty())
    {
        return false;
    }
    const char *path = 0;
    FVM_AbcDebugPoints::const_iterator file = points.end();
    try
    {
        for (size_t i = first - 1; i < last; ++i)
        {
            const SourceLocation &mark = movie_.source_locations[i];
            if (path != mark.file.string)
            {
                path = mark.file.string;
                file = path == file_ ? points.find(context_->debug_source) :
                    points.find(fvm_detail::string(path, fvm_value_string_size(&mark.file)));
            }
            if (file != points.end())
            {
                const FVM_AbcDebugLines::const_iterator line = file->second.find(mark.line);
                if (line != file->second.end() && !line->second.at_return)
                {
                    return true;
                }
            }
        }
        return false;
    }
    catch (const std::bad_alloc &)
    {
        /* EN: Leave the original instruction handlers in charge on lookup failure.
         * RU: При нехватке памяти оставить выполнение штатным обработчикам команд. */
        return true;
    }
}


/* EN/RU: See debug_frame.hpp. / См. debug_frame.hpp. */
FVM_Result DebugFrame::source(const void *frame, unsigned long offset, FVM_DebugSourcePosition *out)
{
    const DebugFrame &active = *static_cast<const DebugFrame *>(frame);
    if (offset >= active.method_.code_size)
    {
        return FVM_NOT_FOUND;
    }
    const Instruction *operations = active.movie_.instructions.begin() + active.method_.first;
    size_t low = 0, high = active.method_.length;
    while (low + 1 < high)
    {
        const size_t middle = low + (high - low) / 2;
        if (operations[middle].offset <= offset)
        {
            low = middle;
        }
        else
        {
            high = middle;
        }
    }
    if (!operations[low].source)
    {
        return FVM_NOT_FOUND;
    }
    const SourceLocation &location = active.movie_.source_locations[operations[low].source - 1];
    FVM_DebugSourcePosition position = {};
    position.source = location.file.string;
    position.source_size = fvm_value_string_size(&location.file);
    position.line = location.line;
    *out = position;
    return FVM_OK;
}


/* EN/RU: See debug_frame.hpp. / См. debug_frame.hpp. */
FVM_Result DebugFrame::register_name(const void *frame, unsigned long offset, unsigned int slot,
                                     const char **name, size_t *length, bool *indirect)
{
    const DebugFrame &active = *static_cast<const DebugFrame *>(frame);
    if (offset >= active.method_.code_size || !active.method_.debug_count)
    {
        return FVM_NOT_FOUND;
    }
    const DebugLocal *locals = active.movie_.debug_locals.begin() + active.method_.debug_locals;
    size_t low = 0, high = active.method_.debug_count;
    while (low < high)
    {
        const size_t middle = low + (high - low) / 2;
        const DebugLocal &local = locals[middle];
        if (local.slot < slot || (local.slot == slot && local.offset <= offset))
        {
            low = middle + 1;
        }
        else
        {
            high = middle;
        }
    }
    if (!low || locals[low - 1].slot != slot)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_Value &text = locals[low - 1].name;
    const size_t size = fvm_value_string_size(&text);
    if (!size)
    {
        return FVM_NOT_FOUND;
    }
    *name = text.string;
    *length = size;
    if (indirect)
    {
        *indirect = locals[low - 1].indirect;
    }
    return FVM_OK;
}
}
