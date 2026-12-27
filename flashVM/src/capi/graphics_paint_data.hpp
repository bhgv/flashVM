/* Copyright (c) 2026 bhgv
 * EN: Decode raw solid/bitmap records and complete stroke descriptors.
 * RU: Декодировать solid/bitmap записи и полные дескрипторы обводки.
 */
#ifndef FVM_GRAPHICS_PAINT_DATA_HPP
#define FVM_GRAPHICS_PAINT_DATA_HPP
#include "../core/execution_work_scope.hpp"

FVM_Result fvm_graphics_batch_solid(FVM_Object &record, FVM_Object &data);

FVM_Result fvm_graphics_batch_bitmap(FVM_Context *context, FVM_Object &record,
    FVM_Object &data, bool stroke);

/* [GC:] EN: Capture a typed GraphicsShaderFill in the private batch pen.
 * RU: Снять типизированный GraphicsShaderFill в закрытом пере пакета. */
FVM_Result fvm_graphics_batch_shader(FVM_Context *context, FVM_Object &record,
    FVM_Object &data, bool stroke);


/* [GC:] EN: Prepare one stroke inside the caller's unpublished batch state.
 * RU: Подготовить одну обводку в неопубликованном состоянии пакета вызывающего. */
FVM_Result fvm_graphics_batch_stroke(FVM_Context *context, FVM_ExecutionWorkScope &work,
    FVM_Object &record, FVM_Object &data, size_t &remaining);
#endif
