/* Copyright (c) 2026 bhgv
 * EN: Owner-thread host snapshots of the current Stage3D software planes.
 * RU: Снимки текущей программных плоскостей Stage3D для потока владельца.
 */
#ifndef FLASHVM_STAGE3D_H
#define FLASHVM_STAGE3D_H
#include "graphics_device.h"
#ifdef __cplusplus
extern "C"
{
#endif


/* EN: Copy device info for an admitted index, or NOT_FOUND when no
 * live Context3D exists. out has exact struct_size and remains unchanged on error.
 * Call on the VM owner outside execution/rendering and GC callbacks.
 * RU: Скопировать info устройства допустимого index, либо NOT_FOUND
 * без живого Context3D. out точного размера, при ошибке не меняется.
 * Вызов у владельца VM вне исполнения/вывода и callback GC. */
FVM_API FVM_Result fvm_stage3d_info(FVM_Context *context, unsigned int index, FVM_GraphicsDeviceInfo *out);


/* EN: Copy the live plane's device budget into exact-size out. Same owner
 * and index rules as info. No callbacks. Preserve output on failure.
 * RU: Прочитать бюджет живой плоскости в out точного размера. Владелец
 * и индекс как у info. Без обратных вызовов. Ошибка сохраняет out. */
FVM_API FVM_Result fvm_stage3d_memory(FVM_Context *context, unsigned int index, FVM_GraphicsMemory *out);


/* EN: Copy last presented packed top-first RGBA8 to caller storage with
 * sufficient capacity. No device handle leaves VM. Same restrictions as info.
 * RU: Скопировать показанный плотный RGBA8 сверху вниз в достаточную память
 * вызывающего. Дескриптор устройства не покидает VM. Ограничения как у info. */
FVM_API FVM_Result fvm_stage3d_readback(FVM_Context *context, unsigned int index, void *pixels, size_t capacity);



/* EN: Composite the last presented visible Stage3D planes onto an existing
 * straight RGBA8 raster. The caller owns dst and supplies finite invertible
 * stage-to-raster view. Clip using pixel centers, source-over, nearest
 * sampling, optional host alpha; never read active back/texture. No device or storage escapes.
 * Missing, hidden, unconfigured and nonfinite placements are skipped.
 * Validation/readback failures preserve dst; owner outside VM/GC callbacks.
 * RU: Наложить показанные видимые слои Stage3D на straight RGBA8
 * хоста. dst принадлежит вызывающему; view конечное обратимое отображение
 * Stage в растр. Отсечение центрами пикселей, nearest и режим alpha хоста; не
 * читать активную back/texture. Дескриптор и память не выдаются.
 * Нет слоя, скрыт, не настроен или нечисловое положение — пропуск.
 * Ошибка проверки/чтения сохраняет dst; владелец вне VM/GC callback. */
struct FVM_Affine;
FVM_API FVM_Result fvm_stage3d_composite(FVM_Context *context, FVM_RasterSurface *dst,
    const struct FVM_Affine *view);


#define FVM_STAGE3D_MAX_PLANES 4U     /* EN: CPU plane capacity / RU: Вместимость CPU-слоёв. */
#define FVM_STAGE3D_DEFAULT_PLANES 1U /* EN: Embedding default / RU: По умолчанию для встраивания. */


/* EN: Set the owner context's logical plane count (0..4) and presentation
 * alpha policy (0=opaque historical viewport; 1=standalone source-over).
 * Reducing count invalidates removed guest handles and drops their devices
 * and requests. Growth is lazy; surviving planes keep identity. Policy
 * persists through movie replacement. Does not alter texture/readback alpha.
 * Owner thread, outside VM/GC callbacks. Invalid input changes nothing.
 * RU: Установить число слоёв контекста (0..4) и режим альфы вывода
 * (0=непрозрачный исторический viewport; 1=source-over автономного хоста).
 * При уменьшении устаревают удалённые обёртки, устройства и запросы.
 * Рост ленивый; оставшиеся слои сохраняют идентичность. Политика остаётся
 * при замене фильма. Не меняет альфу текстур/чтения. Поток владельца вне
 * VM/GC callback. Неверные аргументы ничего не меняют. */
FVM_API FVM_Result fvm_stage3d_configure(FVM_Context *context, unsigned int count, int alpha);


/* EN: Read current count and alpha policy into distinct caller-owned outputs;
 * both are required. No allocation, callback, or mutation.
 * RU: Прочитать число плоскостей и режим альфы в разные выходные переменные;
 * обе обязательны. Без выделения, callback и изменений. */
FVM_API FVM_Result fvm_stage3d_get_config(FVM_Context *context, unsigned int *count, int *alpha);


/* EN: Opt into the CPU-only baselineExtended reference profile for future
 * context generations. Zero disables; otherwise per-device bytes in
 * [96 MiB, 256 MiB], not above the configured runtime byte limit. Does not
 * advertise hardware or change live devices. Owner thread, outside callbacks.
 * RU: Включить CPU-профиль baselineExtended для будущих поколений. Ноль
 * отключает, иначе бюджет устройства 96..256 МиБ, не выше лимита runtime.
 * Не объявляет GPU и не меняет живые устройства. Владелец вне callback. */
FVM_API FVM_Result fvm_stage3d_configure_extended_reference(FVM_Context *context, unsigned long byte_limit);


/* EN: Set the CPU budget for future Standard (SWF25+) and
 * Standard Constrained (SWF27+) requests. Zero disables (default), otherwise 96..256 MiB in bytes within
 * the runtime limit. No hardware matching. Owner thread outside callbacks.
 * RU: Задать бюджет CPU для будущих запросов Standard (SWF25+)
 * и Standard Constrained (SWF27+). Ноль выключает (по умолчанию), иначе 96..256 МиБ в
 * байтах в пределах лимита VM. Без GPU. Поток владельца вне callback. */
FVM_API FVM_Result fvm_stage3d_configure_standard_reference(FVM_Context *context, unsigned long byte_limit);


/* EN: Report loss of one live Stage3D device on the VM owner thread, outside
 * guest/GC/provider callbacks. Expire this context's resources and old
 * requests, retain the plane handle and enqueue one automatic creation
 * event for a fresh device at a later render boundary. No synchronous guest
 * execution. Other planes unchanged. NOT_FOUND if no live device.
 * RU: Сообщить о потере живого устройства index у владельца VM вне
 * callback гостя/GC/провайдера. Удалить ресурсы прежнего контекста и его
 * запросы, сохранить объект плоскости и запланировать одно новое создание
 * на будущей границе вывода. Без синхронного исполнения гостя. Остальные слои
 * неизменны. NOT_FOUND без живого устройства. */
FVM_API FVM_Result fvm_stage3d_lose(FVM_Context *context, unsigned int index);

#ifdef __cplusplus
}
#endif
#endif
