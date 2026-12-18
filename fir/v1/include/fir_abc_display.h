/* Copyright (c) 2026 bhgv
 * EN: Signatures shared by document source checking and ABC emission.
 * RU: Сигнатуры для проверки исходника документа и генерации ABC.
 */
#ifndef FIR_ABC_DISPLAY_H
#define FIR_ABC_DISPLAY_H
#include "fir_abc_project.h"
#include "fir_abc_names.h"

#define FIR_ABC_READ 1U        /* Read a property. / Чтение свойства. */
#define FIR_ABC_WRITE 2U       /* Write a property. / Запись свойства. */
#define FIR_ABC_INVOKE 4U      /* Invoke a method. / Вызов метода. */
#define FIR_ABC_GRAPHICS 8U    /* Requires the Graphics receiver. / Получатель Graphics. */
#define FIR_ABC_TIMELINE 16U   /* Requires a MovieClip. / Требуется MovieClip. */
#define FIR_ABC_FRAME_ARGS 32U /* Frame number or label, optional scene. / Номер или метка, затем сцена. */
#define FIR_ABC_FRAME_SCRIPTS 64U /* Pairs of frame index and Function. / Пары из индекса и Function. */
#define FIR_ABC_NATIVE_VALUES 0x4000U /* AS3 scalar or managed argument. / Скалярный или управляемый аргумент AS3. */
#define FIR_ABC_ENABLED 128U  /* Requires MovieClip or SimpleButton. / Нужен MovieClip либо SimpleButton. */
#define FIR_ABC_BUTTON_STATE 256U /* Requires SimpleButton. / Требуется SimpleButton. */
#define FIR_ABC_CONTAINER 512U /* Requires a display container. / Требуется контейнер сцены. */
#define FIR_ABC_EVENT_LISTENER 1024U /* Takes a type and callback. / Принимает тип события и обработчик. */
#define FIR_ABC_ARRAY_MEMBER 2048U /* Requires Array. / Требуется Array. */
#define FIR_ABC_EVENT_MEMBER 4096U /* Requires an Event. / Требуется Event. */
#define FIR_ABC_DISPATCHER_MEMBER 8192U /* Requires an EventDispatcher. / Требуется EventDispatcher. */
#define FIR_ABC_EVENT_PAYLOAD 0x8000U /* Uses event class metadata. / Член класса события. */
#define FIR_ABC_DISPLAY_LINK 0x10000U /* Inherited display-list relation. / Унаследованная связь списка сцены. */
#define FIR_ABC_NATIVE_PREFIX '@' /* Private operand prefix. / Префикс внутреннего операнда. */
#define FIR_ABC_SUPER_OPERAND "@super" /* Constructor dispatch, outside the AS3 identifier grammar. */
#define FIR_ABC_THIS_OPERAND "@this" /* Instance receiver, outside the source identifier grammar. / Получатель экземпляра. */


/* EN: Signature of one supported display property or method.
 * RU: Сигнатура поддерживаемого свойства или метода сцены. */
typedef struct
{
    const char *name;  /* Source path relative to this. / Путь от this. */
    unsigned flags;    /* Supported operations and receiver. / Операции и получатель. */
    unsigned minimum;  /* Minimum accepted argument count. / Минимум аргументов. */
    unsigned maximum;  /* Maximum accepted argument count. / Максимум аргументов. */
    FirType result;    /* Property or method result kind. / Тип свойства или результата метода. */
} FirAbcMember;


#include "fir_abc_event_members.h"


/* EN: Look up a borrowed member path. The returned immutable signature has
 * static lifetime. No allocation, scope lookup or runtime property read occurs.
 * RU: Найти заимствованный путь. Сигнатура статична, выделение памяти,
 * поиск области и обращение к свойству при исполнении здесь не выполняются. */
