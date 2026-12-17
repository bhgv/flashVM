/* Copyright (c) 2026 bhgv
 * EN: Describe Player 9 event payload members for native AS3 source and ABC.
 * RU: Описать поля событий Player 9 для нативного исходника AS3 и ABC.
 */
#ifndef FIR_ABC_EVENT_MEMBERS_H
#define FIR_ABC_EVENT_MEMBERS_H


/* EN: Store a FIR operand signature and the exact declared AS3 type.
 * RU: Хранить сигнатуру операнда FIR и точный объявленный тип AS3. */
typedef struct
{
    FirAbcMember member; /* Typed FIR operation. / Типизированная операция FIR. */
    unsigned long bases; /* Declaring classes. / Объявляющие классы. */
    unsigned long slots; /* Declaring classes that use slots. / Классы с полями. */
    FirType type;        /* Exact primitive or reference kind. / Точный вид типа. */
    const char *name;    /* QName for reference types. / Полное имя ссылочного типа. */
} FirAbcEventMember;


/* EN: Borrow the static descriptor for a prefixed FIR operand, or NULL.
 * RU: Заимствовать статическое описание операнда с префиксом или NULL. */
static inline const FirAbcEventMember *fir_abc_event_member(const char *operand)
{
#define EVENT_BASE(base) (1UL << ((base) - FIR_ABC_EVENT))
    static const FirAbcEventMember members[] = {
        {{"@activating", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_BOOL},
         EVENT_BASE(FIR_ABC_ACTIVITY_EVENT), 0, T_BOOL, ""},
        {{"@altKey", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_BOOL},
         EVENT_BASE(FIR_ABC_MOUSE_EVENT) | EVENT_BASE(FIR_ABC_KEYBOARD_EVENT), 0, T_BOOL, ""},
        {{"@buttonDown", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_BOOL},
         EVENT_BASE(FIR_ABC_MOUSE_EVENT), 0, T_BOOL, ""},
        {{"@bytesLoaded", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_ANY},
         EVENT_BASE(FIR_ABC_PROGRESS_EVENT), 0, T_ABC_UINT, ""},
        {{"@bytesTotal", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_ANY},
         EVENT_BASE(FIR_ABC_PROGRESS_EVENT), 0, T_ABC_UINT, ""},
        {{"@changeList", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_ANY},
         EVENT_BASE(FIR_ABC_SYNC_EVENT), 0, T_ABC_CLASS, "Array"},
        {{"@charCode", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_ANY},
         EVENT_BASE(FIR_ABC_KEYBOARD_EVENT), 0, T_ABC_UINT, ""},
        {{"@code", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_STRING},
         EVENT_BASE(FIR_ABC_STATUS_EVENT), 0, T_STRING, ""},
        {{"@contextMenuOwner", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_ANY},
         EVENT_BASE(FIR_ABC_CONTEXT_MENU_EVENT), 0, T_ABC_CLASS, "flash.display.InteractiveObject"},
        {{"@ctrlKey", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_BOOL},
         EVENT_BASE(FIR_ABC_MOUSE_EVENT) | EVENT_BASE(FIR_ABC_KEYBOARD_EVENT), 0, T_BOOL, ""},
        {{"@data", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_ANY},
         EVENT_BASE(FIR_ABC_DATA_EVENT) | EVENT_BASE(FIR_ABC_NET_FILTER_EVENT), EVENT_BASE(FIR_ABC_NET_FILTER_EVENT), T_STRING, ""},
        {{"@delta", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_ANY},
         EVENT_BASE(FIR_ABC_MOUSE_EVENT), 0, T_I32, ""},
        {{"@error", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_ANY},
         EVENT_BASE(FIR_ABC_ASYNC_ERROR_EVENT), EVENT_BASE(FIR_ABC_ASYNC_ERROR_EVENT), T_ABC_CLASS, "Error"},
        {{"@fullScreen", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ, 0, 0, T_BOOL},
         EVENT_BASE(FIR_ABC_FULL_SCREEN_EVENT), 0, T_BOOL, ""},
        {{"@header", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_ANY},
         EVENT_BASE(FIR_ABC_NET_FILTER_EVENT), EVENT_BASE(FIR_ABC_NET_FILTER_EVENT), T_ABC_CLASS, "flash.utils.ByteArray"},
        {{"@info", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_ANY},
         EVENT_BASE(FIR_ABC_NET_STATUS_EVENT), 0, T_ABC_CLASS, "Object"},
        {{"@keyCode", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_ANY},
         EVENT_BASE(FIR_ABC_FOCUS_EVENT) | EVENT_BASE(FIR_ABC_KEYBOARD_EVENT), 0, T_ABC_UINT, ""},
        {{"@keyLocation", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_ANY},
         EVENT_BASE(FIR_ABC_KEYBOARD_EVENT), 0, T_ABC_UINT, ""},
        {{"@level", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_STRING},
         EVENT_BASE(FIR_ABC_STATUS_EVENT), 0, T_STRING, ""},
        {{"@localX", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_F64},
         EVENT_BASE(FIR_ABC_MOUSE_EVENT), 0, T_F64, ""},
        {{"@localY", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_F64},
         EVENT_BASE(FIR_ABC_MOUSE_EVENT), 0, T_F64, ""},
        {{"@mouseTarget", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_ANY},
         EVENT_BASE(FIR_ABC_CONTEXT_MENU_EVENT), 0, T_ABC_CLASS, "flash.display.InteractiveObject"},
        {{"@relatedObject", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_ANY},
         EVENT_BASE(FIR_ABC_FOCUS_EVENT) | EVENT_BASE(FIR_ABC_MOUSE_EVENT), 0, T_ABC_CLASS, "flash.display.InteractiveObject"},
        {{"@shiftKey", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_BOOL},
         EVENT_BASE(FIR_ABC_FOCUS_EVENT) | EVENT_BASE(FIR_ABC_MOUSE_EVENT) | EVENT_BASE(FIR_ABC_KEYBOARD_EVENT), 0, T_BOOL, ""},
        {{"@stageX", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ, 0, 0, T_F64},
         EVENT_BASE(FIR_ABC_MOUSE_EVENT), 0, T_F64, ""},
        {{"@stageY", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ, 0, 0, T_F64},
         EVENT_BASE(FIR_ABC_MOUSE_EVENT), 0, T_F64, ""},
        {{"@status", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ, 0, 0, T_ANY},
         EVENT_BASE(FIR_ABC_HTTP_STATUS_EVENT), 0, T_I32, ""},
        {{"@text", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_STRING},
         EVENT_BASE(FIR_ABC_TEXT_EVENT), 0, T_STRING, ""},
        {{"@updateAfterEvent", FIR_ABC_EVENT_PAYLOAD | FIR_ABC_INVOKE, 0, 0, T_VOID},
         EVENT_BASE(FIR_ABC_TIMER_EVENT) | EVENT_BASE(FIR_ABC_MOUSE_EVENT) | EVENT_BASE(FIR_ABC_KEYBOARD_EVENT), 0, T_VOID, ""},
    };
#undef EVENT_BASE
    if (*operand == FIR_ABC_NATIVE_PREFIX)
    {
        for (size_t i = 0; i < sizeof(members) / sizeof(*members); ++i)
        {
            if (!strcmp(members[i].member.name, operand))
            {
                return &members[i];
            }
        }
    }
    return NULL;
}


/* EN: Find the member's declaring class along the native ancestry, or no base.
 * RU: Найти класс, объявляющий член, среди нативных предков. */
static inline FirAbcDisplayBase fir_abc_event_declaring(const FirAbcEventMember *member, FirAbcDisplayBase base)
{
    while (member && fir_abc_event_info(base))
    {
        if (member->bases & (1UL << (base - FIR_ABC_EVENT)))
        {
            return base;
        }
        base = fir_abc_event_info(base)->parent;
    }
    return FIR_ABC_NO_BASE;
}


/* EN: Check whether base or its native ancestors declare the member.
 * RU: Проверить объявление члена в base или его нативных предках. */
static inline int fir_abc_event_has_base(const FirAbcEventMember *member, FirAbcDisplayBase base)
{
    return fir_abc_event_declaring(member, base) != FIR_ABC_NO_BASE;
}
#endif
