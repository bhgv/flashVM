/* Copyright (c) 2026 bhgv
 * EN: Per-window SDL contact state, owned by the native input thread.
 * RU: Состояние контактов SDL каждого окна у владельца ввода.
 */
#define FVM_TOUCH_SLOTS 8U        /* Maximum contacts tracked for one device. */
#define FVM_TOUCH_STEP 0.015      /* Normalized span change per scale step. */


/* EN: One active normalized contact. / RU: Один активный нормализованный контакт. */
typedef struct DesktopContact
{
    SDL_FingerID id; /* Finger identity within the active device. */
    double x;       /* Last normalized horizontal coordinate. */
    double y;       /* Last normalized vertical coordinate. */
    int active;     /* Slot ownership until release. */
} DesktopContact;


/* EN: One gesture lifetime, including the contacts lifting after its end.
 * RU: Один жест, включая контакты, которые отпускаются после его завершения. */
typedef struct DesktopTouch
{
    DesktopContact contacts[FVM_TOUCH_SLOTS]; /* Slots keyed by finger identity. */
    SDL_TouchID device;                         /* Source of the currently held contacts. */
    unsigned count;                             /* Number of held contacts. */
    unsigned mode;                              /* Active gesture contact count, zero while draining releases. */
    double first_x;                             /* First contact selects the pan surface. */
    double first_y;                             /* Starting vertical coordinate of that contact. */
    double anchor_x;                            /* Initial three-contact centroid. */
    double anchor_y;                            /* Initial vertical centroid. */
    double last_x;                              /* Most recent normalized gesture position. */
    double last_y;                              /* Most recent normalized gesture position. */
    double span;                                /* Two-contact distance at the last scale step. */
    double span_x, span_y;                     /* Initial unit axis for pinch admission. */
    int scale_candidate;                        /* Direction of a pending span change. */
    int scaling;                                /* Hold two-contact zoom mode until release. */
} DesktopTouch;
