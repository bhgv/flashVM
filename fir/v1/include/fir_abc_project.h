/* Copyright (c) 2026 bhgv
 * EN: Describe package declarations from one native AS3 source translation.
 * RU: Декларации пакетов одного нативно скомпилированного исходника AS3.
 */
#ifndef FIR_ABC_PROJECT_H
#define FIR_ABC_PROJECT_H
#include "fir_abc.h"
#include <math.h>
#include <string.h>

#define FIR_ABC_SOURCE_BYTES (2U * 1024U * 1024U) /* Workspace bytes per AS3 unit / байты исходника AS3. */
#define FIR_ABC_IMPORT_LIMIT 32U /* Maximum explicit imports in a source unit. */
#include "fir_abc_metadata.h"

#define FIR_ABC_INTERFACE_LIMIT 8U /* Maximum direct interface edges in a source unit. */


/* EN: Native inheritance admitted by the document-class source profile.
 * RU: Нативное наследование в профиле исходников класса документа. */
typedef enum
{
    FIR_ABC_NO_BASE,    /* Script or package function. / Скрипт или функция. */
    FIR_ABC_SPRITE,     /* flash.display.Sprite */
    FIR_ABC_MOVIECLIP,  /* flash.display.MovieClip */
    FIR_ABC_OBJECT,     /* Core Object with ordinary instance traits. */
    FIR_ABC_INTERFACE, /* Abstract instance signatures without a superclass. */
    FIR_ABC_AUTHORED_BASE, /* Superclass awaits project binding. / База из исходников. */
    FIR_ABC_SIMPLEBUTTON, /* flash.display.SimpleButton, with an authored symbol. */
    FIR_ABC_ARRAY,     /* Core Array with native indices and ordinary traits. */
    FIR_ABC_EVENT, /* flash.events.Event */
    FIR_ABC_EVENT_DISPATCHER, /* flash.events.EventDispatcher */
    FIR_ABC_PROGRESS_EVENT, /* flash.events.ProgressEvent */
    FIR_ABC_TIMER_EVENT, /* flash.events.TimerEvent */
    FIR_ABC_FOCUS_EVENT, /* flash.events.FocusEvent */
    FIR_ABC_ACTIVITY_EVENT, /* flash.events.ActivityEvent */
    FIR_ABC_ASYNC_ERROR_EVENT, /* flash.events.AsyncErrorEvent */
    FIR_ABC_CONTEXT_MENU_EVENT, /* flash.events.ContextMenuEvent */
    FIR_ABC_DATA_EVENT, /* flash.events.DataEvent */
    FIR_ABC_ERROR_EVENT, /* flash.events.ErrorEvent */
    FIR_ABC_FULL_SCREEN_EVENT, /* flash.events.FullScreenEvent */
    FIR_ABC_HTTP_STATUS_EVENT, /* flash.events.HTTPStatusEvent */
    FIR_ABC_IME_EVENT, /* flash.events.IMEEvent */
    FIR_ABC_IO_ERROR_EVENT, /* flash.events.IOErrorEvent */
    FIR_ABC_KEYBOARD_EVENT, /* flash.events.KeyboardEvent */
    FIR_ABC_MOUSE_EVENT, /* flash.events.MouseEvent */
    FIR_ABC_NET_FILTER_EVENT, /* flash.events.NetFilterEvent */
    FIR_ABC_NET_STATUS_EVENT, /* flash.events.NetStatusEvent */
    FIR_ABC_SECURITY_ERROR_EVENT, /* flash.events.SecurityErrorEvent */
    FIR_ABC_STATUS_EVENT, /* flash.events.StatusEvent */
    FIR_ABC_SYNC_EVENT, /* flash.events.SyncEvent */
    FIR_ABC_TEXT_EVENT, /* flash.events.TextEvent */
    FIR_ABC_BASE_COUNT
} FirAbcDisplayBase;


