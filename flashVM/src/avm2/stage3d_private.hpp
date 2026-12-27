/* Copyright (c) 2026 bhgv
 * EN: Managed Stage3D slots and private context lifecycle operations.
 * RU: Управляемые поля Stage3D и закрытые операции жизненного цикла контекста.
 */
#ifndef FVM_AVM2_STAGE3D_PRIVATE_HPP
#define FVM_AVM2_STAGE3D_PRIVATE_HPP
#include "stage3d_objects.hpp"
#include "library_values.hpp"
#include "flashvm/graphics_buffer.h"

namespace fvm_avm2
{
const unsigned long Stage3DPlaneSlot = 7; /* EN: After StageVideo slots 3..6. RU: После StageVideo 3..6. */
const unsigned long PlaneStage = LibraryFirst; /* EN: Reciprocal Stage edge. RU: Обратная связь Stage. */
const unsigned long PlaneContext = LibrarySecond; /* EN: Published context. RU: Опубликованный контекст. */
const unsigned long PlanePending = LibraryThird; /* EN: Count of pending requests. RU: Число ожидающих запросов. */
const unsigned int PlanePendingLimit = 1024; /* EN: Bounded backlog. RU: Ограниченная очередь. */
const unsigned long PlaneX = LibraryFourth; /* EN: Horizontal position. RU: Положение по x. */
const unsigned long PlaneY = LibraryFifth; /* EN: Vertical position. RU: Положение по y. */
const unsigned long PlaneVisible = LibrarySixth; /* EN: Visibility flag. RU: Видимость. */
const unsigned long ContextPlane = LibraryFirst; /* EN: Context's owning plane. RU: Плоскость контекста. */


/* EN: Keep the native device identity alive until every buffer lease is gone.
 * Device disposal clears device immediately; no lease can use a recycled pointer.
 * RU: Сохранять идентичность устройства до удаления всех буферов.
 * Dispose немедленно обнуляет устройство; повторное использование адреса безопасно. */
struct Stage3DDeviceOwner
{
    FVM_GraphicsDevice *device; /* Live device or null / Живое устройство либо null. */
    size_t refs; /* Context and buffer leases / Контекст и буферы. */
};

/* EN: Release a retained owner record, not its live device.
 * RU: Освободить запись владельца, но не его живое устройство. */
void release_stage3d_owner(Stage3DDeviceOwner *owner);

/* EN: Borrow the exact live owner's record, after checking publication.
 * RU: Заимствовать точную живую запись после проверки публикации. */
Stage3DDeviceOwner *context3d_owner(FVM_Object &handle);

/* [GC:] EN: Shared guest buffer factory and dispatch; native payload via C ABI.
 * RU: Общая фабрика и вызовы буферов; нативные данные через C ABI. */
FVM_Result create_stage3d_buffer(FVM_Object &context, GlobalNative id, fvm_detail::vector<FVM_Value> &values, FVM_Value &out);
FVM_Result call_stage3d_buffer(FVM_Object &buffer, GlobalNative id, const FVM_Value &name,
                               fvm_detail::vector<FVM_Value> &values);

/* EN: Check the exact current managed Stage/plane identity.
 * RU: Проверить точную идентичность текущих Stage и плоскости. */
bool stage3d_live(FVM_Object &plane);


/* EN: Borrow a device only for the exact published, live context.
 * RU: Заимствовать устройство только для точного живого контекста. */
FVM_GraphicsDevice *context3d_live(FVM_Object &handle);


/* EN: Retire this context immediately; repeated disposal is harmless.
 * RU: Немедленно удалить контекст; повторное удаление безвредно. */
void context3d_dispose(FVM_Object &handle);


/* EN: Schedule a request for the next presentation boundary.
 * RU: Запланировать запрос на следующую границу вывода. */
FVM_Result stage3d_request(FVM_Object &plane);


/* [GC:] EN: Map a missing/invalid device call to a guest exception.
 * RU: Преобразовать отказ операции устройства в исключение гостя. */
FVM_Result context3d_result(FVM_Context *context, FVM_Result result);
}
#endif
