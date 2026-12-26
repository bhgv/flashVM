/* Copyright (c) 2026 bhgv
 * EN: Check effective native detachment in the Stage or drawing-root basis.
 * RU: Проверить отсоединение в базисе Stage или корня рисования.
 */
#include "movieclip_scene.hpp"
#include "movieclip_storage.hpp"
#include "flashvm/execution.h"
#include <new>


/* EN: See movieclip_scene.hpp. Stop before inspecting an excluded drawing root.
 * RU: См. movieclip_scene.hpp. Не проверять признак отсоединения корня рисования. */
FVM_Result fvm_movieclip_scene_removed_until(FVM_Context *c, FVM_Object *clip, FVM_Object *root, bool *out)
{
    if (!c || !clip || !out || (root && root->owner != c))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        unsigned int visited = 0; /* EN: Bound parent traversal. / RU: Ограничить обход предков. */
        bool removed = false; /* EN: A detached node below root. / RU: Отсоединённый узел ниже root. */
        for (FVM_Object *node = clip; node; node = fvm_movieclip_storage::parent(node))
        {
            if (++visited > FVM_MOVIECLIP_REMOVE_MAX_ANCESTORS)
            {
                return FVM_ERROR;
            }
            if (node == root)
            {
                *out = removed;
                return FVM_OK;
            }
            FVM_Value marker; /* EN: Native detached flag. / RU: Нативный флаг отсоединения. */
            FVM_Result status = fvm_exec_clip_detached(c, node, &marker);
            if (status != FVM_OK)
            {
                return status;
            }
            if (marker.boolean)
            {
                if (!root)
                {
                    *out = true;
                    return FVM_OK;
                }
                removed = true;
            }
        }
        if (root)
        {
            return FVM_INVALID_ARGUMENT;
        }
        *out = false;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN: See movieclip_scene.hpp. Stage traversal has no excluded root.
 * RU: См. movieclip_scene.hpp. При обходе Stage нет исключённого корня. */
FVM_Result fvm_movieclip_scene_removed(FVM_Context *c, FVM_Object *clip, bool *out)
{
    return fvm_movieclip_scene_removed_until(c, clip, 0, out);
}
