/* Copyright (c) 2026 bhgv
 * [GC:] EN: Select verified control-flow continuations for AVM2 exceptions and switches.
 * RU: Выбирать проверенные точки продолжения для исключений и переключателей AVM2.
 */
#include "handlers.hpp"
#include "activation_slots.hpp"
#include "library_values.hpp"
#include "../core/numeric_words.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/exception.h"

namespace fvm_avm2
{


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::select_case(const Instruction &ins, Invocation &state)
{
    const FVM_Value value = stack_.back();
    if (value.type != FVM_VALUE_NUMBER)
    {
        return FVM_ERROR;
    }
    const long selector = static_cast<long>(fvm_numeric_signed_word(fvm_numeric_word(value.number)));
    if (value.number != static_cast<double>(selector))
    {
        return FVM_ERROR;
    }
    const size_t entry = selector >= 0 && static_cast<size_t>(selector) < ins.arguments - 1 ?
        static_cast<size_t>(selector) + 1 : 0;
    state.next = script_.movie.switch_targets[ins.index + entry];
    stack_.pop_back();
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::handle_exception(Invocation &state)
{
    const size_t instruction = state.next - 1;
    /* EN: A host callback can stop an inert instruction before it executes.
     * Only dispatch exceptions along verified edges.
     * RU: Хост может остановить простую инструкцию перед исполнением.
     * Передавать исключения только по проверенным переходам. */
    if (instruction >= method_.length || !can_throw(state.operations[instruction].opcode))
    {
        return FVM_EXCEPTION;
    }
    FVM_Value thrown;
    bool pending = false;
    for (size_t i = method_.handlers; i < method_.handlers + method_.handler_count; ++i)
    {
        const FVM_Result cost = script_.work.step();
        if (cost != FVM_OK)
        {
            return cost;
        }
        const ExceptionHandler &handler = script_.movie.handlers[i];
        if (instruction < handler.first || instruction >= handler.end)
        {
            continue;
        }
        if (!pending)
        {
            const FVM_Result result = fvm_exception_get(script_.context, &thrown);
            if (result != FVM_OK)
            {
                return result == FVM_NOT_FOUND ? FVM_EXCEPTION : result;
            }
            pending = true;
        }
        bool matched;
        if (handler.type == ApplicationClassType)
        {
            const FVM_Result result = match_application_class(script_.movie, script_.work, handler.klass, thrown, matched);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        else
        {
            matched = matches_type(script_.movie, thrown, handler.type, handler.klass);
        }
        if (matched)
        {
            stack_.clear();
            scopes_.clear();
            scope_references_.clear();
            with_scopes_.clear();
            stack_.push_back(thrown);
            state.next = handler.target;
            return fvm_exception_clear(script_.context);
        }
    }
    return FVM_EXCEPTION;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::new_catch(size_t handler)
{
    FVM_Object *scope = 0;
    const size_t layout = script_.movie.methods.size() + handler;
    const FVM_Result result = create_activation_scope(script_.movie, layout, scope);
    if (result == FVM_OK)
    {
        stack_.push_back(fvm_movieclip_storage::object(scope));
    }
    return result;
}
}
