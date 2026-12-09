/* Copyright (c) 2026 bhgv
 * EN: Execute verified eager ABC using FlashVM values, GC roots and host trace.
 * RU: Исполнять проверенный ABC на значениях FlashVM с корнями GC и выводом trace.
 */
#include "initializer.hpp"
#include "../core/execution_work_scope.hpp"
#include "../avm1/encoding_constants.h"
#include "../core/value_vector_root_scope.hpp"
#include "flashvm/standard.h"
#include <cstring>
#include <limits>
#include <new>

namespace
{
using namespace fvm_avm2;


/* EN: Borrow one verified entry while keeping its activation visible to GC.
 * RU: Исполнить одну проверенную запись, оставляя активацию видимой для GC. */
class Activation
{
    FVM_Context *context_; /* Owner of the execution heap and host sink. */
    fvm_detail::vector<FVM_Value> locals_; /* Local registers including local0. */
    fvm_detail::vector<FVM_Value> stack_;  /* Operand stack. */
    fvm_detail::vector<FVM_Value> scope_;  /* Dynamic scope entries. */
    FVM_ValueVectorRootScope local_roots_; /* Protect initialized local registers. */
    FVM_ValueVectorRootScope operand_roots_; /* Protect operands through callbacks and GC. */
    FVM_ValueVectorRootScope scope_roots_; /* Protect scope objects through callbacks and GC. */
    const FVM_Value &global_;     /* Borrow the outer script root, retained for the entire call chain. */


    /* EN: Convert an operand to Boolean using the existing scalar semantics.
     * RU: Преобразовать операнд в Boolean по существующим правилам скаляров. */
    FVM_Result boolean(const FVM_Value &value, FVM_Value &out)
    {
        if (value.type == FVM_VALUE_OBJECT)
        {
            fvm_value_boolean(&out, 1);
            return FVM_OK;
        }
        return fvm_exec_to_boolean(context_, &value, &out);
    }


    /* EN: Apply a binary numeric operation to the top two rooted operands.
     * RU: Применить числовую операцию к двум верхним укоренённым операндам. */
    FVM_Result numeric(Opcode opcode)
    {
        FVM_Value &left = stack_[stack_.size() - 2];
        const FVM_Value &right = stack_.back();
        if (left.type != FVM_VALUE_NUMBER || right.type != FVM_VALUE_NUMBER)
        {
            return FVM_UNSUPPORTED;
        }
        switch (opcode)
        {
        case Add:
            fvm_value_number(&left, left.number + right.number);
            break;
        case Subtract:
            fvm_value_number(&left, left.number - right.number);
            break;
        case Multiply:
            fvm_value_number(&left, left.number * right.number);
            break;
        default:
            fvm_value_boolean(&left, left.number < right.number);
            break;
        }
        stack_.pop_back();
        return FVM_OK;
    }


