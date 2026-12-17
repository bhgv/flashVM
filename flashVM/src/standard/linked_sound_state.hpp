/* Copyright (c) 2026 bhgv
 * [GC:] EN: Access internal Sound properties independently of user methods.
 * RU: Доступ к внутренним свойствам Sound независимо от методов пользователя.
 */
#ifndef FVM_LINKED_SOUND_STATE_HPP
#define FVM_LINKED_SOUND_STATE_HPP /* Private Sound state and transform methods. */
#include "../core/runtime.hpp"
#include "movieclip_storage.hpp"
#include "../swf/script_sound.h"

namespace fvm_linked_sound
{

/* [GC:] Separate native scalar and clip state from user Sound properties. */
enum Slot
{
    TARGET,    /* Optional destination MovieClip. */
    SOURCE,    /* Root defining the attached sound. */
    SOUND_ID,  /* Validated DefineSound identity. */
    INSTANCE,  /* Unique numeric identity for host controls. */
    DURATION,  /* Duration in milliseconds. */
    VOLUME,    /* Volume percentage. */
    MATRIX,    /* First of four indexed stereo routing coefficients. */
    SOURCE_FRAMES = MATRIX + FVM_SCRIPT_SOUND_MATRIX_SIZE, /* Retained independent source table. */
    SOURCE_LIBRARY /* Retained independent dictionary identity. */
};

/* [GC:] EN: Read or replace a clip's five local AS3 scalars on its owner thread.
 * RU: Прочитать или заменить пять локальных параметров AS3 в потоке владельца. */
void read_clip_transform(FVM_Object &clip, double *values);
FVM_Result write_clip_transform(FVM_Object &clip, const double *values);


/* [GC:] Borrow internal state only from an actual Sound receiver. */
FVM_Object *sound_state(FVM_Object *);
/* Copy one complete transform into a start or update request after coercion. */
void copy_transform(FVM_Object *, FVM_ScriptSoundRequest &);

/* [GC:] EN: Allocate or read the context-local identity of data's explicit clip, if any.
 * RU: Получить или выделить локальный идентификатор явно заданного клипа data. */
FVM_Result copy_scope(FVM_Context *, FVM_Object *data, FVM_ScriptSoundRequest &);

/* [GC:] EN: Compose routing for a Sound's destination and enclosing clips.
 * RU: Сложить матрицы Sound для клипа назначения и его предков. */
void copy_routing(FVM_Object *data, FVM_ScriptSoundRequest &);

/* [GC:] EN: Set the numeric identity of a validated independent library for the native mixer.
 * RU: Установить числовой идентификатор проверенной отдельной библиотеки для микшера. */
FVM_Result copy_dictionary(FVM_Context *, FVM_Object *library, FVM_ScriptSoundRequest &);
/* [GC:] AVM1 transform getters and setters, called with ordinary method ownership. */
FVM_Result get_pan(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);
FVM_Result set_pan(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);
FVM_Result set_volume(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);
FVM_Result get_transform(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);
FVM_Result set_transform(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);
}
#endif
