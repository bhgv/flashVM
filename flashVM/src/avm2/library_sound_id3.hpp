/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain parsed MP3 metadata on the typed Sound receiver.
 * RU: Сохранять метаданные MP3 у типизированного объекта Sound.
 */
#ifndef FVM_AVM2_LIBRARY_SOUND_ID3_HPP
#define FVM_AVM2_LIBRARY_SOUND_ID3_HPP
#include "flashvm/value.h"

namespace fvm_avm2
{
/* [GC:] EN: Link the typed receiver to the shared Sound state for the owner's load completion.
 * RU: Связать типизированный объект с общим состоянием Sound для завершения загрузки у владельца. */
void bind_sound_id3(FVM_Object &native, FVM_Object &sound);

/* [GC:] EN: Snapshot the executing source, then accept the current serial's trusted final location.
 * RU: Сохранить источник выполняемого фильма и принять доверенный конечный адрес текущего serial. */
FVM_Result reset_sound_id3(FVM_Object &native, FVM_Object *caller);
FVM_Result set_sound_response_location(FVM_Object &native, const char *bytes, size_t size);

/* [GC:] EN: Read allowed metadata or raise SecurityError for an ungranted response.
 * RU: Прочитать разрешённые метаданные или выдать SecurityError для ответа без допуска. */
FVM_Result read_sound_id3(FVM_Object &native, const FVM_Value &value, FVM_Value &out);


/* [GC:] EN: Require admitted final origin and a matching current caller before PCM exposure.
 * RU: До выдачи PCM потребовать допущенный конечный адрес и совпадение источника вызывающего. */
FVM_Result sound_pcm_access(FVM_Object &native, FVM_Object *caller);


/* [GC:] EN: Copy accessible tag text from validated encoded bytes. AVM1 Sound is unaffected.
 * RU: Скопировать доступный текст тегов из проверенных байтов. Sound AVM1 не меняется. */
FVM_Result prepare_sound_id3(FVM_Object &native, const void *input, size_t size);
}
#endif
