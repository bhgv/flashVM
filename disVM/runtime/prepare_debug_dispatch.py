# Copyright (c) 2026 bhgv
# EN: Add debug admission to the checked per-opcode C/JIT dispatch boundary.
# RU: Добавить debug admission на checked per-opcode C/JIT dispatch boundary.


# EN: Adapt final hosted source, preserving ordinary batching when debugging is off.
# replace checks pinned boundaries; return owned source or raise on source drift.
# RU: Адаптировать hosted source, сохраняя ordinary batching без debug.
# replace проверяет pinned boundaries; вернуть source либо ошибку дрейфа.
def adapt(code, replace):
    code = replace(
        code,
        "if(!dvm_runtime_instruction_limit && dvm_runtime_shared_integer)",
        "if(!dvm_debug_enabled && !p->debug_local && !dvm_runtime_instruction_limit && dvm_runtime_shared_integer)",
        1,
    )
    code = replace(
        code,
        "if(dvm_runtime_instruction_limit) {",
        "if(dvm_debug_enabled || p->debug_local || dvm_runtime_instruction_limit) {",
        1,
    )
    code = replace(
        code,
        "if(!fetch_for_dispatch(&fetched)){",
        "if(!fetch_for_dispatch(&fetched)){\n"
        "\t\t\tif(dvm_debug_enabled && dvm_debug_interpreter_only()) error(exCompile);",
        1,
    )
    code = replace(
        code,
        "\t\t/* Successful translated steps own their register/PC publication. */",
        "\t\tint interpreter_only = dvm_debug_enabled && dvm_debug_interpreter_only();\n"
        "\t\t/* Successful translated steps own their register/PC publication. */",
        1,
    )
    code = replace(code, "if(step != nil && step())", "if(!interpreter_only && step != nil && step())", 1)
    code = replace(
        code,
        "j = dvm_jit_select(fetched.module, DVM_R.PC, DVM_R.FP);",
        "j = interpreter_only ? nil : dvm_jit_select(fetched.module, DVM_R.PC, DVM_R.FP);",
        1,
    )
    return '#include "debugger/debugger.h"\n' + code
