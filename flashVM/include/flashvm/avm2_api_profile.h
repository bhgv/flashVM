/* Copyright (c) 2026 bhgv
 * EN: Select AS3 native API name admission independently of the SWF container.
 * RU: Выбирать допуск имён нативного API AS3 независимо от контейнера SWF.
 */
#ifndef FVM_AVM2_API_PROFILE_H
#define FVM_AVM2_API_PROFILE_H
#include "flashvm.h"
#ifdef __cplusplus
extern "C" {
#endif

/* EN: Version identifiers, not SWF file versions or host capability flags.
 * RU: Идентификаторы версий, а не номера SWF или признаки возможностей хоста. */
typedef enum FVM_AVM2ApiProfile
{
    FVM_AVM2_API_AUTO = 0,       /* EN: Infer from SWF. RU: По SWF. */
    FVM_AVM2_API_FP9 = 900,
    FVM_AVM2_API_FP10_0 = 1000,
    FVM_AVM2_API_FP10_1 = 1001,
    FVM_AVM2_API_FP10_2 = 1002,
    FVM_AVM2_API_FP10_3 = 1003,
    FVM_AVM2_API_FP11_0 = 1100,
    FVM_AVM2_API_FP11_1 = 1101,  /* SWF14 ceiling / Предел SWF14. */
    FVM_AVM2_API_FP11_2 = 1102,  /* SWF15 ceiling / Предел SWF15. */
    FVM_AVM2_API_FP11_3 = 1103,  /* SWF16 ceiling / Предел SWF16. */
    FVM_AVM2_API_FP11_4 = 1104,  /* SWF17 ceiling / Предел SWF17. */
    FVM_AVM2_API_FP11_5 = 1105,  /* SWF18 ceiling / Предел SWF18. */
    FVM_AVM2_API_FP11_6 = 1106,  /* SWF19 ceiling / Предел SWF19. */
    FVM_AVM2_API_FP11_7 = 1107,  /* SWF20 ceiling / Предел SWF20. */
    FVM_AVM2_API_FP11_8 = 1108,  /* SWF21 ceiling / Предел SWF21. */
    FVM_AVM2_API_FP11_9 = 1109,  /* SWF22 ceiling / Предел SWF22. */
    FVM_AVM2_API_FP12 = 1200,    /* SWF23 ceiling / Предел SWF23. */
    FVM_AVM2_API_FP13 = 1300,    /* SWF24 ceiling / Предел SWF24. */
    FVM_AVM2_API_FP14 = 1400,    /* SWF25 ceiling / Предел SWF25. */
    FVM_AVM2_API_FP15 = 1500,    /* SWF26 ceiling / Предел SWF26. */
    FVM_AVM2_API_FP16 = 1600,    /* SWF27 ceiling / Предел SWF27. */
    FVM_AVM2_API_FP17 = 1700,    /* SWF28 ceiling / Предел SWF28. */
    FVM_AVM2_API_FP18 = 1800,    /* SWF29 ceiling / Предел SWF29. */
    FVM_AVM2_API_FP19 = 1900,    /* SWF30 ceiling / Предел SWF30. */
    FVM_AVM2_API_FP20 = 2000,    /* SWF31 ceiling / Предел SWF31. */
    FVM_AVM2_API_FP21 = 2100,    /* SWF32 ceiling / Предел SWF32. */
    FVM_AVM2_API_FP22 = 2200,    /* SWF33 ceiling / Предел SWF33. */
    FVM_AVM2_API_FP23 = 2300,    /* SWF34 ceiling / Предел SWF34. */
    FVM_AVM2_API_FP24 = 2400,    /* SWF35 ceiling / Предел SWF35. */
    FVM_AVM2_API_FP25 = 2500,    /* SWF36 ceiling / Предел SWF36. */
    FVM_AVM2_API_FP26 = 2600,    /* SWF37 ceiling / Предел SWF37. */
    FVM_AVM2_API_FP27 = 2700,    /* SWF38 ceiling / Предел SWF38. */
    FVM_AVM2_API_FP28 = 2800,    /* SWF39 ceiling / Предел SWF39. */
    FVM_AVM2_API_FP29 = 2900,    /* SWF40 ceiling / Предел SWF40. */
    FVM_AVM2_API_FP30 = 3000,    /* SWF41 ceiling / Предел SWF41. */
    FVM_AVM2_API_FP31 = 3100,    /* SWF42 ceiling / Предел SWF42. */
    FVM_AVM2_API_FP32 = 3200     /* SWF43 ceiling / Предел SWF43. */
} FVM_AVM2ApiProfile;


/* EN: Host policy for local AVM2 content. No mode opens a provider by itself.
 * RU: Политика хоста для локального AVM2. Сама по себе не открывает провайдер. */
typedef enum FVM_AVM2LocalSandbox
{
    FVM_AVM2_LOCAL_AUTO = 0,    /* Legacy or network by generation / По поколению. */
    FVM_AVM2_LOCAL_FILE = 1,    /* Mounted files only / Только смонтированные файлы. */
    FVM_AVM2_LOCAL_NETWORK = 2, /* No local VFS reads / Без чтения локальной VFS. */
    FVM_AVM2_LOCAL_TRUSTED = 3  /* Both with host grants / Оба при допуске хоста. */
} FVM_AVM2LocalSandbox;


/* EN: Select local policy for an idle context before loading on its owner.
 * An invalid mode or active context returns INVALID_ARGUMENT without change.
 * RU: Выбрать режим локального контента до загрузки у владельца контекста.
 * Неверный режим или активный контекст дают INVALID_ARGUMENT без изменений. */
FVM_API FVM_Result fvm_context_set_avm2_local_sandbox(FVM_Context *context, FVM_AVM2LocalSandbox mode);

/* EN: Set the requested native-name profile on the owning thread before a
 * canonical movie or retained AVM2 domain exists. AUTO is the default.
 * A failed call leaves the selection unchanged. This does not change SWF tag
 * admission, AVM1 behavior, host permissions or the supported API catalogue.
 * RU: Установить запрошенный профиль имён в потоке владельца до появления
 * канонического фильма или удерживаемого домена AVM2. AUTO — по умолчанию.
 * При ошибке выбор сохранён. Не меняет допуск тегов SWF, поведение AVM1,
 * права хоста или каталог реализованных API. */
FVM_API FVM_Result fvm_context_set_avm2_api_profile(FVM_Context *context, FVM_AVM2ApiProfile profile);

/* EN: Read the requested profile, not the effective level of any particular
 * movie. On failure out is unchanged. Call on the context's owning thread.
 * RU: Прочитать запрошенный профиль, а не уровень конкретного фильма.
 * При ошибке out сохранён. Вызывать в потоке владельца контекста. */
FVM_API FVM_Result fvm_context_get_avm2_api_profile(const FVM_Context *context, FVM_AVM2ApiProfile *out);

#ifdef __cplusplus
}
#endif
#endif
