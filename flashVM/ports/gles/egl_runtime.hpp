/* Copyright (c) 2026 bhgv
 * EN: Private, run-time EGL owner and GLES 3.0 dispatch. No OS window or GL link.
 * RU: Закрытый владелец EGL и таблица GLES 3.0 без окна ОС и линковки с GL.
 */
#ifndef FVM_PORTS_GLES_EGL_RUNTIME_HPP
#define FVM_PORTS_GLES_EGL_RUNTIME_HPP
#include <stddef.h>
#include <GLES3/gl3.h>


/* EN: Required entry points, borrowed from the context until close.
 * RU: Обязательные функции, заимствованные у контекста до закрытия. */
struct FvmGl
{
#define FVM_GL_ENTRY(type, name) type name;
#include "gles_entries.inc"
#undef FVM_GL_ENTRY
};


struct FvmEgl;


/* EN: Test an isolated ES3 context with a triangle. Return its owner or NULL.
 * If allowSoftware is false, any software owner is for name reporting
 * and close only, without a draw. Test all potential hardware devices.
 * If provided, reason[capacity] gets a terminated diagnostic. May block in the driver.
 * RU: Проверить отдельный контекст ES3 на треугольнике. Вернуть владельца либо NULL.
 * При allowSoftware == false программный драйвер годится только для чтения
 * имени и закрытия без рисования. Возможные GPU всегда проверяются рисунком.
 * В reason[capacity], если задан, пишется строка с нулём. Драйвер может блокировать. */
FvmEgl *fvm_egl_open(char *reason, size_t capacity, bool allowSoftware = true);


/* EN: Bind the private context and save the current thread's EGL binding.
 * False means no GL calls are allowed. Serialize access to owner across threads.
 * RU: Сохранить привязку EGL текущего потока и включить свой контекст.
 * При false вызовы GL запрещены. Доступ потоков к owner строго по очереди. */
bool fvm_egl_enter(FvmEgl *owner);


/* EN: Restore this thread after a successful enter(owner), before handing off.
 * RU: Восстановить поток после успешного enter(owner), до передачи владения. */
void fvm_egl_leave(FvmEgl *owner);


/* EN: Destroy a detached owner on any thread. NULL is harmless.
 * RU: Удалить отвязанный owner в любом потоке. Допускается NULL. */
void fvm_egl_close(FvmEgl *owner);


/* EN: Borrow the driver's renderer name until owner closes, empty for NULL.
 * RU: Заимствовать имя рендерера до закрытия owner, пустое для NULL. */
const char *fvm_egl_renderer(FvmEgl *owner);


/* EN: Classify borrowed renderer name and optional EGL device extensions.
 * True when name is missing or the driver appears to be software.
 * RU: Проверить заимствованное имя и необязательные расширения устройства EGL.
 * True при отсутствии имени или признаках программного драйвера. */
bool fvm_egl_software_driver(const char *name, const char *extensions);


/* EN: True for an absent owner or a known software renderer.
 * RU: True для отсутствующего owner и известных программных рендереров. */
bool fvm_egl_software(FvmEgl *owner);


/* EN: Return the dispatch for use inside enter/leave only, or NULL for no owner.
 * RU: Вернуть таблицу для вызовов между enter и leave, при отсутствии owner — NULL. */
const FvmGl *fvm_egl_gl(FvmEgl *owner);

#endif
