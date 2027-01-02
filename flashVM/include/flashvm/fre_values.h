/* Copyright (c) 2026 bhgv
 * EN: FRE source adapter for trusted in-process callbacks. Handles
 * belong to the current callback and thread. No SDK header is required.
 * RU: Адаптер FRE для доверенных внутрипроцессных обработчиков.
 * Дескрипторы действуют в текущем вызове и потоке. Заголовок SDK не требуется.
 */
#ifndef FLASHVM_FRE_VALUES_H
#define FLASHVM_FRE_VALUES_H /* Public C ABI / Открытый ABI C. */
#include "flashvm.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void *FREContext; /* Opaque host context / Непрозрачный контекст хоста. */
typedef void *FREObject;  /* Callback token, NULL for AS null / Токен вызова, NULL для null AS. */


/* EN: Native result codes. Reserved operations have no implementation here.
 * RU: Коды результата. Зарезервированные операции здесь не реализованы. */
typedef enum FREResult
{
    FRE_OK = 0,                   /* Success / Успех. */
    FRE_NO_SUCH_NAME = 1,         /* Missing member / Нет члена. */
    FRE_INVALID_OBJECT = 2,       /* Unknown handle / Чужой дескриптор. */
    FRE_TYPE_MISMATCH = 3,        /* Incompatible type / Неверный тип. */
    FRE_ACTIONSCRIPT_ERROR = 4,   /* Script exception / Исключение скрипта. */
    FRE_INVALID_ARGUMENT = 5,     /* Invalid argument / Неверный аргумент. */
    FRE_READ_ONLY = 6,            /* Immutable property / Только чтение. */
    FRE_WRONG_THREAD = 7,         /* No active callback / Нет активного вызова. */
    FRE_ILLEGAL_STATE = 8,        /* Invalid lifecycle / Ошибка состояния. */
    FRE_INSUFFICIENT_MEMORY = 9,  /* Budget or allocation / Бюджет или выделение. */
    FREResult_ENUMPADDING = 0xfffff /* Keep enum width / Сохранить ширину enum. */
} FREResult;


/* EN: FRE type codes. Admit Number, String, Boolean, null, ordinary Object, ByteArray, BitmapData, Array and Vector.
 * RU: Коды типов FRE. Допускаются Number, String, Boolean, null, обычный Object, ByteArray, BitmapData, Array и Vector. */
typedef enum FREObjectType
{
    FRE_TYPE_OBJECT = 0,            /* Ordinary Object / Обычный Object. */
    FRE_TYPE_NUMBER = 1,            /* Number / Число. */
    FRE_TYPE_STRING = 2,            /* UTF-8 string / Строка UTF-8. */
    FRE_TYPE_BYTEARRAY = 3,         /* Callback-local ByteArray / ByteArray в вызове. */
    FRE_TYPE_ARRAY = 4,             /* Callback-local Array / Array в вызове. */
    FRE_TYPE_VECTOR = 5,            /* Callback-local Vector / Vector в вызове. */
    FRE_TYPE_BITMAPDATA = 6,        /* Callback-local BitmapData / BitmapData в вызове. */
    FRE_TYPE_BOOLEAN = 7,           /* Boolean / Логический тип. */
    FRE_TYPE_NULL = 8,              /* ActionScript null / null ActionScript. */
    FREObjectType_ENUMPADDING = 0xfffff /* Keep enum width / Сохранить ширину enum. */
} FREObjectType;


/* EN: A trusted callback receives its context, borrowed registration data and
 * argc local handles in argv. Return a current handle or NULL for AS null.
 * RU: Доверенный обработчик получает контекст, заимствованные данные регистрации
 * и argc дескрипторов argv. Результат — текущий дескриптор или NULL для null AS. */
typedef FREObject (*FREFunction)(FREContext ctx, void *functionData,
    uint32_t argc, FREObject argv[]);


/* EN: Write the exact current object type to objectType. NULL means AS null.
 * RU: Записать в objectType точный тип object. NULL означает null AS. */
FVM_API FREResult FREGetObjectType(FREObject object, FREObjectType *objectType);


/* EN: Copy Number object to value. A different type leaves value unchanged.
 * RU: Скопировать Number из object в value. Иной тип сохраняет прежний value. */
FVM_API FREResult FREGetObjectAsDouble(FREObject object, double *value);


/* EN: Create a callback-local Number for value. Preserve object on failure.
 * RU: Создать локальный Number по value. При отказе сохранить object. */
FVM_API FREResult FRENewObjectFromDouble(double value, FREObject *object);


/* EN: Copy Boolean object to value as 0 or 1. No type conversion.
 * RU: Скопировать Boolean из object в value как 0 или 1 без приведения типов. */
