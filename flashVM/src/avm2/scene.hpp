/* Copyright (c) 2026 bhgv
 * [GC:] EN: Construct AVM2 instances on the existing native movie timeline.
 * RU: Создавать экземпляры AVM2 на существующем нативном таймлайне.
 */
#ifndef FVM_AVM2_SCENE_HPP
#define FVM_AVM2_SCENE_HPP
#include "activation.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Materialize and construct this parent frame's current authored children.
 * RU: Подготовить и вызвать конструкторы авторских потомков текущего кадра parent. */
FVM_Result construct_children(Script &script, FVM_Object *parent, size_t available, unsigned int depth);


/* [GC:] EN: Publish typed fields and call the selected class constructor on clip.
 * RU: Опубликовать типизированные поля и вызвать конструктор класса у clip. */
FVM_Result construct_instance(Script &script, FVM_Object *clip, size_t index, size_t count, const FVM_Value *args,
                              size_t available, unsigned int depth);


/* EN: Set up a fresh native clip's first frame before exposing it to an AVM2 initializer.
 * RU: Подготовить первый кадр нового клипа до его передачи инициализатору AVM2. */
FVM_Result prepare_scene(FVM_Context *context, FVM_Object *clip);
}


/* EN: Report that the native scene for this clip's first frame was already constructed.
 * RU: Проверить, подготовлена ли нативная сцена первого кадра клипа. */
bool fvm_avm2_scene_prepared(FVM_Object *content, unsigned long frame);
#endif
