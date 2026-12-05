# Copyright (c) 2026 bhgv

# EN: Install checked source-only hooks in the hosted interpreter.
# RU: Установить проверенные хуки источника в хостовом интерпретаторе.
def adapt_xec(source):
    edits = [
        ("\t\tint interpreter_only = dvm_debug_enabled && dvm_debug_interpreter_only();",
         "\t\tint interpreter_only = dvm_debug_enabled && dvm_debug_interpreter_only();\n"
         "\t\tif(p->migration_first || (dvm_migration_source_enabled &&\n"
         "\t\t   (op == IFRAME || op == IMFRAME || op == ILOAD || op == IMCALL || op == IRET ||\n"
         "\t\t    op == IMOVM || op == IMOVMP || op == ISLICELA))) {\n"
         "\t\t\tinterpreter_only = 1;\n\t\t}", 1),
        ("\t\tvmdecode(&fetched);", "\t\tvmdecode(&fetched);\n"
         "\t\tif(dvm_migration_source_enabled) {\n"
         "\t\t\tdvm_debug_migration_begin(op, &DVM_R);\n\t\t}", 1),
        ("\t\t/* Commit changes to the root geometry before the next safepoint. */",
         "\t\tif(dvm_migration_source_enabled) {\n"
         "\t\t\tdvm_debug_migration_end(instruction_engine == DVM_INSTRUCTION_TRANSLATED);\n\t\t}\n"
         "\t\tif(p->migration_first) {\n\t\t\tp->migration_first = 0;\n"
         "\t\t\tif(dvm_migration_replay_done(p)) {\n\t\t\t\tDVM_R.IC = 1;\n\t\t\t}\n\t\t}\n"
         "\t\t/* Commit changes to the root geometry before the next safepoint. */", 1),
        ("\tf = (Frame*)DVM_R.SP;\n\tDVM_R.SP =",
         "\tf = (Frame*)DVM_R.SP;\n\tif(dvm_migration_source_enabled) {\n"
         "\t\tdvm_debug_migration_pop(f, t);\n"
         "\t\tmemset(f, 0, size);\n\t}\n\tDVM_R.SP =", 2),
        ("\t\textend();\n\t\tmemmove(destination, &DVM_R.s, sizeof(DVM_R.s));",
         "\t\textend();\n\t\tif(dvm_migration_source_enabled) {\n"
         "\t\t\tdvm_debug_migration_pop(DVM_R.s, t);\n\t\t}\n"
         "\t\tmemmove(destination, &DVM_R.s, sizeof(DVM_R.s));", 2),
        ("\tmemmove(destination, &ml, sizeof(ml));\n\tdestroy(t);",
         "\tmemmove(destination, &ml, sizeof(ml));\n"
         "\tif(dvm_migration_source_enabled) {\n"
         "\t\tdvm_debug_migration_import(current->m, ml, (int)index);\n\t}\n\tdestroy(t);", 1),
        ("\tdeparted = DVM_R.M;\n\tDVM_R.FP = links.fp;",
         "\tdeparted = DVM_R.M;\n\tif(dvm_migration_source_enabled) {\n"
         "\t\tdvm_debug_migration_pop(f, type);\n\t}\n\tDVM_R.FP = links.fp;", 1),
        ("\t\tentry.u.runt(f);",
         "\t\tentry.u.runt(f);\n\t\tif(dvm_migration_source_enabled) {\n"
         "\t\t\tdvm_debug_migration_native_return(f, entry.frame);\n\t\t}", 1),
    ]
    for before, after, count in edits:
        if source.count(before) != count:
            raise ValueError("migration interpreter boundary changed: " + before)
        source = source.replace(before, after)
    return '#include "debugger/migration_source.h"\n#include "migration/activation.h"\n' + copy_hooks(source)


# EN: Capture validated copy geometry. A rejected or retried store never reaches trace completion.
# RU: Сохранить проверенную геометрию копирования. Отказ или повтор не проходят завершение трассировки.
def copy_hooks(source):
    instructions = (
        ("movm", "\t\tif(dvm_runtime_guarded_copies) {\n            const char *problem = dvm_runtime_bytes_copy_opcode(IMOVM,",
         "\t\t", "DVM_R.s, DVM_R.d, (size_t)n"),
        ("movmp", "\tdestination = DVM_R.d;\n", "\t", "source, destination, (size_t)size"),
        ("slicela", "\tif(t->size == 0)\n\t\treturn;\n",
         "\t", "source, destination, (size_t)ss->len * (size_t)t->size"),
    )
    for instruction, anchor, indent, args in instructions:
        start = source.index("\nOP(" + instruction + ")\n")
        end = source.index("\n}\n", start)
        body = source[start:end]
        if body.count(anchor) != 1:
            raise ValueError("migration copy geometry changed: " + instruction)
        offset = start + body.index(anchor)
        if instruction != "movm":
            offset += len(anchor)
        hook = (indent + "if(dvm_migration_source_enabled) {\n" +
                indent + "\tdvm_debug_migration_copy(" + args + ");\n" + indent + "}\n")
        source = source[:offset] + hook + source[offset:]
    return source


# EN: Clear only the newly allocated extent, before creating mapped roots.
# RU: Очистить только новый сегмент, прежде чем создавать корни GC.
def adapt_stack(source):
    before = "ns = mallocz(l, 0);"
    if source.count(before) != 2:
        raise ValueError("migration stack allocation changed")
    return ('#include "debugger/migration_source.h"\n' +
            source.replace(before, "ns = mallocz(l, dvm_migration_source_enabled);"))


# EN: Initialize guest scalar padding and array payloads before they can be captured.
# RU: Инициализировать скалярные промежутки и массивы до возможного снимка.
def adapt_heap(source):
    start = source.index("\nheap(Type *t)\n")
    point = "\tif(t->np)\n\t\tinitmem(t, H2D(void*, h));"
    offset = source.index(point, start)
    source = source[:offset] + (
        "\tif(dvm_migration_source_enabled) {\n"
        "\t\tmemset(H2D(void*, h), 0, t->size);\n\t}\n"
    ) + source[offset:]
    array = "\ta->data = (uchar*)a + sizeof(Array);\n\tinitarray(t, a);"
    if source.count(array) != 1:
        raise ValueError("migration array allocation changed")
    return ('#include "debugger/migration_source.h"\n' + source.replace(
        array,
        "\ta->data = (uchar*)a + sizeof(Array);\n"
        "\tif(dvm_migration_source_enabled) {\n"
        "\t\tmemset(a->data, 0, (size_t)t->size * sz);\n\t}\n\tinitarray(t, a);"
    ))