static inline const FirAbcMember *fir_abc_member(const char *name)
{
    static const FirAbcMember members[] = {
        {"@length", FIR_ABC_ARRAY_MEMBER | FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_F64},
        {"@push", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 0, FIR_AS_ARGUMENTS, T_ANY},
        {"@pop", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 0, 0, T_ANY},
        {"@shift", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 0, 0, T_ANY},
        {"@unshift", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 0, FIR_AS_ARGUMENTS, T_ANY},
        {"@reverse", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 0, 0, T_ANY},
        {"@splice", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 0, FIR_AS_ARGUMENTS, T_ANY},
        {"@sort", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 0, 2, T_ANY},
        {"@sortOn", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 2, T_ANY},
        {"@forEach", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 2, T_VOID},
        {"@slice", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 0, 2, T_ANY},
        {"@concat", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 0, FIR_AS_ARGUMENTS, T_ANY},
        {"@join", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 0, 1, T_ANY},
        {"@toString", FIR_ABC_ARRAY_MEMBER | FIR_ABC_EVENT_MEMBER | FIR_ABC_DISPATCHER_MEMBER | FIR_ABC_INVOKE, 0, 0, T_ANY},
        {"@toLocaleString", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 0, 0, T_ANY},
        {"@indexOf", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 2, T_ANY},
        {"@lastIndexOf", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 2, T_ANY},
        {"@every", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 2, T_ANY},
        {"@some", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 2, T_ANY},
        {"@filter", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 2, T_ANY},
        {"@map", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 2, T_ANY},
        {"@hasOwnProperty", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 0, 1, T_ANY},
        {"@propertyIsEnumerable", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 0, 1, T_ANY},
        {"@isPrototypeOf", FIR_ABC_ARRAY_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 0, 1, T_ANY},
        {"@type", FIR_ABC_EVENT_MEMBER | FIR_ABC_READ, 0, 0, T_STRING},
        {"@bubbles", FIR_ABC_EVENT_MEMBER | FIR_ABC_READ, 0, 0, T_BOOL},
        {"@cancelable", FIR_ABC_EVENT_MEMBER | FIR_ABC_READ, 0, 0, T_BOOL},
        {"@target", FIR_ABC_EVENT_MEMBER | FIR_ABC_READ, 0, 0, T_ANY},
        {"@currentTarget", FIR_ABC_EVENT_MEMBER | FIR_ABC_READ, 0, 0, T_ANY},
        {"@eventPhase", FIR_ABC_EVENT_MEMBER | FIR_ABC_READ, 0, 0, T_ANY},
        {"@clone", FIR_ABC_EVENT_MEMBER | FIR_ABC_INVOKE, 0, 0, T_ANY},
        {"@formatToString", FIR_ABC_EVENT_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, FIR_AS_ARGUMENTS, T_STRING},
        {"@preventDefault", FIR_ABC_EVENT_MEMBER | FIR_ABC_INVOKE, 0, 0, T_VOID},
        {"@isDefaultPrevented", FIR_ABC_EVENT_MEMBER | FIR_ABC_INVOKE, 0, 0, T_BOOL},
        {"@stopPropagation", FIR_ABC_EVENT_MEMBER | FIR_ABC_INVOKE, 0, 0, T_VOID},
        {"@stopImmediatePropagation", FIR_ABC_EVENT_MEMBER | FIR_ABC_INVOKE, 0, 0, T_VOID},
        {"@dispatchEvent", FIR_ABC_DISPATCHER_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 1, T_BOOL},
        {"@hasEventListener", FIR_ABC_DISPATCHER_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 1, T_BOOL},
        {"@willTrigger", FIR_ABC_DISPATCHER_MEMBER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 1, T_BOOL},
        {"x", FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_F64},
        {"@visible", FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_BOOL},
        {"@blendMode", FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_STRING},
        {"@enabled", FIR_ABC_READ | FIR_ABC_WRITE | FIR_ABC_ENABLED, 0, 0, T_BOOL},
        {"@mouseEnabled", FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_BOOL},
        {"@doubleClickEnabled", FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_BOOL},
        {"@tabEnabled", FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_BOOL},
        {"@tabIndex", FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_F64},
        {"@numChildren", FIR_ABC_CONTAINER | FIR_ABC_READ, 0, 0, T_ANY},
        {"@addChild", FIR_ABC_CONTAINER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 1, T_ANY},
        {"@addChildAt", FIR_ABC_CONTAINER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 2, 2, T_ANY},
        {"@contains", FIR_ABC_CONTAINER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 1, T_BOOL},
        {"@getChildAt", FIR_ABC_CONTAINER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 1, T_ANY},
        {"@getChildByName", FIR_ABC_CONTAINER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 1, T_ANY},
        {"@getChildIndex", FIR_ABC_CONTAINER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 1, T_ANY},
        {"@removeChild", FIR_ABC_CONTAINER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 1, T_ANY},
        {"@removeChildAt", FIR_ABC_CONTAINER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 1, 1, T_ANY},
        {"@setChildIndex", FIR_ABC_CONTAINER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 2, 2, T_VOID},
        {"@swapChildren", FIR_ABC_CONTAINER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 2, 2, T_VOID},
        {"@swapChildrenAt", FIR_ABC_CONTAINER | FIR_ABC_INVOKE | FIR_ABC_NATIVE_VALUES, 2, 2, T_VOID},
        {"@mouseChildren", FIR_ABC_READ | FIR_ABC_WRITE | FIR_ABC_CONTAINER, 0, 0, T_BOOL},
        {"@tabChildren", FIR_ABC_READ | FIR_ABC_WRITE | FIR_ABC_CONTAINER, 0, 0, T_BOOL},
        {"@upState", FIR_ABC_READ | FIR_ABC_WRITE | FIR_ABC_BUTTON_STATE, 0, 0, T_ANY},
        {"@overState", FIR_ABC_READ | FIR_ABC_WRITE | FIR_ABC_BUTTON_STATE, 0, 0, T_ANY},
        {"@downState", FIR_ABC_READ | FIR_ABC_WRITE | FIR_ABC_BUTTON_STATE, 0, 0, T_ANY},
        {"@hitTestState", FIR_ABC_READ | FIR_ABC_WRITE | FIR_ABC_BUTTON_STATE, 0, 0, T_ANY},
        {"y", FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_F64},
        {"width", FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_F64},
        {"height", FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_F64},
        {"rotation", FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_F64},
        {"scaleX", FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_F64},
        {"scaleY", FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_F64},
        {"alpha", FIR_ABC_READ | FIR_ABC_WRITE, 0, 0, T_F64},
        {"@stage", FIR_ABC_READ | FIR_ABC_DISPLAY_LINK, 0, 0, T_ANY},
        {"@loaderInfo", FIR_ABC_READ | FIR_ABC_DISPLAY_LINK, 0, 0, T_ANY},
        {"graphics", FIR_ABC_READ | FIR_ABC_GRAPHICS, 0, 0, T_ANY},
        {"currentFrame", FIR_ABC_READ | FIR_ABC_TIMELINE, 0, 0, T_F64},
        {"@currentLabel", FIR_ABC_READ | FIR_ABC_TIMELINE, 0, 0, T_STRING},
        {"@currentFrameLabel", FIR_ABC_READ | FIR_ABC_TIMELINE, 0, 0, T_STRING},
        {"totalFrames", FIR_ABC_READ | FIR_ABC_TIMELINE, 0, 0, T_F64},
        {"framesLoaded", FIR_ABC_READ | FIR_ABC_TIMELINE, 0, 0, T_F64},
        {"play", FIR_ABC_INVOKE | FIR_ABC_TIMELINE, 0, 0, T_VOID},
        {"stop", FIR_ABC_INVOKE | FIR_ABC_TIMELINE, 0, 0, T_VOID},
        {"nextFrame", FIR_ABC_INVOKE | FIR_ABC_TIMELINE, 0, 0, T_VOID},
        {"prevFrame", FIR_ABC_INVOKE | FIR_ABC_TIMELINE, 0, 0, T_VOID},
        {"nextScene", FIR_ABC_INVOKE | FIR_ABC_TIMELINE, 0, 0, T_VOID},
        {"prevScene", FIR_ABC_INVOKE | FIR_ABC_TIMELINE, 0, 0, T_VOID},
        {"gotoAndPlay", FIR_ABC_INVOKE | FIR_ABC_TIMELINE | FIR_ABC_FRAME_ARGS, 1, 2, T_VOID},
        {"gotoAndStop", FIR_ABC_INVOKE | FIR_ABC_TIMELINE | FIR_ABC_FRAME_ARGS, 1, 2, T_VOID},
        {"addFrameScript", FIR_ABC_INVOKE | FIR_ABC_TIMELINE | FIR_ABC_FRAME_SCRIPTS, 2, FIR_AS_ARGUMENTS, T_VOID},
        {"addEventListener", FIR_ABC_INVOKE | FIR_ABC_EVENT_LISTENER, 2, 5, T_VOID},
        {"removeEventListener", FIR_ABC_INVOKE | FIR_ABC_EVENT_LISTENER, 2, 3, T_VOID},
        {"graphics.beginFill", FIR_ABC_INVOKE | FIR_ABC_GRAPHICS, 1, 2, T_VOID},
        {"graphics.endFill", FIR_ABC_INVOKE | FIR_ABC_GRAPHICS, 0, 0, T_VOID},
        {"graphics.clear", FIR_ABC_INVOKE | FIR_ABC_GRAPHICS, 0, 0, T_VOID},
        {"graphics.moveTo", FIR_ABC_INVOKE | FIR_ABC_GRAPHICS, 2, 2, T_VOID},
        {"graphics.lineTo", FIR_ABC_INVOKE | FIR_ABC_GRAPHICS, 2, 2, T_VOID},
        {"graphics.curveTo", FIR_ABC_INVOKE | FIR_ABC_GRAPHICS, 4, 4, T_VOID},
        {"graphics.drawRect", FIR_ABC_INVOKE | FIR_ABC_GRAPHICS, 4, 4, T_VOID},
        {"graphics.drawCircle", FIR_ABC_INVOKE | FIR_ABC_GRAPHICS, 3, 3, T_VOID},
        {"graphics.drawEllipse", FIR_ABC_INVOKE | FIR_ABC_GRAPHICS, 4, 4, T_VOID},
        {"graphics.drawRoundRect", FIR_ABC_INVOKE | FIR_ABC_GRAPHICS, 5, 6, T_VOID},
        {"graphics.drawRoundRectComplex", FIR_ABC_INVOKE | FIR_ABC_GRAPHICS, 8, 8, T_VOID}
    }; /* Keep in step with the player members admitted by this profile. */
    name = fir_abc_reference_name(name, NULL);
    if (!name)
    {
        return NULL;
    }
    for (size_t i = 0; i < sizeof(members) / sizeof(members[0]); ++i)
    {
        if (!strcmp(members[i].name, name))
        {
            return &members[i];
        }
    }
    const FirAbcEventMember *event = fir_abc_event_member(name);
    return event ? &event->member : NULL;
}


