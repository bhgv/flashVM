# modelio_step_transcode

[English](modelio_step_transcode.md) · [ModelIO](../README.ru.md) · [Заголовок C](../include/modelio/step.h)

```c
modelio_step_status modelio_step_transcode(const void *data, size_t size,
    const modelio_step_limits *limits, void **out, size_t *out_size,
    modelio_step_info *info);
```

Цель `modelio_step` (внутри STEPcode C++11, вызывающий ABI C89). Вход
проверяется [modelio_step_probe](modelio_step_probe.ru.md). Реестр доступной
схемы читает HEADER и два прохода DATA из одних байт. Строгая диагностика
парсера, число записей и границы обязаны совпасть; запись с проверкой
создаёт канонические байты обмена через поток с `limits->max_output_bytes`.
Перед передачей проверяются профиль, число записей, максимальный ID и ссылки выхода.

`data`, `size`, `limits` — по контракту probe. `out`, `out_size` — обязательные
записываемые адреса; при успехе новый буфер байт и точная длина без NUL.
`info` необязателен, описывает вход. При отказе выходы неизменны.
`MODELIO_STEP_UNSUPPORTED` включает отключённую схему, см.
[modelio_step_profile_enabled](modelio_step_profile_enabled.ru.md).
`MODELIO_STEP_CODEC` — отказ нативного чтения/записи, `LIMIT`, `MEMORY`,
`ARGUMENT`, `MALFORMED` — как у probe. Освобождение:
[modelio_step_free](modelio_step_free.ru.md).

Пример (хост уже допустил доверенные стабильные байты):

```c
modelio_step_limits limits = { 1048576, 2097152, 10000, 100000, 32, 4096 };
void *encoded = NULL;
size_t encoded_size = 0;
if (modelio_step_transcode(data, size, &limits, &encoded, &encoded_size, NULL)
        == MODELIO_STEP_OK) {
    /* Хост использует ровно encoded_size байт. */
    modelio_step_free(encoded);
}
```

Синхронно, потенциально длительная обработка; нативные вызовы адаптера
сериализованы общей блокировкой на срок жизни реестра. Не вычисляет геометрию,
не редактирует, не даёт разрешения гостю, не переоткрывает путь, не обещает
полную семантику EXPRESS или дословное сохранение заголовка/комментариев/лексики.
Только доверенный вход хоста и обычная числовая локаль C: STEPcode использует
C-библиотеку и глобальное состояние, может печатать диагностику; полные
лимиты общей памяти/CPU не гарантируются. Прямые параллельные вызовы STEPcode
не охвачены блокировкой. Не подключать произвольные байты AS/DisVM до
изоляции допуска и учёта ресурсов. [C-тест](../tests/step_test.c) проверяет
геометрию и ссылки, повторный обмен, отключённые схемы и атомарность отказов.

Запись FILE_NAME сохраняет авторскую дату/время. Адаптер не заменяет её
текущим временем хоста, поэтому одинаковый вход не зависит от момента вызова.
