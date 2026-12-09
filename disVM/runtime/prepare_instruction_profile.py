# Copyright (c) 2026 bhgv
# EN: Bind opcode accounting to the hosted interpreter and accepted native entries.
# RU: Привязать учёт операций к хостовому интерпретатору и принятым нативным входам.


# EN: Borrow the final hosted C view and its checked substitution function.
# Return a new view. Run after adding managed retries to the canonical dispatch.
# RU: Заимствовать итоговый C-код и функцию проверяемой подстановки.
# Вернуть новый код. Вызывать после добавления повторов managed dispatch.
def adapt(code, replace):
    code = replace(
        code,
        "\t\tif(!dvm_native_context_poll()) abort();\n\t\tif(!dvm_debug_enabled",
        "\t\tif(!dvm_native_context_poll()) abort();\n"
        "\t\tDVM_PROFILE_FRAME(p, fetched.module, DVM_R.FP, fetched.pc);\n"
        "\t\tif(!dvm_debug_enabled",
        1,
    )
    code = replace(
        code,
        "\t\t/* Successful translated steps own their register/PC publication. */",
        "\t\tenum DVM_InstructionEngine instruction_engine = DVM_INSTRUCTION_INTERPRETER;\n"
        "\t\t/* Successful translated steps own their register/PC publication. */",
        1,
    )
    code = replace(
        code,
        "\t\tif(!interpreter_only && step != nil && step())\n\t\t\tgoto executed;",
        "\t\tif(!interpreter_only && step != nil && step()){\n"
        "\t\t\tinstruction_engine = DVM_INSTRUCTION_TRANSLATED;\n"
        "\t\t\tgoto executed;\n\t\t}",
        1,
    )
    code = replace(
        code,
        "\t\t\t\tif(dvm_runtime_fast(op, fast, &DVM_R))\n"
        "\t\t\t\t\tgoto executed;\n\t\t\t}else if(complete(&DVM_R))\n"
        "\t\t\t\tgoto executed;",
        "\t\t\t\tif(dvm_runtime_fast(op, fast, &DVM_R)){\n"
        "\t\t\t\t\tinstruction_engine = DVM_INSTRUCTION_JIT;\n"
        "\t\t\t\t\tgoto executed;\n\t\t\t\t}\n"
        "\t\t\t}else if(complete(&DVM_R)){\n"
        "\t\t\t\tinstruction_engine = DVM_INSTRUCTION_JIT;\n"
        "\t\t\t\tgoto executed;\n\t\t\t}",
        1,
    )
    code = replace(
        code,
        "\t\t/* Commit changes to the root geometry before the next safepoint. */",
        "\t\tDVM_RECORD_OPCODE(instruction_engine, (unsigned)op);\n"
        "\t\tif(dvm_debug_enabled || p->debug_local) dvm_debug_completed_engine(instruction_engine);\n"
        "\t\t/* Commit changes to the root geometry before the next safepoint. */",
        1,
    )
    return '#include "diagnostics/instruction_profile.h"\n#include "diagnostics/function_profile.h"\n' + code