/* EN: Native parent and maximum Player 9 constructor arity for an event base.
 * RU: Нативный предок и максимальное число аргументов конструктора события Player 9. */
typedef struct
{
    const char *name; /* Qualified name. / Полное имя. */
    FirAbcDisplayBase parent; /* Immediate ancestor. / Прямой предок. */
    unsigned arguments; /* Includes optional arguments. / С учётом необязательных. */
} FirAbcEventBase;


/* EN: Borrow immutable metadata for base, or return NULL for other classes.
 * RU: Вернуть неизменяемые данные base или NULL для остальных классов. */
static inline const FirAbcEventBase *fir_abc_event_info(FirAbcDisplayBase base)
{
    static const FirAbcEventBase events[] = {
        {"flash.events.Event", FIR_ABC_OBJECT, 3},
        {"flash.events.EventDispatcher", FIR_ABC_OBJECT, 1},
        {"flash.events.ProgressEvent", FIR_ABC_EVENT, 5},
        {"flash.events.TimerEvent", FIR_ABC_EVENT, 3},
        {"flash.events.FocusEvent", FIR_ABC_EVENT, 6},
        {"flash.events.ActivityEvent", FIR_ABC_EVENT, 4},
        {"flash.events.AsyncErrorEvent", FIR_ABC_ERROR_EVENT, 5},
        {"flash.events.ContextMenuEvent", FIR_ABC_EVENT, 5},
        {"flash.events.DataEvent", FIR_ABC_TEXT_EVENT, 4},
        {"flash.events.ErrorEvent", FIR_ABC_TEXT_EVENT, 4},
        {"flash.events.FullScreenEvent", FIR_ABC_ACTIVITY_EVENT, 4},
        {"flash.events.HTTPStatusEvent", FIR_ABC_EVENT, 4},
        {"flash.events.IMEEvent", FIR_ABC_TEXT_EVENT, 4},
        {"flash.events.IOErrorEvent", FIR_ABC_ERROR_EVENT, 4},
        {"flash.events.KeyboardEvent", FIR_ABC_EVENT, 9},
        {"flash.events.MouseEvent", FIR_ABC_EVENT, 11},
        {"flash.events.NetFilterEvent", FIR_ABC_EVENT, 5},
        {"flash.events.NetStatusEvent", FIR_ABC_EVENT, 4},
        {"flash.events.SecurityErrorEvent", FIR_ABC_ERROR_EVENT, 4},
        {"flash.events.StatusEvent", FIR_ABC_EVENT, 5},
        {"flash.events.SyncEvent", FIR_ABC_EVENT, 4},
        {"flash.events.TextEvent", FIR_ABC_EVENT, 4},
    };
    return base >= FIR_ABC_EVENT && base < FIR_ABC_BASE_COUNT ? &events[base - FIR_ABC_EVENT] : NULL;
}


/* EN: Resolve a borrowed canonical event name in the same order used for ABC emission.
 * RU: Найти базу по полному имени события в порядке генерации ABC. */
static inline FirAbcDisplayBase fir_abc_find_event(const char *name)
{
    for (unsigned i = FIR_ABC_EVENT; i < FIR_ABC_BASE_COUNT; ++i)
    {
        if (!strcmp(fir_abc_event_info((FirAbcDisplayBase)i)->name, name))
        {
            return (FirAbcDisplayBase)i;
        }
    }
    return FIR_ABC_NO_BASE;
}



/* EN: One imported name and its original UTF-8 token range.
 * RU: Импортированное имя и диапазон его первого токена UTF-8. */
typedef struct
{
    char name[FIR_TEXT]; /* Full package spelling with dots. */
    long offset;        /* First token's zero-based byte position. */
    size_t length;      /* Byte width of the first token. */
    int line;           /* Physical source line, starting at one. */
    int constructed;    /* Named dependency used with new. / Тип используется с new. */
} FirAbcImport;


/* EN: Preserve one literal initializer with its authored constant kind.
 * RU: Сохранить литерал начального значения с авторским видом константы. */
