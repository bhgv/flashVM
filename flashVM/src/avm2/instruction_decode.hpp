/* Copyright (c) 2026 bhgv
 * EN: Decode ABC instructions with static stack effects for verification.
 * RU: Декодировать ABC-инструкции и изменения стеков для проверки.
 */
#ifndef FVM_AVM2_INSTRUCTION_DECODE_HPP
#define FVM_AVM2_INSTRUCTION_DECODE_HPP
#include "prepare.hpp"
#include "reader.hpp"

namespace fvm_avm2
{


/* EN: One validation record, with source position and static stack effects.
 * RU: Запись проверки с позицией в байткоде и изменениями глубины стеков. */
struct Record
{
    Instruction op;    /* Decoded instruction published after verification. */
    size_t offset;     /* Instruction boundary in the original bytecode. */
    unsigned int pops; /* Required operand entries. */
    unsigned int pushes; /* Operand entries produced. */
    int scope_delta;   /* Net scope change in this profile. */
};


/* EN: Decode one instruction using its lexical script and memory reserve.
 * RU: Прочитать одну инструкцию и разрешить её операнды в пределах limit. */
FVM_Result decode_instruction(FVM_ABCReader &reader, const FVM_ABCBody &body,
                              Linker &linker, const Block &block, ScriptLink &script,
                              size_t temporary, Record &record);
}
#endif
