# Copyright (c) 2026 bhgv

# EN: Install checked source-only hooks in the hosted interpreter.
# RU: Установить проверенные хуки источника в хостовом интерпретаторе.
def adapt_xec(source):
    edits = [
        ("\t\tint interpreter_only = dvm_debug_enabled && dvm_debug_interpreter_only();",
         "\t\tint interpreter_only = dvm_debug_enabled && dvm_debug_interpreter_only();\n"
         "\t\tif(dvm_migration_source_enabled &&\n"
         "\t\t   (op == IFRAME || op == IMFRAME || op == ILOAD || op == IMCALL || op == IRET)) {\n"
         "\t\t\tinterpreter_only = 1;\n\t\t}", 1),
        ("\t\tvmdecode(&fetched);", "\t\tvmdecode(&fetched);\n"
         "\t\tif(dvm_migration_source_enabled) {\n"
         "\t\t\tdvm_debug_migration_begin(op, &DVM_R);\n\t\t}", 1),
        ("\t\t/* Commit changes to the root geometry before the next safepoint. */",
         "\t\tif(dvm_migration_source_enabled) {\n"
         "\t\t\tdvm_debug_migration_end(instruction_engine == DVM_INSTRUCTION_TRANSLATED);\n\t\t}\n"
         "\t\t/* Commit changes to the root geometry before the next safepoint. */", 1),
        ("\tf = (Frame*)DVM_R.SP;\n\tDVM_R.SP =",
         "\tf = (Frame*)DVM_R.SP;\n\tif(dvm_migration_source_enabled) {\n"
         "\t\tmemset(f, 0, size);\n\t}\n\tDVM_R.SP =", 2),
        ("\tmemmove(destination, &ml, sizeof(ml));\n\tdestroy(t);",
         "\tmemmove(destination, &ml, sizeof(ml));\n"
         "\tif(dvm_migration_source_enabled) {\n"
         "\t\tdvm_debug_migration_import(current->m, ml, (int)index);\n\t}\n\tdestroy(t);", 1),
        ("\tdeparted = DVM_R.M;\n\tDVM_R.FP = links.fp;",
         "\tdeparted = DVM_R.M;\n\tif(dvm_migration_source_enabled) {\n"
         "\t\tdvm_debug_migration_pop(f, type);\n\t}\n\tDVM_R.FP = links.fp;", 1),
        ("\t\tentry.u.runt(f);",
         "\t\tentry.u.runt(f);\n\t\tif(dvm_migration_source_enabled) {\n"
         "\t\t\tdvm_debug_migration_pop(f, entry.frame);\n\t\t}", 1),
    ]
    for before, after, count in edits:
        if source.count(before) != count:
            raise ValueError("migration interpreter boundary changed: " + before)
        source = source.replace(before, after)
    return '#include "debugger/migration_source.h"\n' + source


# EN: Clear only the newly allocated extent, before creating mapped roots.
# RU: Очистить только новый сегмент, прежде чем создавать корни GC.
def adapt_stack(source):
    before = "ns = mallocz(l, 0);"
    if source.count(before) != 2:
        raise ValueError("migration stack allocation changed")
    return ('#include "debugger/migration_source.h"\n' +
            source.replace(before, "ns = mallocz(l, dvm_migration_source_enabled);"))
