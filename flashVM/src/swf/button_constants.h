/* Copyright (c) 2026 bhgv
 * EN: Authored button tags, state masks and native frame slots.
 * RU: Теги авторских кнопок, маски состояний и номера кадров.
 */
#ifndef FVM_SWF_BUTTON_CONSTANTS_H
#define FVM_SWF_BUTTON_CONSTANTS_H /* Guard the wire and runtime selectors. */

#define FVM_SWF_DEFINE_BUTTON 7U        /* SWF 1 button definition. */
#define FVM_SWF_DEFINE_BUTTON_SOUND 17U /* SWF 2 sound events for button state changes. */
#define FVM_SWF_DEFINE_BUTTON_CXFORM 23U /* SWF 2 RGB transform for a legacy button. */
#define FVM_SWF_DEFINE_BUTTON2 34U      /* SWF 3 button with conditional actions. */
#define FVM_SWF_SCALING_GRID 78U        /* SWF 8 nine-slice rectangle. */
#define FVM_SWF_BUTTON_UP 0x01U         /* BUTTONRECORD draws in the idle state. */
#define FVM_SWF_BUTTON_OVER 0x02U       /* BUTTONRECORD draws in the hover state. */
#define FVM_SWF_BUTTON_DOWN 0x04U       /* BUTTONRECORD draws in the pressed state. */
#define FVM_SWF_BUTTON_HIT 0x08U        /* BUTTONRECORD contributes clickable geometry. */
#define FVM_SWF_BUTTON_STATES 0x0fU     /* Low four state bits of a BUTTONRECORD. */
#define FVM_SWF_BUTTON_FILTER 0x10U     /* SWF 8 record includes FILTERLIST. */
#define FVM_SWF_BUTTON_BLEND 0x20U      /* SWF 8 record includes a blend selector. */
#define FVM_SWF_BUTTON_MENU 0x01U      /* Track a pressed pointer across menu buttons. */
#define FVM_SWF_BUTTON_IDLE_OVER 0x001U /* Idle to OverUp. */
#define FVM_SWF_BUTTON_OVER_IDLE 0x002U /* OverUp to Idle. */
#define FVM_SWF_BUTTON_PRESS 0x004U     /* OverUp to OverDown. */
#define FVM_SWF_BUTTON_RELEASE 0x008U   /* OverDown to OverUp. */
#define FVM_SWF_BUTTON_DRAG_OUT 0x010U  /* OverDown to OutDown. */
#define FVM_SWF_BUTTON_DRAG_IN 0x020U   /* OutDown to OverDown. */
#define FVM_SWF_BUTTON_OUT_UP 0x040U    /* OutDown to Idle. */
#define FVM_SWF_BUTTON_MENU_IN 0x080U   /* Idle to OverDown. */
#define FVM_SWF_BUTTON_MENU_OUT 0x100U  /* OverDown to Idle. */
#define FVM_SWF_BUTTON_TRANSITIONS 0x1ffU /* All nine conditional transition selectors. */
#define FVM_SWF_BUTTON_KEY_SHIFT 9U     /* Shift of the seven-bit selector in the wire word. */
#define FVM_SWF_BUTTON_KEY_MAX 127U     /* Highest representable keyboard selector. */
#define FVM_SWF_BUTTON_MAX_RECORDS 4096U /* Bound per-definition visual or action entries. */
#define FVM_SWF_BUTTON_ACTION_BYTES 65536U /* Bound author-controlled bytes per action block. */
#define FVM_SWF_BUTTON_ACTION_END 0U    /* Empty legacy ActionRecord list terminator. */
#define FVM_SWF_BUTTON_SOUND_SLOTS 4U  /* Four wire slots in DefineButtonSound. */

#define FVM_BUTTON_UP_FRAME 1U        /* Independent native scene used at idle or outside. */
#define FVM_BUTTON_OVER_FRAME 2U      /* Independent native scene used on hover. */
#define FVM_BUTTON_DOWN_FRAME 3U      /* Independent native scene used when pressed inside. */
#define FVM_BUTTON_HIT_FRAME 4U       /* Independent native scene reserved for hit geometry. */

#endif
