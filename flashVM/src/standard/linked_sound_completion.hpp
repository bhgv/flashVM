/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain owner-side Sound receivers through native playback completion.
 * RU: Удерживать Sound в потоке владельца до завершения воспроизведения.
 */
#ifndef FVM_LINKED_SOUND_COMPLETION_HPP
#define FVM_LINKED_SOUND_COMPLETION_HPP /* Internal lifecycle contract. */
#include "../swf/script_sound.h"

/* [GC:] Send a non-reentrant numeric request without publishing VM pointers to a worker. */
FVM_Result fvm_linked_sound_deliver(FVM_Context *, FVM_Object *, FVM_ScriptSoundRequest &);
/* [GC:] Adopt a playback ticket after successful native submission. */
FVM_Result fvm_linked_sound_start(FVM_Context *, FVM_Object *, FVM_Object *, FVM_ScriptSoundRequest &);
/* [GC:] Discard unpublished completions and release pins on source/provider replacement. */
void fvm_linked_sound_clear(FVM_Context *);
#endif