/* EN: Identify a native Array, event or display-list method that can produce a value.
 * RU: Определить нативный метод Array, события или списка сцены с результатом. */
static inline int fir_abc_native_result(const FirAbcMember *member)
{
    const unsigned kinds = FIR_ABC_ARRAY_MEMBER | FIR_ABC_EVENT_MEMBER | FIR_ABC_DISPATCHER_MEMBER | FIR_ABC_EVENT_PAYLOAD | FIR_ABC_CONTAINER;
    return member && (member->flags & kinds) && (member->flags & FIR_ABC_INVOKE) && member->result != T_VOID;
}


/* EN: Check argument count, including complete pairs for frame scripts.
 * RU: Проверить число аргументов с учётом полных пар у кадровых скриптов. */
static inline int fir_abc_arity(const FirAbcMember *member, unsigned count)
{
    return count >= member->minimum && count <= member->maximum &&
        (!(member->flags & FIR_ABC_FRAME_SCRIPTS) || count % 2 == 0);
}


/* EN: Test whether a signature supports operation on the document's native base.
 * RU: Проверить возможность операции для нативной базы документа. */
static inline int fir_abc_allows(const FirAbcMember *member, FirAbcDisplayBase base, unsigned operation)
{
    if (!member || !(member->flags & operation) || !base || base == FIR_ABC_OBJECT || base == FIR_ABC_INTERFACE)
    {
        return 0;
    }
    if (base == FIR_ABC_ARRAY)
    {
        return (member->flags & FIR_ABC_ARRAY_MEMBER) != 0;
    }
    if (fir_abc_event_base(base) && base != FIR_ABC_EVENT_DISPATCHER)
    {
        return (member->flags & FIR_ABC_EVENT_MEMBER) ||
            ((member->flags & FIR_ABC_EVENT_PAYLOAD) &&
             fir_abc_event_has_base(fir_abc_event_member(member->name), base));
    }
    if (base == FIR_ABC_EVENT_DISPATCHER)
    {
        return (member->flags & (FIR_ABC_DISPATCHER_MEMBER | FIR_ABC_EVENT_LISTENER)) != 0;
    }
    return !(member->flags & (FIR_ABC_ARRAY_MEMBER | FIR_ABC_EVENT_MEMBER |
        FIR_ABC_DISPATCHER_MEMBER | FIR_ABC_EVENT_PAYLOAD)) &&
        (base != FIR_ABC_SIMPLEBUTTON || !(member->flags & FIR_ABC_GRAPHICS)) &&
        (!(member->flags & FIR_ABC_CONTAINER) || base == FIR_ABC_SPRITE || base == FIR_ABC_MOVIECLIP) &&
        (!(member->flags & FIR_ABC_BUTTON_STATE) || base == FIR_ABC_SIMPLEBUTTON) &&
        (!(member->flags & FIR_ABC_ENABLED) || base == FIR_ABC_MOVIECLIP ||
            base == FIR_ABC_SIMPLEBUTTON || base == FIR_ABC_AUTHORED_BASE) &&
        (!(member->flags & FIR_ABC_TIMELINE) || base == FIR_ABC_MOVIECLIP || base == FIR_ABC_AUTHORED_BASE);
}


