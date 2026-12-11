/* Copyright (c) 2026 bhgv
 * EN: Native ProgramEditor methods used by source TextFields.
 * RU: Нативные методы ProgramEditor для полей исходника.
 */
#ifndef FVM_PROGRAM_EDITOR_HPP
#define FVM_PROGRAM_EDITOR_HPP
#include "flashvm/value.h"

FVM_Result fvm_program_editor_state(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *, void *);
FVM_Result fvm_program_editor_show(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *, void *);
#endif