    /* EN: Deliver public trace arguments as one counted line through the host sink.
     * RU: Передать аргументы публичного trace одной строкой с длиной через вывод хоста. */
    FVM_Result trace(size_t count)
    {
        const size_t receiver = stack_.size() - count - 1;
        if (stack_[receiver].type != FVM_VALUE_OBJECT || stack_[receiver].object != global_.object)
        {
            return FVM_ERROR;
        }
        const unsigned long configured = context_->runtime->config.memory_limit_bytes;
        const size_t limit = configured ? (size_t)configured : (size_t)FVM_SWF_DEFAULT_LIMIT;
        fvm_detail::vector<char> line;
        for (size_t i = receiver + 1; i < stack_.size(); ++i)
        {
            const FVM_Value &arg = stack_[i];
            if (arg.type == FVM_VALUE_OBJECT)
            {
                return FVM_UNSUPPORTED;
            }
            FVM_Value text = arg;
            if (arg.type != FVM_VALUE_STRING)
            {
                const FVM_Result result = fvm_value_to_string(context_, &arg, &text);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
            const size_t length = fvm_value_string_size(&text);
            const size_t space = i == receiver + 1 ? 0 : 1;
            const size_t start = line.size();
            if (space > limit - start || length > limit - start - space)
            {
                return FVM_OUT_OF_MEMORY;
            }
            line.resize(start + space + length);
            if (space)
            {
                line[start] = ' ';
            }
            if (length)
            {
                std::memcpy(line.begin() + start + space, text.string, length);
            }
        }
        FVM_Value text;
        FVM_Result result = fvm_value_string_bytes(&text, line.begin(), line.size());
        if (result == FVM_OK)
        {
            result = fvm_exec_trace(context_, &text);
        }
        stack_.resize(receiver);
        return result;
    }


    /* EN: Execute a decoded non-return instruction and update the relative PC on branches.
     * RU: Исполнить декодированную инструкцию и изменить относительный PC при переходе. */
    FVM_Result execute(const Instruction &ins, size_t &pc)
    {
        FVM_Value value;
        FVM_Result result;
        switch (ins.opcode)
        {
        case Nop:
        case Label:
        case CoerceAny:
            break;
        case Jump:
            pc = ins.index;
            break;
        case IfTrue:
        case IfFalse:
            result = boolean(stack_.back(), value);
            if (result != FVM_OK)
            {
                return result;
            }
            stack_.pop_back();
            if ((value.boolean != 0) == (ins.opcode == IfTrue))
            {
                pc = ins.index;
            }
            break;
        case PopScope:
            scope_.pop_back();
            break;
        case PushScope:
            if (stack_.back().type != FVM_VALUE_OBJECT)
            {
                return FVM_UNSUPPORTED;
            }
            scope_.push_back(stack_.back());
            stack_.pop_back();
            break;
        case Pop:
            stack_.pop_back();
            break;
        case Dup:
            stack_.push_back(stack_.back());
            break;
        case Swap:
            value = stack_.back();
            stack_.back() = stack_[stack_.size() - 2];
            stack_[stack_.size() - 2] = value;
            break;
        case PushNull:
            fvm_value_undefined(&value);
            value.type = FVM_VALUE_NULL;
            stack_.push_back(value);
            break;
        case PushUndefined:
        case PushByte:
        case PushShort:
        case PushString:
        case PushInt:
        case PushUInt:
        case PushDouble:
            stack_.push_back(ins.literal);
            break;
        case PushTrue:
        case PushFalse:
            fvm_value_boolean(&value, ins.opcode == PushTrue);
            stack_.push_back(value);
            break;
        case PushNaN:
            fvm_value_number(&value, std::numeric_limits<double>::quiet_NaN());
            stack_.push_back(value);
            break;
        case GetLocal:
            stack_.push_back(locals_[ins.index]);
            break;
        case GetScopeObject:
            stack_.push_back(scope_[ins.index]);
            break;
        case SetLocal:
            locals_[ins.index] = stack_.back();
            stack_.pop_back();
            break;
        case Not:
            result = boolean(stack_.back(), value);
            if (result != FVM_OK)
            {
                return result;
            }
            fvm_value_boolean(&stack_.back(), !value.boolean);
            break;
        case Add:
        case Subtract:
        case Multiply:
        case LessThan:
            return numeric(ins.opcode);
        case FindPropStrict:
            stack_.push_back(global_);
            break;
        case CallProperty:
        case CallPropLex:
            result = trace(ins.index);
            if (result == FVM_OK)
            {
                fvm_value_undefined(&value);
                stack_.push_back(value);
            }
            return result;
        case CallPropVoid:
            return trace(ins.index);
        default:
            return FVM_ERROR;
        }
        return FVM_OK;
    }

  public:


    /* EN: Allocate locals and operand storage for entry in the context heap's root chain.
     * RU: Подготовить локальные ячейки и стеки entry, включить их в цепочку корней. */
    Activation(FVM_Context *context, const Method &method, const FVM_Value &global)
        : context_(context), locals_(method.locals), local_roots_(context, locals_),
          operand_roots_(context, stack_), scope_roots_(context, scope_), global_(global)
    {
        stack_.reserve(method.stack);
        scope_.reserve(method.scopes);
    }


    /* EN: Execute one method with receiver and arguments borrowed from rooted
     * caller slots. Publish result only on successful return. Each nested frame
     * charges the same work counter and its share of the activation budget.
     * RU: Исполнить метод с получателем и аргументами из корней вызывающего.
     * Опубликовать результат при успехе. Вложенные кадры списывают общий бюджет. */
    static FVM_Result invoke(FVM_Context *context, const FVM_AVM2Movie &movie, size_t index,
        const FVM_Value &global, const FVM_Value *receiver_and_args, size_t arguments,
        FVM_ExecutionWorkScope &work, size_t available, unsigned int depth, FVM_Value &out)
    {
        if (depth >= FVM_AVM1_MAX_SCRIPT_DEPTH || receiver_and_args[0].type == FVM_VALUE_NULL ||
            receiver_and_args[0].type == FVM_VALUE_UNDEFINED)
        {
            return FVM_ERROR;
        }
        const Method &method = movie.methods[index];
        const size_t slots = method.locals + method.stack + method.scopes;
        if (available < sizeof(Activation) || slots > (available - sizeof(Activation)) / sizeof(FVM_Value))
        {
            return FVM_OUT_OF_MEMORY;
        }
        available -= sizeof(Activation) + slots * sizeof(FVM_Value);
        Activation activation(context, method, global);
        for (size_t i = 0; i <= arguments; ++i)
        {
            activation.locals_[i] = receiver_and_args[i];
        }
        return activation.run(movie, method, work, available, depth, out);
    }

  private:


    /* EN: Run a verified method and return its value through out.
     * RU: Исполнить проверенный метод и записать его результат в out. */
    FVM_Result run(const FVM_AVM2Movie &movie, const Method &method, FVM_ExecutionWorkScope &work,
                   size_t available, unsigned int depth, FVM_Value &out)
    {
        const Instruction *code = movie.instructions.begin() + method.first;
        size_t pc = 0;
        for (;;)
        {
            FVM_Result result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            const Instruction &ins = code[pc++];
            if (ins.opcode == ReturnVoid)
            {
                fvm_value_undefined(&out);
                return FVM_OK;
            }
            if (ins.opcode == ReturnValue)
            {
                out = stack_.back();
                return FVM_OK;
            }
            if (ins.opcode == CallStatic)
            {
                const size_t receiver = stack_.size() - ins.arguments - 1;
                FVM_Value returned;
                result = invoke(context_, movie, ins.index, global_, stack_.begin() + receiver, ins.arguments,
                                work, available, depth + 1, returned);
                if (result == FVM_OK)
                {
                    stack_.resize(receiver + 1);
                    stack_.back() = returned;
                }
            }
            else
            {
                result = execute(ins, pc);
            }
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
};
}


/* EN/RU: See initializer.hpp. / См. initializer.hpp. */
FVM_Result fvm_avm2_enter_frame(FVM_Context *context, FVM_Object *root, unsigned long frame,
                               FVM_ExecutionWorkScope &work)
{
    FVM_AVM2Movie *movie = context->avm2_movie;
    if (!movie || root != context->swf_root)
    {
        return FVM_OK;
    }
    if (movie->active)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (movie->fault != FVM_OK)
    {
        return movie->fault;
    }
    movie->active = true;
    try
    {
        while (movie->next < movie->entries.size() && movie->entries[movie->next].frame <= frame)
        {
            const Entry &entry = movie->entries[movie->next++];
            fvm_detail::vector<FVM_Value> roots(1);
            FVM_ValueVectorRootScope scope(context, roots);
            FVM_Object *object = 0;
            movie->fault = fvm_object_create(context, &object);
            if (movie->fault != FVM_OK)
            {
                break;
            }
            roots[0].type = FVM_VALUE_OBJECT;
            roots[0].object = object;
            const unsigned long configured = context->runtime->config.memory_limit_bytes;
            const size_t available = configured ? (size_t)configured : (size_t)FVM_SWF_DEFAULT_LIMIT;
            FVM_Value ignored;
            movie->fault = Activation::invoke(context, *movie, entry.method, roots[0], roots.begin(), 0, work,
                                             available, 0, ignored);
            if (movie->fault != FVM_OK)
            {
                break;
            }
        }
    }
    catch (const std::bad_alloc &)
    {
        movie->fault = FVM_OUT_OF_MEMORY;
    }
    movie->active = false;
    return movie->fault;
}