FVM_API FREResult FREGetObjectAsBool(FREObject object, uint32_t *value);


/* EN: Create a local Boolean in object. Any nonzero value means true.
 * RU: Создать локальный Boolean в object. Ненулевой value означает true. */
FVM_API FREResult FRENewObjectFromBool(uint32_t value, FREObject *object);


/* EN: Borrow immutable UTF-8 bytes from String object. length counts the final
 * NUL. Copy value before another FRE operation or return. Preserve both on error.
 * RU: Заимствовать неизменяемые байты UTF-8 из String object. length включает
 * конечный ноль. Скопировать value до другого вызова FRE или возврата. Ошибка
 * сохраняет оба выхода. */
FVM_API FREResult FREGetObjectAsUTF8(FREObject object, uint32_t *length, const uint8_t **value);


/* EN: Copy length UTF-8 bytes, including one required final NUL, from value
 * into a local String. Preserve embedded zeros and do not write object on error.
 * RU: Скопировать length байтов UTF-8 с обязательным конечным нулём из value
 * в локальный String. Сохранить внутренние нули и не менять object при ошибке. */
FVM_API FREResult FRENewObjectFromUTF8(uint32_t length, const uint8_t *value, FREObject *object);


/* EN: Copy Boolean or exact signed 32-bit object into value inside a callback.
 * RU: Скопировать Boolean или точное знаковое 32-битное целое из object в value. */
FVM_API FREResult FREGetObjectAsInt32(FREObject object, int32_t *value);


/* EN: Copy Boolean or exact unsigned 32-bit object into value inside a callback.
 * RU: Скопировать Boolean или точное беззнаковое 32-битное целое из object в value. */
FVM_API FREResult FREGetObjectAsUint32(FREObject object, uint32_t *value);


/* EN: Create a local Number from signed value. Failure preserves object.
 * RU: Создать локальный Number из знакового value. Ошибка сохраняет object. */
FVM_API FREResult FRENewObjectFromInt32(int32_t value, FREObject *object);


/* EN: Create a local Number from unsigned value. Failure preserves object.
 * RU: Создать локальный Number из беззнакового value. Ошибка сохраняет object. */
FVM_API FREResult FRENewObjectFromUint32(uint32_t value, FREObject *object);


/* EN: An exclusive writable view for one callback. The adapter owns the
 * storage. Changing the descriptor does not resize or redirect the array.
 * RU: Эксклюзивное изменяемое представление на один вызов. Буфер принадлежит
 * адаптеру. Изменение полей не меняет размер или адрес массива. */
typedef struct FREByteArray
{
    uint32_t length; /* Total byte count / Полная длина в байтах. */
    uint8_t *bytes;  /* Writable until release, NULL if empty / До освобождения, NULL для пустого. */
} FREByteArray;


/* [GC:] EN: Borrow the local AVM2 ByteArray argument object on its callback
 * thread. Success sets out and permits only FREReleaseByteArray on this thread.
 * Failure leaves out unchanged. Shared and private stream buffers are excluded.
 * RU: Заимствовать локальный аргумент ByteArray в потоке вызова. При успехе
 * заполнить out и разрешить здесь только FREReleaseByteArray. При отказе out
 * не меняется. Общие и внутренние потоковые буферы недоступны. */
FVM_API FREResult FREAcquireByteArray(FREObject object, FREByteArray *out);


/* [GC:] EN: Commit the staged bytes to the acquired object, ending the view.
 * Use the same token and callback thread. An unpaired acquire fails the call
 * and discards its pending bytes on exit, including exceptional exit.
 * RU: Записать изменения в захваченный object и закрыть представление с тем же
 * токеном в том же потоке. Незакрытый захват прерывает вызов и теряет изменения
 * при выходе, в том числе при исключении. */
FVM_API FREResult FREReleaseByteArray(FREObject object);


/* EN: Native-endian straight ARGB32 words, top scanline first.
 * RU: Слова ARGB32 без premultiply в порядке байтов хоста, первая строка сверху. */
typedef struct FREBitmapData
{
    uint32_t width;           /* Pixels per row / Пикселей в строке. */
    uint32_t height;          /* Rows / Строки. */
    uint32_t hasAlpha;        /* Nonzero for transparent BitmapData / Признак прозрачности. */
    uint32_t isPremultiplied; /* Zero in FlashVM / Ноль во FlashVM. */
    uint32_t lineStride32;    /* Words per row / Слов в строке. */
    uint32_t *bits32;         /* Adapter-owned writable words / Изменяемые слова адаптера. */
} FREBitmapData;


/* EN: Extended descriptor adds the scanline direction before the pointer.
 * RU: Расширенная запись добавляет направление строк перед указателем. */
