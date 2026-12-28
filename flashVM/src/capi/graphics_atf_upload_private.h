/* Copyright (c) 2026 bhgv
 * EN: Shared ATF target validation and owner publication.
 * RU: Общие проверки и публикация ATF у владельца.
 */
#ifndef FVM_GRAPHICS_ATF_UPLOAD_PRIVATE_H
#define FVM_GRAPHICS_ATF_UPLOAD_PRIVATE_H
#include "graphics_atf_image_private.h"
#include "graphics_device_internal.h"


/* EN: Validate a live target against info and return its borrowed entry,
 * unchanged out on failure. device: owner; texture: live token; info:
 * validated ATF dimensions/format; out: entry. No provider or allocation.
 * RU: Проверить живую цель по info и вернуть заимствованную запись;
 * out неизменен при отказе. device — владелец, texture — токен,
 * info — проверенная разметка/формат, out — запись. Без callback/выделений. */
FVM_Result fvm_atf_target(FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    const FVM_GraphicsAtfInfo *info, DeviceBuffer **out);


/* EN: Submit full packed bytes once and dirty selected MSAA scope only if level zero changes.
 * device: owner; texture: matching live token; entry: validated borrowed
 * entry; first_level/levels: exact changed mip range on every face; pixels: stable full target bytes. Return exact callback status.
 * RU: Отправить полные байты один раз, пометить MSAA dirty только при изменении mip 0.
 * device — владелец, texture — токен, entry — проверенная запись,
 * first_level/levels — точный диапазон изменённых mip каждой грани, pixels — стабильные байты цели. Точный статус callback. */
FVM_Result fvm_atf_publish(FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    DeviceBuffer *entry, unsigned int first_level, unsigned int levels, const unsigned char *pixels);


#endif