/* EN: Resolve a source path on a known native base. Use internal operands for
 * native aliases so ordinary authored slots may keep the same spelling.
 * RU: Разрешить путь для известной нативной базы. Внутренние операнды
 * позволяют обычным авторским полям сохранить те же имена. */
static inline const FirAbcMember *fir_abc_source_member(const char *path, FirAbcDisplayBase base)
{
    const FirAbcMember *member = fir_abc_member(path);
    if (member || base == FIR_ABC_AUTHORED_BASE)
    {
        return member;
    }
    path = fir_abc_reference_name(path, NULL);
    if (!path)
    {
        return NULL;
    }
    char operand[FIR_TEXT];
    const size_t length = strlen(path);
    if (length >= sizeof(operand) - 1)
    {
        return NULL;
    }
    operand[0] = FIR_ABC_NATIVE_PREFIX;
    memcpy(operand + 1, path, length + 1);
    member = fir_abc_member(operand);
    const unsigned operations = FIR_ABC_READ | FIR_ABC_WRITE | FIR_ABC_INVOKE;
    return fir_abc_allows(member, base, operations) ? member : NULL;
}


/* EN: Report the callback arity at position, or -1 for an ordinary operand.
 * RU: Вернуть арность обработчика на позиции position либо -1 для обычного операнда. */