typedef enum
{
    FIR_ABC_DEFAULT_NONE,   /* Required parameter. / Обязательный параметр. */
    FIR_ABC_DEFAULT_NUMBER, /* Numeric literal. / Числовой литерал. */
    FIR_ABC_DEFAULT_FALSE,  /* Boolean false. / Логическое false. */
    FIR_ABC_DEFAULT_TRUE,   /* Boolean true. / Логическое true. */
    FIR_ABC_DEFAULT_STRING, /* Decoded string literal. / Декодированная строка. */
    FIR_ABC_DEFAULT_NULL,  /* Null value. / Значение null. */
    FIR_ABC_DEFAULT_UNDEFINED /* Undefined wildcard default. / Умолчание undefined для *. */
} FirAbcDefaultKind;


/* EN: Store a default by value so no source token or stream survives parsing.
 * RU: Сохранить значение без ссылки на токен или поток исходника. */
typedef struct
{
    FirAbcDefaultKind kind; /* ABC constant category. / Вид константы ABC. */
    double number;         /* Used by numeric constants. / Число для числовой константы. */
    char text[FIR_TEXT];    /* Decoded bytes for a string. / Декодированные байты строки. */
} FirAbcDefault;


/* EN: Exact number of arguments for supported native package functions.
 * A negative value means that an import still needs a provider. Function
 * imports never authorize a class annotation or constructor.
 * RU: Точная арность встроенных функций пакетов. Отрицательный результат
 * означает, что требуется поставщик. Импорт функции не разрешает
 * аннотацию типа или конструктор класса. */
static inline int fir_abc_platform_arity(const char *name)
{
    if (!strcmp(name, "flash.utils.getTimer"))
    {
        return 0;
    }
    return !strcmp(name, "flash.utils.getDefinitionByName") ||
        !strcmp(name, "flash.utils.getQualifiedClassName") ||
        !strcmp(name, "flash.utils.getQualifiedSuperclassName") ? 1 : -1;
}


/* EN: Recognize built-in reference types available to the native source profile.
 * RU: Определить встроенные ссылочные типы, доступные в нативном профиле исходников. */
