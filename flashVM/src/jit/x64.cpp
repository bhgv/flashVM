/* FlashVM: System V x86-64 call-block emitter with native jumps and a shared status epilogue. */
#include "internal.hpp"
#include <cstddef>
#include <cstring>

#define FVM_X64_SIGNED_BYTE_MAX 127U    /* Largest positive disp8 or sign-extended imm8. */
#define FVM_X64_FRAME_DISP8 0x7cU       /* CMP /7, SIB and signed disp8. */
#define FVM_X64_FRAME_DISP32 0xbcU      /* CMP /7, SIB and signed disp32. */
#define FVM_X64_FRAME_R12 0x24U         /* SIB with no index and r12 as the base (REX.B). */
#define FVM_X64_REX_BASE 0x41U          /* Extend the memory base to r12. */
#define FVM_X64_REX_WORD_BASE 0x49U     /* Select a 64-bit operand and r12. */
#define FVM_X64_CMP_BYTE 0x80U          /* CMP byte memory operand and imm8. */
#define FVM_X64_CMP_SHORT 0x83U         /* CMP with sign-extended imm8. */
#define FVM_X64_CMP_LONG 0x81U          /* CMP with sign-extended imm32. */
#define FVM_X64_JE 0x84U                /* Second opcode byte of JE rel32. */
#define FVM_X64_CLEAR_EAX_0 0x31U       /* xor eax,eax: success status on paths without calls. */
#define FVM_X64_CLEAR_EAX_1 0xc0U       /* EAX as both XOR operands. */

namespace
{ /* One relative displacement to patch after native block labels are known. */


struct Fixup
{
    size_t at;    /* First byte of the relative displacement. */
    size_t label; /* Action index, or the common-exit sentinel. */


    /* Initialize a relocation or an unused capacity slot. */
    Fixup(size_t a = 0, size_t l = 0) : at(a), label(l)
    {
    }
};


/* Append little-endian imm32/rel32 bits without signed integer overflow. */
void word(fvm_detail::vector<unsigned char> &bytes, unsigned long value)
{
    for (unsigned int i = 0; i < FVM_JIT_IMMEDIATE_BYTES; ++i)
    {
        bytes.push_back((unsigned char)((value >> (i * FVM_JIT_BYTE_BITS)) & FVM_JIT_BYTE_MASK));
    }
}


/* Pass the rooted state and semantic operand, then call the compile-time selected safe helper. */
void call(fvm_detail::vector<unsigned char> &bytes, FVM_JitStep step, unsigned int operand)
{
    const unsigned char argument[] = {FVM_JIT_ARG_0, FVM_JIT_ARG_1, FVM_JIT_ARG_2};
    for (size_t i = 0; i < sizeof(argument); ++i)
    {
        bytes.push_back(argument[i]);
    }
    bytes.push_back(FVM_JIT_OPERAND);
    word(bytes, operand);
    bytes.push_back(FVM_JIT_ADDRESS_0);
    bytes.push_back(FVM_JIT_ADDRESS_1);
    unsigned char address[FVM_JIT_ADDRESS_BYTES];
    std::memcpy(address, &step, sizeof(step) < sizeof(address) ? sizeof(step) : sizeof(address));
    for (size_t i = 0; i < sizeof(address); ++i)
    {
        bytes.push_back(address[i]);
    }
    bytes.push_back(FVM_JIT_CALL_0);
    bytes.push_back(FVM_JIT_CALL_1);
}


/* EN: Emit a conditional branch using flags from the preceding instruction.
 * RU: Записать условный переход по флагам предыдущей инструкции. */
void branch_if(fvm_detail::vector<unsigned char> &bytes, fvm_detail::vector<Fixup> &fixups,
                unsigned char opcode, size_t label)
{
    bytes.push_back(FVM_JIT_JNZ_0);
    bytes.push_back(opcode);
    fixups.push_back(Fixup(bytes.size(), label));
    word(bytes, 0);
}


/* EN: Encode a CMP memory operand at a fixed offset in the rooted invocation.
 * RU: Закодировать операнд CMP по постоянному смещению в кадре с корнями. */
void frame_operand(fvm_detail::vector<unsigned char> &bytes, size_t offset)
{
    const bool short_offset = offset <= FVM_X64_SIGNED_BYTE_MAX;
    bytes.push_back(short_offset ? FVM_X64_FRAME_DISP8 : FVM_X64_FRAME_DISP32);
    bytes.push_back(FVM_X64_FRAME_R12);
    if (short_offset)
    {
        bytes.push_back(static_cast<unsigned char>(offset));
    }
    else
    {
        word(bytes, offset);
    }
}


/* EN: Compare the continuation published by the register gate, with r12
 * holding the rooted invocation. A mismatch falls through to the next route.
 * RU: Сравнить продолжение, опубликованное регистровым входом. В r12
 * находится кадр с корнями. При несовпадении проверить следующий маршрут. */
void register_route(fvm_detail::vector<unsigned char> &bytes, fvm_detail::vector<Fixup> &fixups,
                    const FVM_JitAction &action)
{
    const bool short_pc = action.register_pc <= FVM_X64_SIGNED_BYTE_MAX;
    bytes.push_back(FVM_X64_REX_WORD_BASE);
    bytes.push_back(short_pc ? FVM_X64_CMP_SHORT : FVM_X64_CMP_LONG);
    frame_operand(bytes, offsetof(FVM_JitInvocation, next));
    if (short_pc)
    {
        bytes.push_back(static_cast<unsigned char>(action.register_pc));
    }
    else
    {
        word(bytes, action.register_pc);
    }
    branch_if(bytes, fixups, FVM_X64_JE, action.target);
}
} // namespace


