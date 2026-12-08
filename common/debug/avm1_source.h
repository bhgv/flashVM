/* Copyright (c) 2026 bhgv
 * EN: Private source marks emitted only for an AVM1 debugging build.
 * RU: Служебные метки исходника только для отладочной сборки AVM1.
 */
#ifndef FVM_AVM1_SOURCE_MARK_H
#define FVM_AVM1_SOURCE_MARK_H

#define FVM_FIR_SOURCE_VALUE "%__fvm_source_" /* Reserved temporary in debug-only compiler output. */
#define FVM_AVM1_SOURCE_MARK "\036" "fvl:"    /* Non-source-literal prefix in an inert Push/Pop pair. */
#define FVM_AVM1_SOURCE_UNIT_MAX 4095U        /* Inclusive bound for the IDE's compilation unit ID. */
#define FVM_AVM1_SOURCE_LINE_MAX 16385U       /* Largest physical line of an admitted View source. */
#define FVM_AVM1_SOURCE_MARK_MAX 48U          /* Buffer including terminator: prefix, unit, line, ordinal. */
#define FVM_AVM1_SOURCE_PUSH 0x96U            /* Ordinary AVM1 Push with one string operand. */
#define FVM_AVM1_SOURCE_POP 0x17U             /* Discard the marker without mutating script bindings. */
#endif
