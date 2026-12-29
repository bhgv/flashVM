/* Copyright (c) 2026 bhgv
 * EN: AVM1 Camera registration and its shared live video presentation state.
 * RU: Регистрация Camera AVM1 и состояние вывода живого видео.
 */
#ifndef FVM_AVM1_CAMERA_HPP
#define FVM_AVM1_CAMERA_HPP /* Private camera state and Video integration. */
#include "../core/runtime.hpp"
#include "movieclip_storage.hpp"
#include "flashvm/avm1_camera.h"

#define FVM_CAMERA_CLASS_VERSION 0x0080U /* Global Camera first visible in SWF 6. */
#define FVM_CAMERA_DEFAULT_BANDWIDTH 16384 /* Initial video payload budget, bytes per second. */
#define FVM_CAMERA_DEFAULT_FPS 15.0       /* Requested frame rate when omitted. */
#define FVM_CAMERA_DEFAULT_INTERVAL 15    /* Default number of frames per keyframe group. */
#define FVM_CAMERA_MAX_INTERVAL 48        /* Player 9 publication interval upper bound. */
#define FVM_CAMERA_MAX_QUALITY 100        /* Preserve all input RGB bits. */
#define FVM_CAMERA_RATE_HISTORY 16U    /* Fixed recent sample count for the capture rate. */
#define FVM_CAMERA_RATE_IDLE_MS 1000.0 /* Expire the estimate after one second without frames. */
#define FVM_CAMERA_RATE_MIN_MS 1.0     /* Shortest elapsed window used to estimate a rate. */
#define FVM_CAMERA_MOTION_DEFAULT 50   /* Initial motion threshold on the 0–100 scale. */
#define FVM_CAMERA_MOTION_TIMEOUT 2000 /* Initial quiet interval in milliseconds. */
#define FVM_CAMERA_MOTION_MAX 100      /* Full motion on the public activity scale. */

namespace fvm_camera
{


/* [GC:] EN: Own the last copied camera frame and the traced attachment array.
 * RU: Владеть последним скопированным кадром и трассируемым списком получателей. */
struct State
{
    fvm_detail::string url; /* Empty for legacy grants / Пустой для прежних разрешений. */
    FVM_Object *targets; /* [GC:] Borrowed through the camera's resource_result edge. */
    fvm_detail::vector<unsigned char> pixels; /* Owned tightly packed RGBA8 pixels. */
    unsigned int width; /* Width of the most recently accepted frame. */
    unsigned int height; /* Height of the most recently accepted frame. */
    int bandwidth;      /* Outgoing bytes per second, zero removes pacing. */
    int quality;        /* Requested RGB precision, zero selects adaptive encoding. */
    int interval;       /* Keyframe period measured in accepted frames. */
    bool loopback;      /* Preview the reference retained by the active publisher. */
    bool cursor;        /* Requested visibility of the cursor in captured pictures. */
    bool cursor_pending; /* Cursor preference changed since the host's last take. */
    bool mode_pending; /* A script requested another mode since the host's last take. */
    FVM_AVM1CameraMode mode; /* Most recent validated request for this camera. */
    double capture_ms[FVM_CAMERA_RATE_HISTORY]; /* Recent capture times in their common clock. */
    unsigned int capture_count; /* Number of times currently in the history. */
    unsigned int capture_next;  /* Ring slot for the next accepted frame. */
    double capture_receipt;     /* Latest owner receipt time, used to expire stale estimates. */
    bool capture_timestamped;   /* True while history uses source timestamps. */
    int motion_level;           /* Threshold set by the script on the 0–100 scale. */
    int motion_timeout;         /* Quiet interval before sending an inactive event. */
    double activity_level;      /* Measured colour change, or -1 without capture. */
    double motion_at;           /* Camera timestamp of the last above-threshold picture, in milliseconds. */
    bool motion_active;         /* Last motion state made visible to the script. */
    const fvm_detail::string attachment_key; /* Allocated at registration for infallible revocation. */
    const fvm_detail::string scene_key; /* Authored symbol on the Video state. */
    const fvm_detail::string video_key; /* Marks a video descriptor. */
    const fvm_detail::string paths_key; /* Geometry holding the current presentation pixels. */
    const fvm_detail::string surface_key; /* Backing bitmap on the Video state. */
    const fvm_detail::string parent_key; /* Native parent edge on a display object. */
    const fvm_detail::string detached_key; /* Native scene removal marker. */


    /* [GC:] EN: Borrow an empty retained target table. / RU: Заимствовать пустой удерживаемый список. */
    explicit State(FVM_Object *attached);
};


/* [GC:] EN: Stage the Camera class and its native prototype under standard globals.
 * RU: Подготовить класс Camera и его нативный прототип для стандартных глобальных имён. */
FVM_Result stage(FVM_Context *, fvm_movieclip_storage::Properties &);


/* [GC:] EN: Borrow any camera receiver on context, including a revoked source.
 * RU: Заимствовать экземпляр камеры в контексте, включая отключённый источник. */
State *state(FVM_Context *, FVM_Object *);


/* EN: Measure comparable RGB pixels and update the motion state on this owner.
 * Passing null frame resets the motion monitor. Return whether activity changed.
 * RU: Сравнить пиксели RGB и обновить активность в потоке владельца.
 * Null вместо frame сбрасывает контроль движения. Вернуть изменение активности. */
bool sample_motion(State &source, const FVM_MediaFrame *frame, const fvm_detail::vector<unsigned char> &next);


/* [GC:] EN: Deliver an owner's motion transition on a still-rooted Camera.
 * RU: Доставить изменение активности на удерживаемой камере в потоке владельца. */
FVM_Result notify_motion(FVM_Object &camera, bool active);


/* [GC:] EN: Release the camera's edges to detached clips without allocating.
 * RU: Удалить ссылки камеры на отсоединённые клипы без выделения памяти. */
void prune(FVM_Context *);


/* EN: Map camera class callbacks to stable graph IDs. / RU: Сопоставить обработчики с ID графа. */
unsigned long callback_id(FVM_NativeFunction);


/* EN: Resolve a camera class ID. / RU: Восстановить обработчик класса камеры. */
FVM_NativeFunction callback_from_id(unsigned long);
}
#endif