static inline int fir_abc_callback_arity(unsigned flags, unsigned position)
{
    if ((flags & FIR_ABC_EVENT_LISTENER) && position == 1)
    {
        return 1;
    }
    return (flags & FIR_ABC_FRAME_SCRIPTS) && position % 2 ? 0 : -1;
}


/* EN: Check a copied argument type against the signature at its zero-based position.
 * A zero flags value defers authored argument coercion to ABC signatures.
 * RU: Проверить тип аргумента по позиции от нуля. Нулевые флаги означают
 * авторскую сигнатуру ABC с приведением аргументов при вызове. */
static inline int fir_abc_accepts(unsigned flags, unsigned position, FirType type)
{
    if (!flags || (flags & FIR_ABC_NATIVE_VALUES))
    {
        return type == T_F64 || type == T_BOOL || type == T_STRING || type == T_ANY;
    }
    if (flags & FIR_ABC_FRAME_ARGS)
    {
        return type == T_ANY || type == T_STRING || (position == 0 && type == T_F64);
    }
    if (fir_abc_callback_arity(flags, position) >= 0)
    {
        return type == T_ANY;
    }
    if (flags & FIR_ABC_EVENT_LISTENER)
    {
        return type == (position == 0 ? T_STRING : position == 3 ? T_F64 : T_BOOL);
    }
    return type == T_F64;
}
#endif
