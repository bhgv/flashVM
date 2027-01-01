/* Copyright (c) 2027 bhgv
 * EN: Bidirectional GPU-side ordering for a reusable preview texture.
 * RU: Двусторонняя синхронизация на GPU для переиспользуемой текстуры.
 */
#include "egl_shared.hpp"
#include "egl_private.hpp"

/* EN: GL_TIMEOUT_IGNORED is all ones. Avoid the ULL suffix in GLES headers under strict C++98.
 * RU: Все биты GL_TIMEOUT_IGNORED равны единице. В строгом C++98 избегаем суффикса ULL. */
static const GLuint64 ServerWaitForever = static_cast<GLuint64>(-1);


/* EN/RU: See egl_shared.hpp / См. egl_shared.hpp. */
bool fvm_egl_host_current(const FvmEgl *owner)
{
    return owner && owner->peer != EGL_NO_CONTEXT && !owner->entered &&
        owner->api.queryAPI() == EGL_OPENGL_ES_API &&
        owner->api.getCurrentDisplay() == owner->display &&
        owner->api.getCurrentContext() == owner->peer;
}


/* EN: Insert a fence in the current queue. Flush it before switching contexts
 * so the other queue cannot wait forever for work still held by the client.
 * RU: Вставить барьер в текущую очередь и отправить до смены контекста,
 * чтобы другая очередь не ожидала ещё не отправленную работу. */
static GLsync submit(FvmEgl *owner)
{
    GLsync fence = owner->fence(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
    if (fence)
    {
        owner->flush();
    }
    return fence;
}


/* EN/RU: See egl_shared.hpp / См. egl_shared.hpp. */
bool fvm_egl_producer_enter(FvmEgl *owner)
{
    if (!fvm_egl_host_current(owner))
    {
        return false;
    }
    GLsync fence = submit(owner);
    if (!fence)
    {
        return false;
    }
    if (!fvm_egl_enter(owner))
    {
        owner->releaseSync(fence);
        return false;
    }
    owner->wait(fence, 0, ServerWaitForever);
    owner->releaseSync(fence);
    if (owner->gl.glGetError() != GL_NO_ERROR)
    {
        fvm_egl_leave(owner);
        return false;
    }
    return true;
}


/* EN/RU: See egl_shared.hpp / См. egl_shared.hpp. */
bool fvm_egl_producer_leave(FvmEgl *owner)
{
    if (!owner || !owner->entered)
    {
        return false;
    }
    GLsync fence = submit(owner);
    fvm_egl_leave(owner);
    if (!fence || !fvm_egl_host_current(owner))
    {
        if (fence && fvm_egl_enter(owner))
        {
            owner->releaseSync(fence);
            fvm_egl_leave(owner);
        }
        return false;
    }
    owner->wait(fence, 0, ServerWaitForever);
    owner->releaseSync(fence);
    return true;
}
