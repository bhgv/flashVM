/* Copyright (c) 2027 bhgv
 * EN: Share textures with the current host GLES3 context while isolating
 * all preview raster and binding state in a private producer context.
 * RU: Делиться текстурами с текущим контекстом GLES3 хоста, изолируя
 * отрисовку и привязки просмотра в отдельном контексте производителя.
 */
#ifndef FVM_PORTS_GLES_EGL_SHARED_HPP
#define FVM_PORTS_GLES_EGL_SHARED_HPP
#include "egl_runtime.hpp"


/* EN: Borrow the current host context and display for the new owner's
 * lifetime. No EGL initialization, termination or host surface ownership.
 * Return null if sharing or GPU-side synchronization is unavailable.
 * RU: Заимствовать текущий контекст и дисплей хоста на срок жизни нового
 * владельца. Без инициализации и завершения EGL, без владения поверхностью
 * хоста. Вернуть null, если нет общего доступа или синхронизации GPU. */
FvmEgl *fvm_egl_open_shared();


/* EN: Check both borrowed identities without rebinding anything.
 * RU: Проверить обе заимствованные привязки без их изменения. */
bool fvm_egl_host_current(const FvmEgl *owner);


/* EN: Fence earlier host sampling and make the producer wait on GPU.
 * On failure leave the host current when possible. Serialize all access.
 * RU: Установить барьер за чтением хоста и ожидание в очереди производителя.
 * При отказе по возможности восстановить хост. Нужен последовательный доступ. */
bool fvm_egl_producer_enter(FvmEgl *owner);


/* EN: Flush a producer fence, restore the host and enqueue its wait.
 * False means that the image cannot be consumed or the owner reused.
 * RU: Отправить барьер производителя, восстановить хост и поставить ожидание.
 * При false нельзя читать изображение или повторно использовать владельца. */
bool fvm_egl_producer_leave(FvmEgl *owner);

#endif