typedef struct FREBitmapData2
{
    uint32_t width;           /* Pixels per row / Пикселей в строке. */
    uint32_t height;          /* Rows / Строки. */
    uint32_t hasAlpha;        /* Nonzero for transparent BitmapData / Признак прозрачности. */
    uint32_t isPremultiplied; /* Zero in FlashVM / Ноль во FlashVM. */
    uint32_t lineStride32;    /* Words per row / Слов в строке. */
    uint32_t isInvertedY;     /* Zero, top row first / Ноль, сверху вниз. */
    uint32_t *bits32;         /* Adapter-owned writable words / Изменяемые слова адаптера. */
} FREBitmapData2;


/* [GC:] EN: Acquire a live local bitmap object on the callback thread. Publish
 * the complete descriptor only on success. Use invalidate and release to commit.
 * RU: Захватить живой локальный объект bitmap в потоке вызова. Заполнить всю
 * запись только при успехе. Для записи использовать invalidate и release. */
FVM_API FREResult FREAcquireBitmapData(FREObject object, FREBitmapData *out);


/* [GC:] EN: Acquire the same view in out with explicit scanline order.
 * RU: Захватить то же представление в out с явным направлением строк. */
FVM_API FREResult FREAcquireBitmapData2(FREObject object, FREBitmapData2 *out);


/* EN: Mark one rectangle in the acquired bitmap, in top-left pixel coordinates.
 * No writeback before release. Reject out-of-range rectangles without changes.
 * RU: Отметить прямоугольник захваченного изображения в пикселях от левого верха.
 * До release запись отложена. Отказать при выходе за границы. */
FVM_API FREResult FREInvalidateBitmapDataRect(FREObject object, uint32_t x, uint32_t y,
    uint32_t width, uint32_t height);


/* [GC:] EN: Commit only marked pixels to object and end its view on the same thread.
 * RU: Записать только отмеченные пиксели object и закрыть представление в том же потоке. */
FVM_API FREResult FREReleaseBitmapData(FREObject object);



/* EN: Read the logical number of elements (including Array holes).
 * RU: Прочитать логическое число элементов, включая пропуски Array. */
FVM_API FREResult FREGetArrayLength(FREObject arrayOrVector, uint32_t *length);


/* [GC:] EN: Read an own Array element or a dense Vector element at index.
 * A missing Array cell succeeds with an invalid, non-null token.
 * The frame roots extracted objects for the entire call.
 * RU: Прочитать собственный элемент Array или плотный элемент Vector.
 * Пропуск Array даёт успех с недействительным ненулевым токеном.
 * Кадр удерживает извлечённые объекты до конца вызова. */
FVM_API FREResult FREGetArrayElementAt(FREObject arrayOrVector, uint32_t index, FREObject *value);


/* [GC:] EN: Change the logical length, retaining surviving elements. Fixed
 * Vectors reject resizing. RU: Изменить длину с сохранением оставшихся
 * элементов. Vector фиксированной длины не изменяется. */
FVM_API FREResult FRESetArrayLength(FREObject arrayOrVector, uint32_t length);


/* [GC:] EN: Write a current local value at index, with exact Vector type checks.
 * RU: Записать текущее локальное значение в index с точной проверкой типа Vector. */
FVM_API FREResult FRESetArrayElementAt(FREObject arrayOrVector, uint32_t index, FREObject value);

/* [GC:] EN: Construct a trusted local Object (no args or null) or Array
 * (sparse length or own packed values), ByteArray (no args), BitmapData (width, height,
 * optional transparency and ARGB), native AVM2 Error (String message, int code),
 * numeric Date, Point, Rectangle, Matrix,
 * Vector3D, ColorTransform, Matrix3D (optional Vector of Number) or typed Vector (length, fixed).
 * Only during synchronous AIR dispatch, other names may resolve to initialized
 * public Object subclasses in the calling movie. Pass current argument tokens.
 * Failure leaves object unchanged. A script throw can set thrownException.
 * RU: Создать локальный встроенный Object (без аргументов или null) или
 * Error AVM2 (строка сообщения, целый код),
 * Array (разреженная длина или собственные элементы), ByteArray (без аргументов),
 * BitmapData (ширина, высота, необязательные прозрачность и ARGB), Point, Rectangle, Matrix,
 * Vector3D, ColorTransform, числовой Date, Matrix3D или типизированный Vector (длина, fixed).
 * В синхронном вызове AIR другие имена могут обозначать инициализированные
 * публичные классы на базе Object в вызывающем фильме. Передать текущие токены.
 * При отказе object остаётся прежним. Исключение может изменить thrownException. */
