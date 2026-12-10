/* FlashVM: internal bridge between MovieClip instances and SWF display-list controls. */
#ifndef FVM_MOVIECLIP_SCENE_HPP
#define FVM_MOVIECLIP_SCENE_HPP /* Include guard for scene-control dispatch. */
#include "../core/runtime.hpp"

class FVM_ExecutionWorkScope; /* Shared budget of a media tick. */


/* [GC:] Return validated private clip state owned by its managed resource edge. */
FVM_Result fvm_movieclip_scene_state(FVM_Object *, FVM_Object **);


/* [GC:] Return a same-context child table; errors preserve output.
 * Bounded legacy-slot migration shares native work and precharges copies before mutation. */
FVM_Result fvm_movieclip_scene_children(FVM_Object *, FVM_Object **);


/* Place a new symbol with its decoded pose before invoking its registered constructor. */
FVM_Result fvm_movieclip_scene_insert(FVM_Context *, FVM_Object *parent, FVM_Object *placement, FVM_Object **out);


/* Update only explicitly present placement fields on an existing instance. */
FVM_Result fvm_movieclip_scene_update(FVM_Context *, FVM_Object *, FVM_Object *placement);


/* Replace static vector resources in place without exchanging a MovieClip timeline. */
FVM_Result fvm_movieclip_scene_replace(FVM_Context *, FVM_Object *, FVM_Object *placement);


/* Read effective native detachment through the parent chain; errors preserve output. */
FVM_Result fvm_movieclip_scene_removed(FVM_Context *, FVM_Object *, bool *out);


/* Force removal by the timeline, including authored depths, and stop the detached instance. */
FVM_Result fvm_movieclip_scene_remove(FVM_Context *, FVM_Object *);


/* [GC:] EN: Publish a same-owner, unparented child at the top native depth.
 * RU: Разместить потомка без родителя на верхней нативной глубине этого владельца. */
FVM_Result fvm_movieclip_scene_add(FVM_Context *, FVM_Object *parent, FVM_Object *child);


/* [GC:] EN: Enter the fresh child on the owner's existing work budget, outside any AVM2 activation.
 * RU: Исполнить первый кадр потомка с бюджетом владельца вне активации AVM2. */
FVM_Result fvm_movieclip_scene_enter_loaded(FVM_Context *, FVM_Object *, FVM_ExecutionWorkScope &);


/* Apply this frame's controls, reconstructing the display state on jumps and loop boundaries. */
FVM_Result fvm_movieclip_scene_run(FVM_Context *, FVM_Object *, unsigned long frame, bool loop);
#endif
