/* FlashVM: Public embedding API declarations: input.
 * File: include/flashvm/input.h.
 */

#ifndef FLASHVM_INPUT_H
/* Define FLASHVM INPUT H constant or compilation switch. */
#define FLASHVM_INPUT_H
#include "flashvm.h"
#include "input_limits.h"
#ifdef __cplusplus
extern "C"
{
#endif
/* A gesture is recognized by the host. FlashVM maps it to a synthetic mouse event. */
/* Define FVM_Gesture enum and its representation. */
typedef enum FVM_Gesture
{
    FVM_GESTURE_TAP = 1 /* Recognized gesture: tap. */,
    FVM_GESTURE_SWIPE = 2 /* Recognized gesture: swipe. */,
    FVM_GESTURE_WHEEL = 3 /* Recognized gesture: wheel. */
} FVM_Gesture;


/* Define FVM_MouseButton enum and its representation. */
typedef enum FVM_MouseButton
{
    FVM_MOUSE_NONE = 0 /* Mouse button or wheel state: none. */,
    FVM_MOUSE_LEFT = 1 /* Mouse button or wheel state: left. */,
    FVM_MOUSE_RIGHT = 2 /* Mouse button or wheel state: right. */,
    FVM_MOUSE_MIDDLE = 3 /* Mouse button or wheel state: middle. */,
    FVM_MOUSE_WHEEL_UP = 4 /* Mouse button or wheel state: wheel up. */,
    FVM_MOUSE_WHEEL_DOWN = 5 /* Mouse button or wheel state: wheel down. */
} FVM_MouseButton;


/* Define FVM_InputRule struct and its representation. */
typedef struct FVM_InputRule
{
    unsigned long struct_size; /* Size of this structure for API compatibility checks. */
    FVM_Gesture gesture;       /* Recognized gesture kind. */
    unsigned int fingers;      /* Number of fingers participating in the gesture. */
    int direction;             /* Direction of text or a recognized gesture. */
    FVM_MouseButton button;    /* Mouse button identifier. */
} FVM_InputRule;


/* Define FVM_InputEvent struct and its representation. */
typedef struct FVM_InputEvent
{
    FVM_Gesture gesture;  /* Recognized gesture kind. */
    unsigned int fingers; /* Finger count: 1 through FVM_INPUT_MAX_FINGERS. */
    int direction;        /* Direction of text or a recognized gesture. */
    double x;             /* Pointer X in native stage/world pixels. */
    double y;             /* Pointer Y in native stage/world pixels. */
} FVM_InputEvent;

/* direction: -1=left, 1=right, -2=up, 2=down, 0=any. */


/* Update input rule. */
FVM_API FVM_Result fvm_input_set_rule(FVM_Context *, const FVM_InputRule *);


/* Implement input map for this subsystem. */
FVM_API FVM_Result fvm_input_map(FVM_Context *, const FVM_InputEvent *, FVM_MouseButton *);


/* Host-driven input notifications; callback runs synchronously during dispatch.
     * A gesture is always reported, even if no mouse mapping exists.
     * Callback must not destroy its context; pointers are valid only during call.
     */
/* Define FVM_InputPhase enum and its representation. */
typedef enum FVM_InputPhase
{
    FVM_INPUT_BEGIN = 1 /* Input phase: begin. */,
    FVM_INPUT_UPDATE = 2 /* Input phase: update. */,
    FVM_INPUT_END = 3 /* Input phase: end. */
} FVM_InputPhase;


typedef void (*FVM_InputCallback)(FVM_Context *, const FVM_InputEvent *, FVM_InputPhase,
                                  FVM_MouseButton, void *);


/* Update input callback. */
FVM_API FVM_Result fvm_input_set_callback(FVM_Context *, FVM_InputCallback, void *);


/* Set a finite world-space pointer position without delivering an event or callback.
     * Invalid input preserves both coordinates; contexts own independent pointer state. */
FVM_API FVM_Result fvm_input_set_pointer(FVM_Context *, double world_x, double world_y);


/* Read the latest pointer position (initially zero). Outputs must be non-NULL and distinct;
     * invalid arguments preserve both outputs. Like other context input APIs, owning-thread only. */
FVM_API FVM_Result fvm_input_get_pointer(FVM_Context *, double *world_x, double *world_y);


/* Query whether the owner context has a focused, attached input TextField.
 * The host may enable platform text composition only while *enabled is true.
 * The query returns no borrowed object and releases stale detached focus. */
FVM_API FVM_Result fvm_input_accepts_text(FVM_Context *, int *enabled);


/* Commit counted UTF-8 input to the focused native input TextField on its VM owner thread.
 * Replace the selected UTF-16 interval at Unicode scalar boundaries and send onChanged.
 * bytes is borrowed for this call and may be NULL only if size is zero.
 * Selection/focus live in the context. No focused input field or no accepted scalars succeeds.
 * Invalid UTF-8, recursive scene dispatch or a GC/teardown phase returns INVALID_ARGUMENT.
 * Font, layout, allocation and callback errors propagate. Published edits survive callback errors. */
FVM_API FVM_Result fvm_input_dispatch_text(FVM_Context *, const char *bytes, size_t size);


/* EN: Text composition transitions reported by the host input method.
 * RU: Переходы композиции, полученные от системного метода ввода. */
typedef enum FVM_TextCompositionPhase
{
    FVM_TEXT_COMPOSITION_UPDATE = 1, /* Begin or replace the uncommitted UTF-8 reading. */
    FVM_TEXT_COMPOSITION_COMMIT = 2, /* Finish with the chosen UTF-8 candidate. */
    FVM_TEXT_COMPOSITION_CANCEL = 3  /* Discard the pending reading. */
} FVM_TextCompositionPhase;


/* EN: Deliver composition on the owner thread. UPDATE requires nonempty UTF-8.
 * COMMIT applies once, to the focus that received UPDATE. Cancel passes NULL and zero.
 * RU: Доставить композицию в потоке владельца. UPDATE принимает непустой UTF-8.
 * COMMIT применяется один раз к цели UPDATE. Для отмены передать NULL и ноль. */
FVM_API FVM_Result fvm_input_dispatch_composition(FVM_Context *, unsigned int phase,
                                                 const char *bytes, size_t size);


/* Dispatch a finite-coordinate event with supported gesture, finger count and phase.
     * Position is published before callback delivery and remains after callback errors.
     * Active native dragging updates before delivery; transform errors skip the callback.
     * Invalid input invokes no callback. Direct mapping preserves output on invalid input.
     * C++ callback exceptions are contained: bad_alloc gives OUT_OF_MEMORY, others ERROR. */
FVM_API FVM_Result fvm_input_dispatch(FVM_Context *, const FVM_InputEvent *, FVM_InputPhase);

#ifdef __cplusplus
}
#endif
#endif