static inline int fir_abc_platform_class(const char *name)
{
    static const char *const classes[] = {
        "Object", "Array", "Function", "Class", "Math", "Boolean", "Number", "String", "Date", "RegExp", "Error", "TypeError",
        "RangeError", "ArgumentError", "ReferenceError", "SecurityError",
        "XML", "XMLList", "Namespace", "QName", "__AS3__.vec.Vector",
        "flash.display.DisplayObject", "flash.display.DisplayObjectContainer",
        "flash.display.InteractiveObject", "flash.display.Loader", "flash.display.LoaderInfo",
        "flash.display.MovieClip", "flash.display.SimpleButton", "flash.display.Sprite", "flash.display.Stage",
        "flash.display.Graphics", "flash.display.Shape", "flash.display.Bitmap", "flash.display.BitmapData",
        "flash.display.PixelSnapping", "flash.errors.EOFError",
        /* EN: Bind SWF10 geometry and graphics names. The VM gates each declaring SWF.
         * RU: Связать геометрию и графику SWF10. ВМ проверяет версию каждого SWF. */
        "flash.geom.Matrix3D", "flash.geom.PerspectiveProjection", "flash.geom.Orientation3D",
        "flash.geom.Vector3D", "flash.geom.Utils3D",
        "flash.display.GraphicsPath", "flash.display.GraphicsPathCommand", "flash.display.GraphicsPathWinding",
        "flash.display.GraphicsTrianglePath", "flash.display.TriangleCulling", "flash.display.GraphicsStroke",
        "flash.display.GraphicsBitmapFill", "flash.display.GraphicsGradientFill", "flash.display.GraphicsSolidFill",
        "flash.display.GraphicsShaderFill", "flash.display.GraphicsEndFill", "flash.display.IGraphicsData",
        "flash.display.IGraphicsPath", "flash.display.IGraphicsFill", "flash.display.IGraphicsStroke",
        "flash.display.Shader", "flash.display.ShaderJob", "flash.display.ShaderParameter",
        "flash.filters.BitmapFilter", "flash.filters.BitmapFilterQuality", "flash.filters.BitmapFilterType",
        "flash.filters.BlurFilter", "flash.filters.ColorMatrixFilter", "flash.filters.ConvolutionFilter",
        "flash.filters.BevelFilter", "flash.filters.DropShadowFilter", "flash.filters.GlowFilter",
        "flash.filters.GradientBevelFilter", "flash.filters.GradientGlowFilter",
        "flash.filters.DisplacementMapFilter", "flash.filters.DisplacementMapFilterMode",
        "flash.filters.ShaderFilter", "flash.media.Video",
        "flash.events.IEventDispatcher", "flash.events.TouchEvent", "flash.external.ExternalInterface",
        "flash.ui.Multitouch", "flash.ui.MultitouchInputMode",
        "flash.geom.Point", "flash.geom.Rectangle", "flash.geom.Matrix", "flash.geom.ColorTransform", "flash.geom.Transform",
        "flash.net.URLRequest", "flash.net.URLLoader", "flash.net.URLVariables", "flash.net.Socket",
        "flash.net.NetConnection", "flash.net.NetStream",
        "flash.system.ApplicationDomain", "flash.system.System", "flash.text.TextField", "flash.text.TextFormat",
        "flash.text.TextLineMetrics", "flash.text.TextFieldAutoSize", "flash.text.TextFieldType",
        "flash.text.TextFormatAlign", "flash.text.Font", "flash.text.FontStyle", "flash.text.FontType",
        "flash.utils.ByteArray", "flash.utils.Dictionary", "flash.utils.Endian", "flash.utils.Timer",
        "flashvm.Extensions", "flashvm.StyxTerminal", "flashvm.Channel", "flashvm.Mutex", "flashvm.Ref", "flashvm.Table", "flashvm.Task", "flashvm.TaskResult"
    };
    for (size_t i = 0; i < sizeof(classes) / sizeof(classes[0]); ++i)
    {
        if (!strcmp(classes[i], name))
        {
            return 1;
        }
    }
    return fir_abc_find_event(name) != FIR_ABC_NO_BASE;
}


/* EN: Carry a primitive annotation or the exact QName of a reference type.
 * RU: Хранить примитивный тип либо точное QName ссылочного типа. */
typedef struct
{
    FirType kind;         /* Declared primitive or named class. / Вид типа. */
    char name[FIR_TEXT];  /* Canonical QName for named reference types. / QName ссылочного типа. */
} FirAbcType;


/* EN: Compare declared types, including qualified reference names.
 * RU: Сравнить объявленные типы, включая полные имена ссылочных типов. */
static inline int fir_abc_same_type(const FirAbcType *left, const FirAbcType *right)
{
    return left->kind == right->kind &&
        (left->kind != T_ABC_CLASS || !strncmp(left->name, right->name, FIR_TEXT));
}


/* EN: Compare initialized prefixes of two callable signatures.
 * RU: Сравнить инициализированные части двух сигнатур. */
