/* Copyright (c) 2026 bhgv
 * EN: Primitive FRE source adapter for trusted in-process callbacks. Handles
 * belong to the current callback and thread. No SDK header is required.
 * RU: Адаптер примитивов FRE для доверенных внутрипроцессных обработчиков.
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


/* EN: FRE type codes. Only Number, String, Boolean and null are admitted.
 * RU: Коды типов FRE. Допускаются только Number, String, Boolean и null. */
typedef enum FREObjectType
{
    FRE_TYPE_OBJECT = 0,            /* Object, reserved / Объект, резерв. */
    FRE_TYPE_NUMBER = 1,            /* Number / Число. */
    FRE_TYPE_STRING = 2,            /* UTF-8 string / Строка UTF-8. */
    FRE_TYPE_BYTEARRAY = 3,         /* ByteArray, reserved / ByteArray, резерв. */
    FRE_TYPE_ARRAY = 4,             /* Array, reserved / Array, резерв. */
    FRE_TYPE_VECTOR = 5,            /* Vector, reserved / Vector, резерв. */
    FRE_TYPE_BITMAPDATA = 6,        /* BitmapData, reserved / BitmapData, резерв. */
    FRE_TYPE_BOOLEAN = 7,           /* Boolean / Логический тип. */
    FRE_TYPE_NULL = 8,              /* ActionScript null / null ActionScript. */
    FREObjectType_ENUMPADDING = 0xfffff /* Keep enum width / Сохранить ширину enum. */
} FREObjectType;


/* EN: A trusted callback receives its context, borrowed registration data and
 * argc primitive handles in argv. Return a current handle or NULL for AS null.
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

#ifdef __cplusplus
}
#endif
#endif
