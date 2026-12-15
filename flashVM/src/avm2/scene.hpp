/* Copyright (c) 2026 bhgv
 * [GC:] EN: Construct AVM2 instances on the existing native movie timeline.
 * RU: Создавать экземпляры AVM2 на существующем нативном таймлайне.
 */
#ifndef FVM_AVM2_SCENE_HPP
#define FVM_AVM2_SCENE_HPP
#include "activation.hpp"

namespace fvm_avm2
{

/* EN: Test whether this binding's tag has been reached by frame registration.
 * RU: Проверить, достигла ли регистрация кадров тега привязки символа. */
bool symbol_visible(const FVM_AVM2Movie &movie, const Class &klass);


/* [GC:] EN: Allocate and initialize an authored instance of index from domain's dictionary.
 * The caller roots token and args. Publish out on success after the constructor returns.
 * RU: Выделить и инициализировать экземпляр класса index из словаря domain.
 * Вызывающий удерживает token и args. Опубликовать out после успешного конструктора. */
FVM_Result construct_class_value(Script &script, FVM_AVM2Movie &domain, size_t index, const FVM_Value &token,
                                 size_t count, const FVM_Value *args, size_t available, unsigned int depth,
                                 FVM_Value &out);

/* [GC:] EN: Materialize and construct this parent frame's current authored children.
 * RU: Подготовить и вызвать конструкторы авторских потомков текущего кадра parent. */
FVM_Result construct_children(Script &script, FVM_Object *parent, size_t available, unsigned int depth);


/* [GC:] EN: Construct child only while freshly projected under container. The rooted
 * receiver and owner's script share available bytes and propagate construction errors.
 * RU: Вызвать конструктор нового child, пока он размещён в container. Удерживаемый
 * объект и скрипт владельца делят бюджет available и передают ошибки построения. */
FVM_Result construct_frame_child(Script &script, FVM_Object &container, FVM_Object &child, size_t available);


/* [GC:] EN: In domain on the owner thread, construct optional child and refresh fields on
 * container. The construction queue roots the arguments. Pass on execution and budget errors.
 * RU: В домене domain у владельца построить необязательный child и обновить поля
 * container. Очередь удерживает аргументы. Передать ошибки исполнения и бюджета. */
FVM_Result finalize_frame_placement(FVM_Object &container, FVM_Object *child, FVM_Object &domain,
                                    FVM_ExecutionWorkScope &work);


/* [GC:] EN: Initialize clip and invoke its constructor. token, if supplied by ABC
 * construction, is the rooted class object, which can still be in its cinit.
 * RU: Подготовить clip и вызвать конструктор. token из ABC — удерживаемый
 * объект класса, который может ещё выполнять свой cinit. */
FVM_Result construct_instance(Script &script, FVM_Object *clip, size_t index, size_t count, const FVM_Value *args,
                              size_t available, unsigned int depth, const FVM_Value *token = 0);


/* EN: Set up a fresh native clip's first frame before exposing it to an AVM2 initializer.
 * RU: Подготовить первый кадр нового клипа до его передачи инициализатору AVM2. */
FVM_Result prepare_scene(FVM_Context *context, FVM_Object *clip);
}


/* EN: Report that the native scene for this clip's first frame was already constructed.
 * RU: Проверить, подготовлена ли нативная сцена первого кадра клипа. */
bool fvm_avm2_scene_prepared(FVM_Object *content, unsigned long frame);
#endif
