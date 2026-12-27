/* Copyright (c) 2026 bhgv
 * EN: Portable managed record of detached display shader parameters.
 * RU: Переносимая управляемая запись параметров независимого шейдера сцены.
 */
#ifndef FVM_CLIP_SHADER_STATE_HPP
#define FVM_CLIP_SHADER_STATE_HPP
#include "../render/display_effects.hpp"
#include "flashvm/value.h"

#define FVM_FILTER_TEXTURE_HEADER_BYTES 10U /* EN: index, channels, LE width/height. / RU: индекс, каналы, LE ширина/высота. */


/* EN: Admit copied PBJ bytes, exact numeric cells and packed textures in the list budget.
 * used receives the increased native payload size only on success.
 * RU: Допустить копии PBJ, точных числовых ячеек и текстур в бюджет списка.
 * used увеличивается на размер нативной нагрузки только при успехе. */
bool fvm_clip_shader_admit(const FVM_DisplayFilter &spec, size_t &used);


/* [GC:] EN: Encode spec in an unpublished owner-local record data; no live Shader
 * reference is retained. The caller roots data and discards it on failure.
 * RU: Кодировать spec в неопубликованной записи владельца data; без живой
 * ссылки Shader. Вызывающий удерживает data и отбрасывает при отказе. */
FVM_Result fvm_clip_shader_store(FVM_Object &data, const FVM_DisplayFilter &spec);


/* EN: Decode the owner-local record into fresh detached spec. Return status
 * without running ActionScript; discard spec on failure.
 * RU: Прочитать запись владельца в новый независимый spec. Вернуть статус
 * без запуска ActionScript; при отказе отбросить spec. */
FVM_Result fvm_clip_shader_restore(const FVM_Object &data, FVM_DisplayFilter &spec);
#endif