static inline int fir_abc_same_formals(const FirAbcType *left, const FirAbcType *right, unsigned count)
{
    if (count > FIR_AS_ARGUMENTS)
    {
        return 0;
    }
    for (unsigned i = 0; i < count; ++i)
    {
        if (!fir_abc_same_type(left + i, right + i))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Admit the currently supported parameter annotations, including wildcard.
 * RU: Допустить поддерживаемые типы параметров, включая звёздочку. */
static inline int fir_abc_parameter_type(FirType type)
{
    return type == T_F64 || type == T_BOOL || type == T_STRING || type == T_ANY ||
        type == T_I32 || type == T_ABC_UINT || type == T_ABC_CLASS;
}


/* EN: Project typed managed arguments into boxed FIR operands at method entry.
 * RU: Представить типизированные управляемые аргументы в FIR общими значениями. */
static inline FirType fir_abc_parameter_value(FirType type)
{
    return type == T_F64 ? T_F64 : T_ANY;
}


/* EN: Check a default against its formal's declared type before the pool is emitted.
 * RU: Сверить литерал умолчания с объявленным типом параметра до записи пула. */
static inline int fir_abc_default_matches(FirType type, FirAbcDefaultKind kind)
{
    switch (kind)
    {
    case FIR_ABC_DEFAULT_NUMBER:
        return type == T_F64 || type == T_ANY || type == T_I32 || type == T_ABC_UINT;
    case FIR_ABC_DEFAULT_TRUE:
    case FIR_ABC_DEFAULT_FALSE:
        return type == T_BOOL || type == T_ANY;
    case FIR_ABC_DEFAULT_STRING:
        return type == T_STRING || type == T_ANY;
    case FIR_ABC_DEFAULT_NULL:
        return type == T_STRING || type == T_ANY || type == T_ABC_CLASS;
    case FIR_ABC_DEFAULT_UNDEFINED:
        return type == T_ANY;
    default:
        return 0;
    }
}


/* EN: Check a numeric default for a signature kind before converting to the pool word.
 * RU: Проверить числовое умолчание до приведения к разрядности пула. */
static inline int fir_abc_default_number_fits(FirType type, double number)
{
    if (type == T_I32)
    {
        return number >= INT32_MIN && number <= INT32_MAX && number == (int32_t)number;
    }
    if (type == T_ABC_UINT)
    {
        return number >= 0 && number <= UINT32_MAX && number == (uint32_t)number;
    }
    return 1;
}


/* EN: Package result metadata stored in the original result_is_void field.
 * RU: Признаки результата пакета в существующем поле result_is_void. */
enum FirAbcPackageResultFlags
{
    FIR_ABC_RESULT_VOID = 1U, /* Authored result is void. / Объявлен результат void. */
    FIR_ABC_RESULT_ASINC = 2U /* Export a Task launcher. / Экспортировать запуск Task. */
};


/* EN: Bounded caller-owned declaration metadata accompanying the emitted FIR.
 * RU: Ограниченные метаданные деклараций, принадлежащие владельцу FIR. */
typedef struct
{
    char exported[FIR_TEXT];                 /* Exported class/function QName, or empty for a script. */
    unsigned parameters;                     /* Number of formals of the exported function. */
    FirAbcType result;                           /* Package result type. Zero preserves legacy Number metadata. */
    int result_is_void;                       /* Package result flags, historically 0 or 1. / Признаки результата. */
    FirAbcType parameter_types[FIR_AS_ARGUMENTS]; /* Declared types in parameter order. */
    FirAbcDisplayBase base;                   /* Native base for a document. / База документа. */
    int constructor_known;                   /* Authored constructor arity is known. / Известна арность. */
    unsigned constructor_parameters;         /* Total authored constructor formals. / Число параметров конструктора. */
    unsigned constructor_optional;           /* Trailing constructor defaults. / Параметры конструктора с умолчаниями. */
    int final_class;                          /* Disallow derived authored classes. / Запрет наследования. */
    unsigned type_count;                      /* Number of exact referenced types. / Число ссылок на типы. */
    FirAbcImport type_references[FIR_ABC_IMPORT_LIMIT]; /* Types with source coordinates. / Типы с позициями. */
    FirAbcImport imports[FIR_ABC_IMPORT_LIMIT];/* Imports in authored order. */
    unsigned count;                          /* Initialized prefix of imports. */
    unsigned optional_parameters;             /* Count of trailing default literals. */
    int variadic;                             /* Function has rest in source or linked ABC. / Функция с rest. */
    FirAbcImport superclass;                  /* Authored superclass QName and source location. */
    FirAbcImport interfaces[FIR_ABC_INTERFACE_LIMIT]; /* Direct implements or interface extends edges. */
    unsigned interface_count;                 /* Initialized direct interface references. */
    const struct FirAbcClassSource *class_source; /* Borrowed authored traits, NULL for an opaque provider. */
    FirAbcDefault parameter_defaults[FIR_AS_ARGUMENTS]; /* Trailing authored default literals. */
    int dynamic_class;                         /* Allow dynamic instance properties. / Динамические свойства. */
    FirAbcMetadata metadata;                   /* Owned class, function and member metadata. */
} FirAbcSourceUnit;


/* EN: Identify a borrowed qualified name resolved from the player, or return no base.
 * RU: Определить нативную базу по заимствованному полному имени. */
static inline FirAbcDisplayBase fir_abc_display_base(const char *name)
{
    if (!strcmp(name, "Object"))
    {
        return FIR_ABC_OBJECT;
    }
    if (!strcmp(name, "Array"))
    {
        return FIR_ABC_ARRAY;
    }
    if (!strcmp(name, "flash.display.Sprite"))
    {
        return FIR_ABC_SPRITE;
    }
    if (!strcmp(name, "flash.display.MovieClip"))
    {
        return FIR_ABC_MOVIECLIP;
    }
    if (!strcmp(name, "flash.display.SimpleButton"))
    {
        return FIR_ABC_SIMPLEBUTTON;
    }
    return fir_abc_find_event(name);
}


/* EN: Test whether base carries native Event or EventDispatcher traits.
 * RU: Проверить, содержит ли base нативные члены Event или EventDispatcher. */
static inline int fir_abc_event_base(FirAbcDisplayBase base)
{
    return fir_abc_event_info(base) != NULL;
}


#ifdef __cplusplus
extern "C" {
#endif

/* EN: Compile one AS3 source stream to marked project FIR and copy its
 * declarations to unit. Borrow streams and diagnostics. Serialized like
 * fir_source_ex. Failure writes no FIR and keeps only a parsed export name
 * for locating a bad library snapshot.
 * RU: Скомпилировать один поток AS3 в размеченный FIR и скопировать декларации
 * в unit. Потоки и диагностика заимствованы. Вызовы последовательны, как
 * fir_source_ex. При ошибке FIR не выдаётся. Разобранное имя экспорта
 * сохраняется для указания на ошибочный буфер библиотеки. */
int fir_source_abc_module(FILE *input, FILE *output, FirAbcSourceUnit *unit,
    char *error, size_t capacity, FirSourceDiagnostic *diagnostic);


/* EN: Check imports and calls from verified module against the isolated project
 * declarations. unit and providers borrow metadata for sources and linked ABC.
 * Failure reports a source token span or statement line in diagnostic.
 * RU: Сверить импорты и вызовы проверенного module с декларациями проекта.
 * Метаданные исходников и связанного ABC заимствуются. При ошибке diagnostic содержит
 * диапазон токена либо строку оператора. */
int fir_abc_check_links(const FirModule *module, const FirAbcSourceUnit *unit,
    const FirAbcSourceUnit *providers, size_t count, FirSourceDiagnostic *diagnostic,
    char *error, size_t capacity);


/* EN: Verify and emit the selected source unit to caller-owned output as ABC
 * 46.16. Use source for debugfile. Retain neither metadata nor streams.
 * Source and backend failures write nothing. An I/O error may leave a prefix.
 * RU: Проверить единицу исходника и записать ABC 46.16 в output владельца.
 * Использовать source для debugfile. Метаданные и потоки не удерживаются.
 * Ошибки компиляции сохраняют вывод, а ошибки записи могут оставить префикс. */
int fir_abc_module(FILE *output, FirModule *module, const FirAbcSourceUnit *unit,
    const char *source, char *error, size_t capacity);

#ifdef __cplusplus
}
#endif
#endif