/* Preserve r12, maintain System V call alignment, and never unwind through executable pages. */
FVM_Result fvm_jit_emit_x64(FVM_JitCode &code)
{
    fvm_detail::vector<unsigned char> bytes;
    fvm_detail::vector<Fixup> fixups;
    fvm_detail::vector<size_t> labels(code.actions.size());
    const unsigned char prologue[] = {FVM_JIT_ENDBR_0,
                                      FVM_JIT_ENDBR_1,
                                      FVM_JIT_ENDBR_2,
                                      FVM_JIT_ENDBR_3,
                                      FVM_JIT_PUSH_R12_0,
                                      FVM_JIT_PUSH_R12_1,
                                      FVM_JIT_SAVE_ARG_0,
                                      FVM_JIT_SAVE_ARG_1,
                                      FVM_JIT_SAVE_ARG_2,
                                      FVM_X64_CLEAR_EAX_0,
                                      FVM_X64_CLEAR_EAX_1};
    for (size_t i = 0; i < sizeof(prologue); ++i)
    {
        bytes.push_back(prologue[i]);
    }
    for (size_t i = 0; i < code.actions.size(); ++i)
    {
        labels[i] = bytes.size();
        const FVM_JitAction &action = code.actions[i];
        for (size_t j = 0; j < action.calls.size(); ++j)
        {
            call(bytes, action.calls[j].step, action.calls[j].operand);
            bytes.push_back(FVM_JIT_TEST_0);
            bytes.push_back(FVM_JIT_TEST_1);
            branch_if(bytes, fixups, FVM_JIT_JNZ_1, FVM_JIT_EXIT_LABEL);
        }
        if (action.branch == FVM_JIT_CONDITIONAL)
        {
            /* EN/RU: cmp byte [r12+condition],0; jne target. */
            bytes.push_back(FVM_X64_REX_BASE);
            bytes.push_back(FVM_X64_CMP_BYTE);
            frame_operand(bytes, offsetof(FVM_JitInvocation, condition));
            bytes.push_back(0);
            branch_if(bytes, fixups, FVM_JIT_JNZ_1, action.target);
        }
        else if (action.branch == FVM_JIT_REGISTER_ROUTE)
        {
            register_route(bytes, fixups, action);
        }
        else if (action.branch != FVM_JIT_FALLTHROUGH)
        {
            bytes.push_back(FVM_JIT_JMP);
            fixups.push_back(Fixup(bytes.size(), action.branch == FVM_JIT_EXIT ? FVM_JIT_EXIT_LABEL : action.target));
            word(bytes, 0);
        }
        if (bytes.size() > FVM_JIT_MAX_CODE_BYTES)
        {
            return FVM_UNSUPPORTED;
        }
    }
    size_t exit = bytes.size();
    bytes.push_back(FVM_JIT_POP_R12_0);
    bytes.push_back(FVM_JIT_POP_R12_1);
    bytes.push_back(FVM_JIT_RET);
    for (size_t i = 0; i < fixups.size(); ++i)
    {
        const Fixup &fixup = fixups[i];
        size_t target = fixup.label == FVM_JIT_EXIT_LABEL ? exit : labels[fixup.label];
        unsigned long relative = (unsigned long)(target - (fixup.at + FVM_JIT_IMMEDIATE_BYTES));
        for (unsigned int j = 0; j < FVM_JIT_IMMEDIATE_BYTES; ++j)
        {
            bytes[fixup.at + j] = (unsigned char)((relative >> (j * FVM_JIT_BYTE_BITS)) & FVM_JIT_BYTE_MASK);
        }
    }
    FVM_Result status = fvm_port_code_create(bytes.begin(), bytes.size(), &code.memory, &code.mapped);
    if (status == FVM_OK)
    {
        code.bytes = bytes.size();
    }
    return status;
}