FVM_API FREResult FRENewObject(const uint8_t *className, uint32_t argc,
    FREObject argv[], FREObject *object, FREObject *thrownException);


/* [GC:] EN: Read an existing own public data property of an admitted local
 * Object, Error (read-only name, message, errorID), geometry, Vector (length, fixed), Date, ByteArray or BitmapData property.
 * Rectangle corners, size and BitmapData.rect are independent rooted objects. propertyName is UTF-8 with NUL; value is required.
 * During an AIR call a public slot or getter on a local ABC instance can
 * run script. Only a throw writes optional thrownException. A failed read
 * preserves value. Extracted object tokens are rooted until return.
 * RU: Прочитать открытое поле Object, Error (name, message, errorID только
 * для чтения) или свойство геометрии, Vector (length, fixed), Date, ByteArray или BitmapData.
 * Углы, размер Rectangle и BitmapData.rect выдаются как независимые объекты с корнем.
 * propertyName — UTF-8 с нулём, value обязателен. При вызове из AIR доступен
 * публичный слот или геттер экземпляра ABC. Только исключение меняет
 * необязательный thrownException. При отказе value сохраняется.
 * Извлечённые объекты удерживаются до возврата. */
FVM_API FREResult FREGetObjectProperty(FREObject object, const uint8_t *propertyName,
    FREObject *value, FREObject *thrownException);


/* [GC:] EN: Replace an existing writable own data property of object with a
 * current local value or write a supported geometry, Vector (length, fixed), Date or ByteArray field.
 * During an AIR call, a public ABC slot or setter can run script. Only a
 * throw writes optional thrownException. Owner callback.
 * A plain Object created by FRENewObject in this callback also accepts new own fields.
 * RU: Заменить существующее собственное записываемое свойство object
 * действующим локальным value либо задать поле геометрии, Vector (length, fixed), Date или ByteArray.
 * При вызове из AIR доступны публичные слоты и сеттеры экземпляра ABC.
 * Только исключение меняет необязательный thrownException.
 * В Object, созданный через FRENewObject в этом же обработчике,
 * можно добавлять собственные поля. */
FVM_API FREResult FRESetObjectProperty(FREObject object, const uint8_t *propertyName,
    FREObject value, FREObject *thrownException);

/* [GC:] EN: During an AIR call a plain Object may expose an own ABC closure.
 * An ABC instance may expose public methods. Share the execution quota. A thrown script value can be
 * returned in thrownException with FRE_ACTIONSCRIPT_ERROR. Script writes
 * survive failure. Return a null result token for undefined.
 * RU: При вызове из AIR выполнить собственное замыкание ABC обычного Object
 * или публичный метод экземпляра ABC с общим бюджетом. Исключение доступно через
 * thrownException при FRE_ACTIONSCRIPT_ERROR. Записи скрипта сохраняются
 * при отказе. Для undefined вернуть нулевой токен.
 * EN: Call a native geometry, Vector, Date, ByteArray or BitmapData method on a
 * complete owner-local object. Exact UTF-8 methodName with NUL; argc/argv
 * are current callback tokens. No guest code or coercion. result is
 * optional. Geometry calls return a rooted object, Number, Boolean or null.
 * BitmapData.draw accepts a live bitmap source and typed options.
 * ByteArray.readObject/writeObject accept AMF0 and AMF3 data without script callbacks.
 * BitmapData.clone, getPixels and getColorBoundsRect return a
 * rooted BitmapData, ByteArray and Rectangle respectively. Writes, codecs and byte transfers
 * return a null token. On refusal neither output nor
 * cursor/data changes; thrownException is never written by this subset.
 * RU: Вызвать встроенный метод геометрии, Vector, Date, ByteArray или
 * локального BitmapData. Точное имя UTF-8 methodName с нулём, argc/argv —
 * токены текущего вызова. Без кода гостя и преобразований. result
 * необязателен. Для геометрии результатом служит объект с корнем, Number, Boolean или null.
 * BitmapData.draw принимает живой растр и типизированные параметры.
 * ByteArray.readObject/writeObject работают с AMF0 и AMF3 без обратных вызовов скрипта.
 * BitmapData.clone, getPixels и getColorBoundsRect возвращают
 * BitmapData, ByteArray и Rectangle с корнем GC соответственно. Запись, кодеки и
 * перенос байтов возвращают null. При отказе выходы, курсор и данные
 * неизменны; thrownException этот профиль не записывает. */
FVM_API FREResult FRECallObjectMethod(FREObject object, const uint8_t *methodName,
    uint32_t argc, FREObject argv[], FREObject *result, FREObject *thrownException);


#ifdef __cplusplus
}
#endif
#endif
