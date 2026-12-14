/* Copyright (c) 2026 bhgv
 * [GC:] EN: AS3 authored text metadata, text snapshots and native video surfaces.
 * RU: Данные авторского текста, его снимки и нативные видеоповерхности AS3.
 */
#ifndef FVM_AVM2_LIBRARY_SCENE_VALUES_HPP
#define FVM_AVM2_LIBRARY_SCENE_VALUES_HPP
#include "native_library.hpp"

class FVM_ExecutionWorkScope;

namespace fvm_avm2
{


/* [GC:] EN: Capture the visible ordered static text of a rooted display container.
 * RU: Скопировать статический текст удерживаемого контейнера в порядке отображения. */
FVM_Result text_snapshot(FVM_Object &clip, FVM_ExecutionWorkScope &work, FVM_Value &out);


/* [GC:] EN: Read a public scene value member; receiver stays rooted in its caller.
 * RU: Прочитать открытое свойство сцены; получателя удерживает вызывающий кадр. */
FVM_Result read_scene_value(const FVM_Value &receiver, GlobalNative id, const FVM_Value &name, FVM_Value &out);
FVM_Result write_scene_value(const FVM_Value &receiver, GlobalNative id, const FVM_Value &name, const FVM_Value &value);
size_t scene_value_arity(GlobalNative id, const FVM_Value &name);


/* [GC:] EN: Create or use a scene service with the caller's rooted operands and work limit.
 * RU: Создать или использовать службу сцены с удерживаемыми операндами и лимитом кадра. */
FVM_Result construct_video(Script &script, size_t count, const FVM_Value *args, FVM_Value &out);
FVM_Result call_video(FVM_Object &video, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out);
FVM_Result call_text_snapshot(FVM_Object &snapshot, const FVM_Value &name, size_t count, const FVM_Value *args,
                             FVM_ExecutionWorkScope &work, FVM_Value &out);
}
#endif
