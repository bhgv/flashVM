/* Copyright (c) 2026 bhgv
 * EN: Managed Stage3D slots and private context lifecycle operations.
 * RU: Управляемые поля Stage3D и закрытые операции жизненного цикла контекста.
 */
#ifndef FVM_AVM2_STAGE3D_PRIVATE_HPP
#define FVM_AVM2_STAGE3D_PRIVATE_HPP
#include "stage3d_objects.hpp"
#include "library_values.hpp"
#include "flashvm/graphics_vertex.h"
#include "flashvm/graphics_program2.h"

#define FVM_STAGE3D_REGISTER_COMPONENTS 4U /* EN: xyzw lanes / RU: Компоненты xyzw. */

namespace fvm_avm2
{
const unsigned long Stage3DPlaneSlot = 7; /* EN: First of four Stage slots 7..10. RU: Первый из четырёх слотов Stage. */
const unsigned long PlaneStage = LibraryFirst; /* EN: Reciprocal Stage edge. RU: Обратная связь Stage. */
const unsigned long PlaneContext = LibrarySecond; /* EN: Published context. RU: Опубликованный контекст. */
const unsigned int PlanePendingLimit = 1024; /* EN: Bounded backlog. RU: Ограниченная очередь. */
const unsigned long PlaneX = LibraryFourth; /* EN: Horizontal position. RU: Положение по x. */
const unsigned long PlaneY = LibraryFifth; /* EN: Vertical position. RU: Положение по y. */
const unsigned long PlaneVisible = LibrarySixth; /* EN: Visibility flag. RU: Видимость. */
const unsigned long PlaneIndex = PlaneVisible + 1U; /* EN: Stable plane index. RU: Постоянный номер слоя. */
const unsigned long ContextProgram = LibrarySecond; /* [GC:] EN: Strong selected program edge. RU: Сильная связь с программой. */
const unsigned long ContextVertexFirst = LibraryThird; /* [GC:] EN: Eight strong vertex edges. RU: Восемь сильных связей вершин. */
const unsigned long ContextTextureFirst = ContextVertexFirst + FVM_GRAPHICS_AGAL_ATTRIBUTES; /* [GC:] EN: Sixteen strong fs edges. RU: Шестнадцать сильных связей fs. */
const unsigned long ContextRenderTarget = ContextTextureFirst + FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS; /* [GC:] EN: Strong target edge. RU: Сильная связь цели. */
const unsigned long ContextTargetNeedsClear = ContextRenderTarget + FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; /* EN: Historical texture first clear. RU: Первая очистка цели. */
const unsigned long ContextAtfFirst = ContextTargetNeedsClear + 1U; /* [GC:] EN: Pending ATF texture roots. RU: Ссылки ожидающих ATF. */
const unsigned int ContextAtfLimit = 32U; /* EN: Jobs per device. RU: Запросы на устройство. */
const unsigned long ContextProfile = ContextAtfFirst + ContextAtfLimit; /* EN: Immutable selected profile. RU: Неизменяемый профиль. */
const unsigned long ContextRelaxedTarget = ContextProfile + 1U; /* EN: FP15 texture scope. RU: Область цели FP15. */
const unsigned long ContextPlane = LibraryFirst; /* EN: Context's owning plane. RU: Плоскость контекста. */


/* [GC:] EN: Both target selection and use must allow skipping the first clear.
 * RU: Пропускать первую очистку должны разрешать и выбор цели, и вызывающий. */
bool stage3d_target_needs_clear(FVM_Object &handle);



/* EN: Check the exact current managed Stage/plane identity.
 * RU: Проверить точную идентичность текущих Stage и плоскости. */
bool stage3d_live(FVM_Object &plane);


/* EN: Native-only ownership record. Context disposal invalidates device
 * immediately; surviving managed buffers keep the record, never the device.
 * RU: Нативная запись владения. Context немедленно удаляет устройство;
 * оставшиеся буферы удерживают запись, но не устройство. */
struct Stage3DAtfJobs; /* EN: Private native job table. RU: Закрытая таблица запросов. */

struct Stage3DDeviceLease
{
    unsigned int width;  /* Requested logical width / Логическая ширина. */
    unsigned int height; /* Requested logical height / Логическая высота. */
    unsigned int max_width;  /* FP15 horizontal cap / Ограничение ширины FP15. */
    unsigned int max_height; /* FP15 vertical cap / Ограничение высоты FP15. */
    unsigned int samples; /* Backbuffer samples / Выборок на пиксель. */
    bool depth;          /* Backbuffer D24S8 / Буфер D24S8. */
    bool hidpi;          /* Track host density / Следить за плотностью. */
    bool zoom;           /* Track browser zoom / Следить за масштабом. */
    FVM_GraphicsDevice *device; /* Owned until context disposal / Устройство контекста. */
    Stage3DAtfJobs *atf; /* Native-only queue / Нативная очередь. */
    size_t owners; /* Context and buffer wrappers / Контекст и обёртки. */
    bool standard; /* CPU Standard subset / Подмножество Standard на CPU. */
    bool extended; /* Explicit reference profile / Явный эталонный профиль. */
    bool hardware_only; /* Match required a GPU / Запрос требовал GPU. */
    bool constrained; /* Immutable profile / Неизменяемый профиль. */
};


/* EN: Convert one logical side at the selected density and zoom. Reject requests
 * above maximum. A reduced maximum caps scaled growth before rounding to pixels.
 * RU: Пересчитать сторону с учётом плотности и масштаба. Отказать при запросе
 * выше maximum. Уменьшенный предел ограничивает рост до округления в пиксели. */
bool stage3d_pixels(unsigned int logical, double density, double zoom, unsigned int maximum, unsigned int &pixels);


/* EN: Drop one native lease reference; no managed-heap access.
 * RU: Снять одну нативную ссылку, не обращаясь к управляемой куче. */
void release_stage3d_lease(Stage3DDeviceLease *lease);


/* EN: Borrow the lease of an exact current Context3D, or null.
 * RU: Заимствовать запись точного текущего Context3D либо null. */
Stage3DDeviceLease *context3d_live_lease(FVM_Object &handle);


/* [GC:] EN: Resolve an exact current lease's live IndexBuffer3D token.
 * RU: Получить токен IndexBuffer3D текущей записи владения. */
FVM_Result stage3d_index_handle(FVM_Context *context, Stage3DDeviceLease *lease,
    const FVM_Value &value, FVM_GraphicsHandle &out);


/* EN: Return pipeline method arity, or NO_METHOD.
 * RU: Вернуть арность метода pipeline либо NO_METHOD. */
size_t stage3d_pipeline_arity(GlobalNative id, const FVM_Value &name);


/* EN: Required arguments for a known pipeline method; others use exact arity.
 * RU: Обязательные аргументы метода pipeline; остальным нужна точная арность. */
size_t stage3d_pipeline_minimum(GlobalNative id, const FVM_Value &name);


/* EN: Look up a coerced exact Face/CompareMode string; negative if missing.
 * RU: Найти приведённую точную строку Face/CompareMode; иначе отрицательное. */
int stage3d_face_selector(const FVM_Value &value);
int stage3d_compare_selector(const FVM_Value &value);


/* [GC:] EN: Coerce the four rooted arguments before accessing the device.
 * RU: Преобразовать четыре удерживаемых аргумента до доступа к устройству. */
FVM_Result call_stage3d_sampler(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values);


/* [GC:] EN: Convert rooted stencil arguments including optional defaults.
 * RU: Привести удерживаемые аргументы stencil с необязательными defaults. */
FVM_Result call_stage3d_stencil(FVM_Object &handle, const FVM_Value &name,
    fvm_detail::vector<FVM_Value> &values);


/* [GC:] EN: Coerce rooted pipeline arguments, then call the common C edits.
 * RU: Привести удерживаемые аргументы pipeline и вызвать общие изменения C. */
FVM_Result call_stage3d_pipeline(FVM_Object &handle, const FVM_Value &name,
    fvm_detail::vector<FVM_Value> &values);


/* [GC:] EN: Submit rooted draw arguments through the common C API and work budget.
 * RU: Передать удерживаемые аргументы рисования в общий C API и бюджет. */
FVM_Result call_stage3d_draw(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values,
    FVM_ExecutionWorkScope &work);


/* EN: Return exact buffer operation arity, or FVM_AVM2_NO_METHOD.
 * RU: Вернуть точное число параметров операции буфера либо FVM_AVM2_NO_METHOD. */
size_t stage3d_buffer_arity(GlobalNative id, const FVM_Value &name, FVM_Context *context);


/* EN: Minimum admitted arity; vertex selection has two optional arguments.
 * RU: Минимальная арность; выбор вершины имеет два необязательных аргумента. */
size_t stage3d_buffer_minimum(GlobalNative id, const FVM_Value &name);


/* [GC:] EN: Execute a rooted geometry factory or method within work budget.
 * RU: Выполнить удерживаемую фабрику/операцию геометрии в бюджете работы. */
FVM_Result call_stage3d_buffer(FVM_Object &handle, GlobalNative id, const FVM_Value &name,
    fvm_detail::vector<FVM_Value> &values, FVM_Value &out, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Resolve an exact current lease's live TextureBase native token.
 * The caller roots value and completes all reentrant coercion first.
 * RU: Получить токен TextureBase текущей записи. Вызывающий удерживает
 * value и завершает все преобразования с возможным повторным входом. */
FVM_Result stage3d_texture_handle(FVM_Context *context, Stage3DDeviceLease *lease,
    const FVM_Value &value, FVM_GraphicsHandle &out);


/* [GC:] EN: Validate and charge an absolute ATF prefix, then upload or
 * snapshot it for owner-boundary publication. Both wrappers are rooted.
 * RU: Проверить и учесть абсолютный префикс ATF, затем загрузить либо
 * скопировать для публикации владельцем. Обе обёртки удерживаются. */
FVM_Result stage3d_upload_atf(FVM_Object &wrapper, FVM_Object &owner,
    Stage3DDeviceLease &lease, FVM_GraphicsHandle texture, const FVM_Value &source,
    size_t offset, bool async, FVM_ExecutionWorkScope &work);


/* EN: Check whether this exact native token has an admitted job.
 * RU: Проверить наличие допущенного запроса для точного токена. */
bool stage3d_atf_pending(const Stage3DDeviceLease &lease, FVM_GraphicsHandle texture);


/* [GC:] EN: Snapshot validated bytes and publish one strong pending wrapper edge.
 * RU: Скопировать проверенные байты и опубликовать сильную ссылку обёртки. */
FVM_Result stage3d_atf_enqueue(FVM_Object &wrapper, FVM_Object &owner,
    Stage3DDeviceLease &lease, FVM_GraphicsHandle texture, const void *data, size_t bytes, size_t cap);


/* [GC:] EN: Cancel this token and remove its root, without waiting.
 * RU: Отменить токен и снять ссылку, не ожидая. */
void stage3d_atf_cancel(FVM_Object &owner, Stage3DDeviceLease &lease, FVM_GraphicsHandle texture);


/* [GC:] EN: Drop all pending managed edges before explicit context retirement.
 * RU: Снять все управляемые ссылки перед явным удалением контекста. */
void stage3d_atf_drop_roots(FVM_Object &owner);


/* EN: Stop and release native queue; no managed-heap access during GC.
 * RU: Остановить и освободить нативную очередь без доступа к куче при GC. */
void stage3d_atf_stop(Stage3DDeviceLease &lease);


/* [GC:] EN: Select a rooted texture or return to back using common C scope.
 * RU: Выбрать удерживаемую текстуру или вернуть back через общий C API. */
FVM_Result call_stage3d_target(FVM_Object &handle, const FVM_Value &name,
    fvm_detail::vector<FVM_Value> &values, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Copy active reference color into one rooted writable BitmapData.
 * RU: Копировать активный цвет в удерживаемую изменяемую BitmapData. */
FVM_Result call_stage3d_readback(FVM_Object &handle, const FVM_Value &value,
    FVM_ExecutionWorkScope &work);


/* [GC:] EN: Release the managed target root and historical first-clear flag.
 * RU: Снять управляемую ссылку цели и флаг первой очистки. */
void stage3d_drop_target(FVM_Object &handle);


/* EN: Maximum texture method arity; return NO_METHOD for unrelated names.
 * RU: Максимальная арность метода текстуры; NO_METHOD для других имён. */
size_t stage3d_texture_arity(GlobalNative id, const FVM_Value &name, FVM_Context *context = 0);


/* EN: Minimum required argument count of an admitted texture call.
 * RU: Минимальное число аргументов допущенного вызова текстуры. */
size_t stage3d_texture_minimum(GlobalNative id, const FVM_Value &name);


/* [GC:] EN: Execute a rooted texture operation with the owner's work budget.
 * RU: Выполнить удерживаемую операцию текстуры в бюджете владельца. */
FVM_Result call_stage3d_texture(FVM_Object &handle, GlobalNative id, const FVM_Value &name,
    fvm_detail::vector<FVM_Value> &values, FVM_Value &out, FVM_ExecutionWorkScope &work);


/* EN: Return maximum program arity or FVM_AVM2_NO_METHOD for unrelated names.
 * RU: Вернуть максимальную арность программы либо FVM_AVM2_NO_METHOD. */
size_t stage3d_program_arity(GlobalNative id, const FVM_Value &name);


/* EN: Return minimum admitted arity; vector/matrix have one optional argument.
 * RU: Вернуть минимальную арность; у vector/matrix один необязательный аргумент. */
size_t stage3d_program_minimum(GlobalNative id, const FVM_Value &name);


/* EN: Return maximum arity of a native constant upload, or NO_METHOD.
 * RU: Вернуть максимальную арность загрузки констант либо NO_METHOD. */
size_t stage3d_constant_arity(const FVM_Value &name);


/* [GC:] EN: Convert rooted arguments then copy one admitted register range.
 * RU: Привести удерживаемые аргументы, скопировать допустимый диапазон регистров. */
FVM_Result call_stage3d_constants(FVM_Object &handle, const FVM_Value &name,
    fvm_detail::vector<FVM_Value> &values, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Execute owner-local Program3D operations with rooted values.
 * RU: Выполнить локальные операции Program3D с удерживаемыми значениями. */
FVM_Result call_stage3d_program(FVM_Object &handle, GlobalNative id, const FVM_Value &name,
    fvm_detail::vector<FVM_Value> &values, FVM_Value &out, FVM_ExecutionWorkScope &work);


/* EN: Borrow a device only for the exact published, live context.
 * RU: Заимствовать устройство только для точного живого контекста. */
FVM_GraphicsDevice *context3d_live(FVM_Object &handle);


/* EN: Retire this context immediately; repeated disposal is harmless.
 * RU: Немедленно удалить контекст; повторное удаление безвредно. */
void context3d_dispose(FVM_Object &handle);


/* EN: Concrete profiles and an unsuccessful profile search.
 * RU: Профили запросов и неудачный поиск профиля. */
enum Stage3DRequestKind
{
    RequestBaseline,    /* Default profile / Обычный профиль. */
    RequestConstrained, /* Constrained / Ограниченный. */
    RequestExtended,    /* Explicit reference opt-in / Явное включение. */
    RequestHardwareMatch, /* No supported hardware choice / Нет подходящего профиля GPU. */
    RequestConstrainedThenBaseline, /* Use baseline if constrained busy / Запасной baseline. */
    RequestStandard,      /* CPU reference opt-in / Явное включение CPU. */
    RequestStandardConstrained, /* FP16 single output / Один выход FP16. */
    RequestStandardExtended /* FP17 declared, no provider / Объявлен FP17, нет провайдера. */
};


/* EN: Require the selected Standard family level (FP14 or FP16).
 * RU: Проверить уровень семейства Standard (FP14 либо FP16). */
bool stage3d_standard_caller(FVM_Context *context, const Stage3DDeviceLease *lease);


/* EN: Only full Standard admits MRT and the high sampler bank.
 * RU: Только полный Standard допускает MRT и старшие сэмплеры. */
bool stage3d_full_standard_caller(FVM_Context *context, const Stage3DDeviceLease *lease);


/* EN: Decode exact profile string under the active API gate.
 * RU: Распознать точную строку профиля с допуском вызывающего API. */
bool stage3d_decode_profile(FVM_Context *context, const FVM_Value &name, Stage3DRequestKind &kind);


/* EN: Copy policy and hardware requirement into an admitted profile request.
 * RU: Сохранить политику и требование GPU вместе с допущенным профилем. */
FVM_Result stage3d_enqueue_request(FVM_Object &plane, Stage3DRequestKind kind, int policy, bool hardware = false);


/* EN: Schedule a request for the next presentation boundary.
 * RU: Запланировать запрос на следующую границу вывода. */
FVM_Result stage3d_request(FVM_Object &plane, bool constrained = false);


/* EN: Drop queued requests on explicit disposal or retirement, owner only.
 * RU: Снять запросы при явном удалении или смене фильма, только владелец. */
void stage3d_clear_requests(FVM_Object &plane);


/* EN: Check proposed position and extent against logical Stage bounds.
 * RU: Проверить положение и размеры относительно логических границ Stage. */
bool stage3d_fits(FVM_Object &plane, double x, double y, unsigned int width, unsigned int height);


/* [GC:] EN: Map a missing/invalid device call to a guest exception.
 * RU: Преобразовать отказ операции устройства в исключение гостя. */
FVM_Result context3d_result(FVM_Context *context, FVM_Result result);
}
#endif
