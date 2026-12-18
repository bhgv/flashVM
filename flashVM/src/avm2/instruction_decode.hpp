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
    bool needs_with;   /* Unbound strict lookup requires a dynamic scope. */
};


/* EN: Decode the call count from reader and bound its operand use against body.
 * RU: Прочитать число аргументов вызова и проверить потребность в стеке body. */
FVM_Result decode_arguments(FVM_ABCReader &reader, const FVM_ABCBody &body, Record &record);


/* EN: Link one static member name and determine the stack effect for record.
 * RU: Связать статическое имя члена и вычислить изменение стека в record. */
FVM_Result decode_property(FVM_ABCReader &reader, const FVM_ABCBody &body, Linker &linker, const Block &block,
                            ScriptLink &script, Record &record, size_t temporary);


/* EN: Validate a class definition or a superclass constructor call.
 * RU: Проверить определение класса или вызов конструктора базового класса. */
FVM_Result decode_class_instruction(FVM_ABCReader &reader, const FVM_ABCBody &body, Linker &linker,
                                    const Block &block, ScriptLink &script, const Method &method, Record &record);


/* EN: Decode the S24 targets of lookupswitch relative to the opcode.
 * RU: Прочитать цели S24 инструкции lookupswitch относительно её начала. */
FVM_Result decode_switch(FVM_ABCReader &reader, const FVM_ABCBody &body, Linker &linker,
                         size_t temporary, Record &record);


/* EN: Resolve encoded branch offsets and catch descriptors after decoding the method.
 * RU: Связать смещения переходов и записи перехвата после декодирования метода. */
FVM_Result link_control_flow(Linker &linker, const Block &block, ScriptLink &script, const FVM_ABCBody &body, Method &method,
                             fvm_detail::vector<Record> &records, size_t temporary);


/* EN: Track value kinds in height-checked records. Charge memory and lookup work
 * to linker, keeping reserved bytes for the live decoder tables.
 * RU: Учитывать виды значений после проверки глубин. Учитывать память и работу
 * в linker, оставляя reserved байтов таблицам декодера. */
FVM_Result verify_operand_types(Linker &linker, const Method &method, const FVM_ABCBody &body,
                                const fvm_detail::vector<Record> &records, size_t reserved);


/* EN: Decode one instruction using its lexical script and memory reserve.
 * RU: Прочитать одну инструкцию и разрешить её операнды в пределах limit. */
FVM_Result decode_instruction(FVM_ABCReader &reader, const FVM_ABCBody &body,
                              Linker &linker, const Block &block, ScriptLink &script,
                              size_t temporary, Record &record);
}
#endif
