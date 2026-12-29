# Автономные фильмы AIR

[English](AIR_RUNTIME.md) · [Роадмап](AIR_COMPATIBILITY_ROADMAP.ru.md) · [Player](SWF43_SUBSET.ru.md)

<a id="roots"></a>
## v0.2854 — Явные корни AIR для SWF44, SWF50 и SWF51

Хост выбирает одно семейство среды для одного корня приложения. Обычный загрузчик Player по-прежнему отвергает все три версии. Использованы авторские фильмы SWF с ABC 46.16, независимые от пакетов поставщика. Сборка SDK, дескриптор приложения и разрешения остаются отдельными входами хоста. Заголовок не предоставляет доступа к файлам, сети или устройствам.

| Селектор | Требуемый SWF | Предел общих API |
| --- | --- | --- |
| [FVM_AIR_33_1](../include/flashvm/air.h#L19) | 44 | FP32 |
| [FVM_AIR_50](../include/flashvm/air.h#L20) | 50 | FP32 |
| [FVM_AIR_51](../include/flashvm/air.h#L21) | 51 | FP32 |

### Пример C89

Подключите `flashvm/air.h` и обычные заголовки standard и movieclip. В новом контексте владельца передайте заимствованные data длиной size и выбранный хостом [FVM_AIRProfile](../include/flashvm/air.h#L17) profile. Пример проверяет данные и устанавливает фильм.

```c
FVM_SWFInfo info;
FVM_Object *root = NULL;
FVM_Result status;
info.struct_size = sizeof(info);
status = fvm_air_inspect(profile, data, size, FVM_SWF_DEFAULT_LIMIT, &info);
if (status == FVM_OK) {
    status = fvm_air_load_memory(context, profile, data, size);
}
if (status == FVM_OK) {
    status = fvm_standard_install(context);
}
if (status == FVM_OK) {
    status = fvm_swf_root(context, &root);
}
if (status == FVM_OK) {
    status = fvm_movieclip_advance(context, root, 1);
}
```

Предварительная проверка необязательна. Она проверяет длины, теги, ABC и связывание без запуска фильма. Лимит должен быть положительным и не больше [FVM_SWF_DEFAULT_LIMIT](../include/flashvm/swf.h#L15). Загрузчик независимо применяет бюджет среды. Оба проверяют длину ввода и распакованных данных. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) обозначает неверный селектор, параметры или структуру. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) означает нехватку бюджета. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) означает несовпадение профиля, неизвестную оболочку или неподдерживаемый ABC. Сохраняйте вход до возврата. Ошибка проверки не меняет info. Отказ загрузки сохраняет прежний корень.

Домен и клип сохраняют настоящую версию. Хост может понизить общий предел API Player перед загрузкой. Обычная загрузка дочерних фильмов остаётся в рамках Player. Для SWF45–49 соответствия нет. Отложены распаковка пакетов AIR, дескрипторы приложений, зашифрованные оболочки, допуск AIR для дочерних фильмов и потоков, а также float в ABC 47.16. В `tests/air_profiles.cpp` есть примеры без сжатия, с zlib и LZMA, а также обратная замена на SWF43.

<a id="binary-text"></a>
## v0.2855 — Base64 и hex для ByteArray AIR 51

Вызывающий домен SWF51, загруженный через [fvm_air_load_memory](../include/flashvm/air.h#L45), получает шесть методов [ByteArray](https://airsdk.dev/reference/actionscript/3.0/flash/utils/ByteArray.html). Общий предел API Player действует отдельно. Заимствование экземпляра, класса или связанного метода не даёт старому фильму доступа к этим преобразованиям.

```as3
var bytes:ByteArray = ByteArray.createFromHexString("00FF8041");
trace(bytes.toBase64());            // AP+AQQ==
bytes.position = 1;
trace(bytes.writeBase64("AQI="));   // 2
trace(bytes.toHexString());         // 00010241
```

- Статические createFromBase64(text) и createFromHexString(text) создают пустой ByteArray с текущей кодировкой объектов по умолчанию и записывают результат декодирования. Позиция становится равной длине.
- writeBase64(text) и writeHexString(text) перезаписывают с текущей позиции, сохраняют хвост и при непустой записи заполняют промежуток нулями. Возвращают число записанных байтов. Пустая строка даёт ноль.
- toBase64() и toHexString() преобразуют весь буфер без изменения позиции. Для общей памяти используется неизменный снимок. Курсоры представлений независимы.

[Кодек C](BINARY_TEXT.ru.md) принимает канонический Base64 с дополнением и чётное количество шестнадцатеричных цифр любого регистра. На выходе hex используется верхний регистр. При неверном тексте, включая внутренний ноль, возникает ArgumentError до изменения буфера. При null возникает TypeError. Учитываются лимиты памяти ByteArray и нативной работы. В `tests/avm2_air_binary_text.cpp` проверяются рефлексия, запись в общую память и разные домены. Авторские примеры ABC 46.16 проверяют службы независимо от компилятора AIR.

<a id="native-leases"></a>
## v0.2856 — Отзыв нативной функции

Для доверенного локального модуля подключите [native_lease.h](../include/flashvm/native_lease.h). Вызывайте функции из потока владельца контекста. Укажите в struct_size точный sizeof([FVM_NativeApiV2](../include/flashvm/native_lease.h#L54)), запросите нужную версию и ABI ядра. Ошибка размера или выходного указателя даёт [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47), несовпадение версии или ABI даёт [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). Выходная таблица меняется только при успехе. Прежние операции доступны через api.v1.

Передайте в [fvm_native_lease_register](../include/flashvm/native_lease.h#L26) непустое имя с явной длиной в байтах, обработчик, данные хоста и при необходимости объект этого контекста, который надо удерживать от сборки мусора. В имени возможны нулевые байты. Сохраните номер регистрации. При нехватке памяти [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) оставляет прежнюю привязку и выходной номер без изменений. После замены имени старая функция доступна через сохранённый Function и удерживает связанный объект.

```c
#include "flashvm/native_lease.h"

FVM_Result install(FVM_Context *owner, FVM_NativeFunction callback,
                   void *host, FVM_NativeLease *token)
{
    FVM_NativeApiV2 api = {0};
    FVM_Result status;
    api.struct_size = sizeof(api);
    status = fvm_native_api_query_v2(FVM_NATIVE_API_VERSION_2, FVM_ABI_VERSION, &api);
    if (status != FVM_OK)
    {
        return status;
    }
    return api.lease_register(owner, "host.log", 8, callback, host, NULL, token);
}
```

Перед освобождением данных хоста вызовите [fvm_native_lease_revoke](../include/flashvm/native_lease.h#L36)(owner, token) или api.lease_revoke. При [FVM_OK](../include/flashvm/flashvm.h#L44) ядро снимает только эту регистрацию, освобождает корень GC и прекращает вход в хост через все сохранённые ссылки. Их прямой вызов даёт [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Поиск по имени снова даёт обычный для отсутствующего имени результат или находит более новую регистрацию. Чужой или устаревший номер даёт [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Ноль, изменение во время GC или закрытия, отзыв во время активного вызова, включая рекурсию, дают [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). Повторите отзыв в потоке владельца после выхода из обработчика.

Храните модуль и данные хоста до успешного отзыва или полного уничтожения контекста. Отдельно завершите остальные вызовы, включая обработчики v1, финализаторы и асинхронную работу. Локальный номер не даёт прав удалённого доступа. Динамическая загрузка, выгрузка модуля целиком и FRE остаются открыты. См. [сценарии C89](../tests/native_lease.c) и [отказы выделения памяти](../tests/global_native_replacement_allocation.cpp).

<a id="capture-access"></a>
## v0.2857 — Разрешения захвата в AIR

Прочитайте статическое свойство permissionStatus у flash.media.Camera или flash.media.Microphone в корне SWF44, 50 или 51. Эти свойства AIR 24 доступны независимо от предела общего API Player. FlashVM показывает два результата решения хоста. Доступный вызывающему источник даёт "granted". Отсутствие источника, отзыв или разрешение другому URL дают "denied". Чтение не открывает устройство, не вызывает геттер гостя, не запрашивает согласие ОС и не меняет права.

```actionscript
import flash.media.Camera;
import flash.media.Microphone;

if (Camera.permissionStatus == "granted") {
    trace(Camera.names);
}
trace(Microphone.permissionStatus);
```

Сначала хост получает разрешение платформы. В безопасной точке потока владельца вызовите [fvm_avm2_set_camera_source_for_movie](../include/flashvm/avm1_camera.h#L50) или [fvm_avm2_set_microphone_source_for_movie](../include/flashvm/avm1_microphone.h#L43) для доверенного фильма с URL HTTP(S). При каждом чтении проверяется точный URL. Его изменение сразу влияет на доступ. Прежние [fvm_avm1_set_camera_source](../include/flashvm/avm1_camera.h#L34) и [fvm_avm1_set_microphone_source](../include/flashvm/avm1_microphone.h#L27) с ненулевым именем дают доступ всему контексту, с NULL отзывают соответствующий источник. Наличие устройства само по себе не означает согласия пользователя.

Запись даёт ReferenceError 1074. Обычный Player, включая дочерние фильмы, получает 1069 при чтении и 1056 при записи. [36 сценариев со смешанными доменами](../tests/avm2_capture_origin.cpp) проверяют оба движка, смену URL, замену, отзыв, GC и согласованность со списком имён и выдачей устройства. Остаются класс PermissionStatus, другие состояния, requestPermission, события разрешений и диалоги платформы. Сравнение с бинарной сборкой SDK и проверка на устройствах ещё не выполнены.

[Camera](https://airsdk.dev/reference/actionscript/3.0/flash/media/Camera.html#permissionStatus) · [Microphone](https://airsdk.dev/reference/actionscript/3.0/flash/media/Microphone.html#permissionStatus) · [PermissionStatus](https://airsdk.dev/reference/actionscript/3.0/flash/permissions/PermissionStatus.html)

<a id="native-group"></a>
## v0.2858 — Групповой отзыв перед выгрузкой модуля

Вызовите [fvm_native_lease_revoke_many](../include/flashvm/native_lease.h#L49) в потоке владельца. Хост передаёт неизменяемый на время вызова массив различных активных регистраций одного контекста. NULL допустим только при нулевом размере. При доступном владельце пустая группа даёт успех. Функция хоста сохраняет разметку обеих согласуемых таблиц.

```c
#include "flashvm/native_lease.h"

FVM_Result detach_pair(FVM_Context *owner, FVM_NativeLease a, FVM_NativeLease b)
{
    FVM_NativeLease group[2];
    group[0] = a;
    group[1] = b;
    return fvm_native_lease_revoke_many(owner, group, 2);
}
```

Ядро проверяет всю группу до отзыва. Память не выделяется, обработчики хоста не вызываются. Чужой или устаревший номер даёт [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Повтор, ноль, занятый обработчик, недоступное состояние владельца или отсутствие непустого массива дают [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). В случае ошибки все регистрации и корни GC сохраняются. После [FVM_OK](../include/flashvm/flashvm.h#L44) сохранённые функции больше не вызывают эти обработчики даже при повторном использовании имён новой библиотекой. При ошибке отзыва библиотеку выгружать нельзя.

В Linux соберите flashvm_tests_native_unload и запустите `ctest -R '^flashvm_tests_native_unload$' --output-on-failure` в каталоге тестовой сборки. [Тестовый модуль](../tests/native_unload/module.c) не линкуется с VM. [Хост проверки](../tests/native_unload/host.c) выполняет 32 цикла загрузки и выгрузки, сохраняя Function в глобальной переменной AVM1. Попытка отозвать группу из выполняющегося обработчика должна завершиться отказом с сохранением первой функции. После dlclose оба движка вызывают сохранённую обёртку и получают [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Там, где доступен RTLD_NOLOAD, дополнительно проверяется отсутствие модуля. [Проверка C89](../tests/native_lease.c) охватывает чужие контексты, замену имени, GC и откат.

В тесте известны все точки входа в модуль. Хост должен отдельно завершить вызовы v1, финализаторы, обращения из других контекстов, фоновые потоки и отложенные операции. Загрузчик для гостя, удалённые полномочия и формат пакета здесь не определяются.

<a id="nullish"></a>
## v0.2859 — Подстановка и условное чтение членов AS3

В [описании операторов AIR](https://airsdk.dev/reference/actionscript/3.0/operators.html) эти выражения относятся к ActionScript 3.1 и AIR 50. [Отдельная грамматика C99](../../compiler/as3/frontend/grammar/expressions.atg) сохраняет позиции обоих двухбайтовых операторов. [Грамматика проектов](../../fir/v1/compiler/source-grammar/scalar.atg) и [переходы FIR](../../fir/v1/compiler/lower_conditions.inc) используют переносимые операции ABC 46.16 на существующих целях. Новых инструкций и API Player не требуется. В скалярных учебных профилях эти операторы не включены.

```actionscript
var missing:Object = null;
var current:Object = {value: 0};
trace(current?.value ?? 7);
trace(missing?.lookup(answer()) ?? 7);
```

Результат — 0 и 7. При null пропускаются поиск метода и вычисление аргумента. Для живого объекта действует обычный доступ к открытому члену. В цепочке проверяется каждый явно отмеченный получатель. Оператор ?? вычисляет левую часть один раз и строго сравнивает с null и undefined. Только при этих двух значениях выполняется правая часть. В смешанных логических выражениях используйте скобки. Сейчас ?? связывается слева направо, его приоритет ниже логического ИЛИ и выше условного выражения. Остаются условная запись, вычисляемые имена и сверка получателя undefined и смешанных приоритетов с SDK.

[Документ](../../disVM/compiler/examples/as3-target/nullish/TargetDocument.as3) · [Проверка числа вызовов](../../disVM/compiler/examples/as3-target/nullish/answer.as3) · [Драйвер компилятора](../../disVM/compiler/tests_as3_target_playback.py) · [Проверка исполнения](../tests/avm2_zws.cpp).

SWF13 и SWF43 проверены в FWS, CWS и ZWS со сценой и без неё, с оптимизацией и без. Интерпретатор и нативный JIT x86-64 сверяют все 20 записей trace. Каждый режим также воспроизводит отдельные копии с тестовыми заголовками SWF50 и SWF51 через явную загрузку AIR. Сам компилятор по-прежнему выпускает цели Player до SWF43. Совместимость с SDK AIR, float и ABC 47.16 остаётся открытой.

<a id="native-workers"></a>
## v0.2862 — Время жизни модуля в рабочих контекстах

Одна загруженная библиотека может обслуживать несколько независимых контекстов. Сохраняйте код библиотеки и данные хоста, пока хотя бы один рабочий поток может войти в модуль. Каждый владелец устанавливает собственные обработчики через [таблицу v2](NATIVE_API.ru.md). Отзывайте их в этом же контексте. Перед последним dlclose дождитесь всех потоков, включая остановленные. Успешный отзыв действует только в своём контексте.

[Проверка рабочих потоков](../tests/native_unload/workers.c) в Linux расширяет [пример выгрузки](#native-group). В каждом из 32 циклов модуль остаётся активным в хосте. Хост запускает два приостановленных потока, третьему заранее запрашивает остановку. Тот проверяет запрос и выходит до регистрации функций. Каждый работающий поток использует собственные данные, сохраняет Function в своей глобальной переменной и пытается совместно отозвать свой и чужой номера. После отказа собственная функция должна работать. После успешного отзыва и GC оба движка AVM1 отклоняют сохранённую ссылку. Хост проверяет результаты до уничтожения дескрипторов потоков, вызывает свои функции, отзывает их и выгружает модуль. Объекты между кучами не передаются. Числа отражают объём теста и не ограничивают среду исполнения.

Здесь используется один процесс Linux x86-64. Для отдельных процессов служат существующий [мост StyxRPC](STYX_RPC.ru.md) и [UniBus](../../lib/libunibus/README.ru.md#queue-tests). Локальные указатели функций и номера регистраций не дают удалённых полномочий. Приёмка на двух машинах остаётся открытой.

### Проверки потоков и процессов

В тестовой сборке FlashVM выполните `ctest -R '^flashvm_tests_avm2_worker_values' --output-on-failure`. [Программа проверки](../tests/avm2_worker_values.cpp) по умолчанию запускает SWF9 и SWF10. Для одной версии Player от 9 до 43 используйте, например, `--worker-swf 43`. CTest запускает каждую последующую версию отдельно с пределом в 30 секунд. Трассировка проверяет сохранённую версию, выбранный профиль и фактический движок исполнения. Между обработчиками владелец запускает GC. В Linux с поддержкой StyxRPC прошли 776 сценариев, при локальной сборке — 426.

[Парный пример](../../lib/styxrpc/examples/disvm/LIVE_STAGE.ru.md) проверяет мост AVM1. [Тесты ячеек AVM2](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.ru.md#generated-cells) проверяют запись в обе стороны, устаревшие ревизии и время жизни ссылок на обоих транспортах. В Linux x86-64 прошли все 303 активных теста StyxRPC. Четыре независимые проверки интерфейсов Flex отключены из-за отсутствия SDK. Отдельная серия для генератора добавляет 13 тестов. В DisVM прошли 96 нативных сценариев и 42 проверки хоста. В отдельном прогоне 35 заголовков Player прошли 140 двусторонних обменов ячейками (два движка и два транспорта на версию). Все процессы выполнялись на одной машине.

<a id="permission-traits"></a>
## v0.2865 — Константы разрешений AIR и видимость свойств

Класс [flash.permissions.PermissionStatus](https://airsdk.dev/reference/actionscript/3.0/flash/permissions/PermissionStatus.html) доступен в явно допущенных доменах SWF44, 50 и 51 независимо от общего предела API Player. Четыре статические константы String доступны только для чтения и не перечисляются. В справочнике AIR константы DENIED, GRANTED и UNKNOWN относятся к AIR 24, ONLY_WHEN_IN_USE — к AIR 29. В [справочнике PermissionManager](https://airsdk.dev/reference/actionscript/3.0/flash/permissions/PermissionManager.html) указана строка неизвестного состояния.

| Константа | Значение | Смысл |
| --- | --- | --- |
| DENIED | denied | Доступ отклонён или отсутствует. |
| GRANTED | granted | Доступ разрешён. |
| ONLY_WHEN_IN_USE | onlyWhenInUse | ОС разрешает доступ во время использования. |
| UNKNOWN | unknown | Решение о разрешении ещё не принято. |

```actionscript
import flash.permissions.PermissionStatus;
import flash.media.Camera;

if (Camera.permissionStatus == PermissionStatus.GRANTED) {
    trace(Camera.names);
}
```

[Общий допуск вызывающего](../src/avm2/air_permissions.hpp) применяется к статическому и рефлективному поиску класса, свойствам захвата и проверкам принадлежности. Фильм Player не может получить класс AIR по имени или прочитать его константы через заимствованный объект класса. Доступный трейт даёт true для hasOwnProperty и in, false для propertyIsEnumerable. Скрытый трейт даёт false во всех трёх проверках без исключения и обращения к устройству. Чтение скрытого трейта даёт ReferenceError 1069, запись — 1056; запись доступной константы или статуса захвата — 1074.

Два свойства захвата по-прежнему возвращают только granted или denied согласно существующему решению хоста. Остальные константы — значения для будущих API, а не свидетельство запроса к ОС, отслеживания активности приложения или доступа к устройству. PermissionManager, requestPermission, физические устройства, каталог AIR для компиляторов и независимое сравнение с AIR SDK остаются открытыми.

В каталоге тестовой сборки FlashVM выполнить `ctest -R '^flashvm_tests_avm2_air_permissions$' --output-on-failure`. [Авторский тест ABC](../tests/avm2_air_permissions.cpp) проверяет поиск класса, доступ через заимствованный класс, наличие свойств, ошибки, GC и независимую выдачу/отзыв источников с тремя заголовками AIR в обоих движках.

<a id="native-table-v3"></a>
## v0.2866 — Согласуемая локальная таблица v3

Разметка v1 и v2, символы запросов и ABI ядра не изменены. Хост и доверенный модуль C89, которым нужен групповой отзыв, согласуют [`FVM_NativeApiV3`](../include/flashvm/native_lease.h#L77) через [`fvm_native_api_query_v3`](../include/flashvm/native_lease.h#L94). Полная вложенная таблица v2 содержит v1, регистрацию и отзыв одной записи с прежними смещениями в v2. Новая точка входа `lease_revoke_many` прямо вызывает имеющийся транзакционный групповой отзыв, а не второй реестр. Отдельно передавать указатель на эту функцию расширению больше не требуется.

```c
#include "flashvm/native_lease.h"

FVM_NativeApiV3 api = {0};
api.struct_size = sizeof(api);
if (fvm_native_api_query_v3(FVM_NATIVE_API_VERSION_3,
                           FVM_ABI_VERSION, &api) != FVM_OK)
{
    /* Не устанавливать модуль, требующий v3. */
    return FVM_UNSUPPORTED;
}
/* api.v2.v1: исходные операции; api.v2: операции с одной записью. */
/* В безопасной точке владельца отозвать зарегистрированные записи. */
status = api.lease_revoke_many(context, leases, count);
```

Пример предполагает контекст владельца `context`, заимствованный массив из `count` зарегистрированных номеров и переменную результата `status`. Запрос сверяет точные размер, версию и ABI ядра; при ошибке выход не меняется. Старый хост не должен молча запускать требующий v3 модуль с v2. Групповой отзыв следует [существующему договору](#native-group), включая отказ при выполняющемся обработчике. Выгрузка кода не происходит автоматически, а передача этих адресов между процессами или по сети недопустима.

[Тест согласования C89](../tests/native_lease.c) проверяет слишком малый и большой размеры, нулевой выход, неверную версию и ABI, соседние защитные поля и совпадение адресов v1/v2. [Модуль Linux](../tests/native_unload/module.c) использует только согласованную таблицу v3, проверяет вложенную разметку и ABI, отвергает отсутствие точки группового отзыва. [Хост](../tests/native_unload/host.c) и [рабочие потоки](../tests/native_unload/workers.c) вызывают ту же функцию для проверки отката, отзыва и сохранённых функций в 32 реальных циклах выгрузки/загрузки библиотеки, с 64 активными и 32 отменёнными потоками, в том числе в нативном JIT. Это пока пример доверенного модуля под управлением хоста; общий загрузчик, ANE/FRE, другие ОС и независимые машины остаются открытыми задачами.

<a id="permission-event"></a>
## v0.2868 — AIR PermissionEvent

Для допущенных AIR SWF44/50/51 [справка PermissionEvent в AIR 24](https://airsdk.dev/reference/actionscript/3.0/flash/events/PermissionEvent.html) задаёт конечный подкласс Event в flash.events. Он наследует систему событий и имеет одно строковое поле только для чтения. FlashVM повторно использует [таблицу нативных данных событий](../src/avm2/payload_events.cpp) и действующий диспетчер; класс сам по себе не запрашивает разрешение ОС.

| Член | Договор |
| --- | --- |
| PERMISSION_STATUS | Статическая неизменяемая строка: permissionStatus. |
| PermissionEvent(type, bubbles, cancelable, status) | Обязательный тип; умолчания false, false, denied. |
| status | Строка только для чтения; сохраняется в clone. |
| clone() | Новый PermissionEvent с теми же флагами, типом и состоянием, отдельным состоянием доставки. |
| toString() | Переносимый формат Event с полем status; точное сравнение с поставщиком ещё предстоит. |

Пример явного синтетического уведомления (не выдача разрешения ОС):

```actionscript
import flash.events.EventDispatcher;
import flash.events.PermissionEvent;
import flash.permissions.PermissionStatus;

var dispatcher:EventDispatcher = new EventDispatcher();
dispatcher.addEventListener(PermissionEvent.PERMISSION_STATUS,
    function(event:PermissionEvent):void { trace(event.status); });
dispatcher.dispatchEvent(new PermissionEvent(PermissionEvent.PERMISSION_STATUS,
    false, false, PermissionStatus.DENIED));
```

[Общий допуск вызывающего](../src/avm2/air_permissions.hpp) разрешает статическое имя и рефлективный поиск класса только в AIR. Player не может создать экземпляр через заимствованный класс, его константа скрыта. Заимствованный экземпляр сохраняет базовые свойства Event, но status скрыт: проверка наличия даёт false, чтение/запись — ошибки 1069/1056. В AIR константа и status не перечисляются, присваивание даёт 1074. Форматирование заимствованного Player события опускает status. Нативная иерархия запрещает наследование от конечного класса.

[Авторский тест ABC](../tests/avm2_air_permissions.cpp) проверяет статический и динамический поиск, значения по умолчанию и явные данные, идентичность класса и базовый тип, clone и GC, доставку и отмену события слушателем AIR и доступ между доменами. Оба режима исполнения работают с тремя допущенными заголовками AIR и дочерним SWF43. Создание такого события не изменяет разрешений хоста и не порождает системных уведомлений. Автоматическая доставка от ОС, PermissionManager, requestPermission, каталог AIR для компиляторов, проверка с поставщиком и физическими устройствами остаются открытыми задачами.

В сборке Linux x86-64 minimal-JIT с CMake 3.10.3 успешно выполнены 14 из 16 выбранных тестов CTest, без ошибок. События жестов и StageVideo пропущены в этом профиле; физические устройства, Windows и Android не проверены.

<a id="air51-sequences"></a>
## v0.2870 — Запросы String, Array и Vector в AIR 51

Справочники AIR 51: [String](https://airsdk.dev/reference/actionscript/3.0/String.html), [Array](https://airsdk.dev/reference/actionscript/3.0/Array.html), [Vector](https://airsdk.dev/reference/actionscript/3.0/Vector.html). Шесть новых методов:

| Получатель | Член | Результат |
| --- | --- | --- |
| String | startsWith(other:String), endsWith(other:String) | Boolean; сравнение префикса/суффикса с учётом регистра, в том числе пустой строки. |
| Array, Vector | includes(item:*) | Boolean по нестрогому равенству ActionScript (`==`), не по строгому равенству или SameValueZero из JavaScript. |
| Array, Vector | isEmpty() | Boolean; нулевой должна быть длина, а не количество заполненных ячеек. |

```actionscript
trace("FlashVM".startsWith("Flash")); // true
trace("FlashVM".endsWith("VM"));      // true
trace([1, 2].includes("1"));          // true
trace([].isEmpty());                 // true
var v:Vector.<int> = new <int>[1, 2];
trace(v.includes("2"));              // true
```

[Реализация](../src/avm2/air51_sequences.cpp) повторно использует преобразование UTF-16, сравнение AVM2, удерживаемые операнды и лимиты работы. Строки с известной длиной сохраняют нулевые байты и одиночные суррогаты. Обход коллекций ограничен исходной длиной и заново читает каждый элемент; у укороченного Vector прекращается на текущей длине. Сами методы не изменяют коллекции. Приведение аргумента использует действующие правила String. Неверная арность вызывает ArgumentError 1063. Методы доступны только из вызывающего домена SWF51; заимствование нативного замыкания не даёт доступ старому вызывающему. Авторские динамические свойства Array работают независимо от профиля.

[Авторский тест ABC](../tests/avm2_air_sequences.cpp) проверяет прямые и динамические имена, арность, извлечение методов, GC, нестрогое равенство и изоляцию вызывающих профилей. Для точных правил AIR с null в String, разреженными/изменяющимися коллекциями, прототипами и каталога компилятора ещё нужны независимые тесты AIR SDK. Это частичный шаг R53, а не завершение библиотеки AIR 51.

Проверка Linux x86-64 minimal-JIT, CMake 3.10.3: 15 из 16 выбранных регрессий прошли, одна пропущена; ошибок нет. Новый тест прошёл все шесть сочетаний SWF44/50/51 и интерпретатора/JIT без отката JIT. Независимый AIR SDK и другие платформы не проверены.

<a id="native-module-loader"></a>
## v0.2872 — Локальный загрузчик нативных C-модулей (R55)

[Интерфейс C89 хоста](../include/flashvm/native_module.h) повторно использует согласуемую нативную таблицу v3 и отзыв отдельной регистрации. Доверенная динамическая библиотека экспортирует неизменяемый символ данных со связностью C `flashvm_native_module_v1`: точный размер дескриптора, версию формата 1, ABI ядра, версию таблицы 3 и массив экспортов с длиной. ANE, ZIP-манифест, генерируемые заглушки и прямая линковка с FlashVM не нужны. Это локальный ABI указателей, не представление удалённого контекста.

| Операция хоста | Договор |
| --- | --- |
| [`fvm_native_module_open`](../include/flashvm/native_module.h#L84) | Открыть явно разрешённый абсолютный путь UTF-8. Проверить размер/версию дескриптора, ABI ядра и таблицы до регистрации. |
| [`fvm_native_module_export_count`](../include/flashvm/native_module.h#L96) / [`fvm_native_module_export_name`](../include/flashvm/native_module.h#L97) | Прочитать имена с длиной по индексу; заимствованные метаданные действуют только до закрытия модуля. |
| [`fvm_native_module_register`](../include/flashvm/native_module.h#L113) | Зарегистрировать экспорт по индексу с необязательным корнем capture. Запись реестра отзыва выделяется до регистрации; у каждой замены свой номер. |
| [`fvm_native_module_close`](../include/flashvm/native_module.h#L134) | Атомарно отозвать все учтённые регистрации, затем выгрузить. Активный callback блокирует закрытие целиком. Сохранённые функции не переходят в код модуля. При ошибке выгрузки ОС handle остаётся для повторной попытки, регистрации отозваны. |

В модуле без линковки userdata обработчика — заимствованный [`FVM_NativeModuleCallV1`](../include/flashvm/native_module.h#L61) с таблицей v3 хоста и прикладным userdata. Первый аргумент callback по-прежнему непрозрачный локальный `FVM_Context*`. См. [исходник модуля](../tests/native_module/module.c) и [исходник хоста](../tests/native_module/host.c); CMake 3.10 собирает независимую библиотеку и хост. Минимальный порядок вызовов (обработка ошибок и создание контекста опущены):

```c
FVM_NativeModule *module = NULL;
size_t count = 0;
FVM_Result status = fvm_native_module_open(context, absolute_path, app_state, &module);
if (status == FVM_OK) {
    status = fvm_native_module_export_count(module, &count);
    if (status == FVM_OK && count != 0)
        status = fvm_native_module_register(module, 0, NULL);
    /* Хост останавливает работу модуля до close, затем уничтожает контекст. */
    if (fvm_native_module_close(module) == FVM_OK)
        module = NULL;
}
```

Это **только хостовая операция** с доверенным нативным кодом: загрузчик ОС может выполнить инициализацию до проверки дескриптора; дескриптор и непрозрачные указатели не создают песочницу. Потоки модуля, регистрации вне механизма lease, посторонние контексты и внешние точки входа останавливает хост. В v0.2872 handle требовалось закрыть до уничтожения контекста; см. новое правило [v0.2874](#native-module-owner-teardown). Прокси удалённых сеансов и адаптация ANE/FRE остаются открытыми. Проверки путей гостя и полномочия DisVM VFS не добавляются и не меняются. Адаптеры POSIX и Win32 присутствуют; Linux x86-64 проверен, Win64/Android/macOS не проверены.

[Адаптер платформы](../src/capi/native_module_platform.cpp) использует локальную загрузку ОС; [реестр](../src/capi/native_module.cpp) не дублирует регистрацию/GC. Некорректные экспорты отклоняются при чтении или регистрации. Бинарные тестовые файлы в Git не входят. Linux-тест загружает совместимую/несовместимую по ABI библиотеку и библиотеку без дескриптора; проверяет неизменность выходов, удержанный и чужой capture, несколько поколений, откат при активном закрытии, фактическую выгрузку, недействительность сохранённых функций и независимую замену. Исполняются реальные интерпретатор/JIT AVM1; приёмка модуля с AVM2 оставалась открытой на этом этапе; см. [0.2877](#native-module-avm2).

Проверка Linux x86-64 minimal-JIT, CMake 3.10.3: 10/10 выбранных регрессий прошли, без ошибок и пропусков. Новый загрузчик: 16 поколений, 48 запретов активного закрытия, 16 освобождённых capture; независимый DSO не импортирует символы FlashVM. Прежний тест таблицы v3: 32 перезагрузки, 64 активных рабочих потока, 32 отмены.

<a id="native-module-owner-teardown"></a>
## v0.2874 — Уничтожение владельца нативного модуля (R55)

[Открытый C ABI](../include/flashvm/native_module.h) не изменён. Контекст ведёт двусвязный список успешно открытых handles без дополнительного выделения памяти. При уничтожении владельца сначала останавливаются его службы и потоки; библиотека остаётся загруженной до завершения финализации объектов. Непосредственно перед удалением контекста [внутреннее уведомление](../src/core/native_module_context.hpp) обнуляет ссылки handles на владельца и очищает реестр leases. Оно не вызывает код модуля и не выгружает библиотеку.

- У живого владельца прежний атомарный групповой отзыв перед выгрузкой сохраняется.
- При активной операции загрузки/регистрации/выгрузки вложенное уничтожение владельца отклоняется. Во время любого этапа очистки владельца операции модуля блокируются.
- После завершённого уничтожения метаданные и регистрация возвращают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) без изменения выходных параметров. Допустим только [`fvm_native_module_close`](../include/flashvm/native_module.h#L134) в потоке прежнего владельца; хост по-прежнему отвечает за остановку внешних точек входа и время жизни userdata.
- Несколько контекстов могут независимо открыть одну DSO. Закрытие одного handle не отзывает функции другого и не выгружает библиотеку, пока ОС удерживает другие ссылки. Это не удалённая сессия или многопроцессный менеджер.

[Регрессия C89](../tests/native_module/host.c) проверяет уничтожение контекста раньше модуля, удаление средней записи списка, пустой handle, финализатор capture с вложенным close, неизменность результатов ошибки, продолжение исполнения другим владельцем и фактическую выгрузку после последнего close в Linux. Автоматическая выгрузка при уничтожении контекста намеренно не выполняется: хост может иметь внешних пользователей библиотеки. ANE/FRE, независимые платформенные тесты, удалённые контексты и G8 остаются открытыми.

Проверка Linux x86-64 minimal-JIT, CMake 3.10.3: 10/10 выбранных регрессий прошли, включая новые сценарии уничтожения владельца, все сочетания AIR SWF44/50/51 и интерпретатора/JIT. В новом сценарии финализатор вызван один раз, второй владелец выполнил четыре входа в callback. Платформенные библиотеки Windows/Android/macOS не проверены.

<a id="native-module-avm2"></a>
## v0.2877 — Вызов явно переданных нативных функций из AVM2 (R55)

Хост может получить зарегистрированную отзываемую функцию через `fvm_get_global(context, "moduleAdd", &value)` и явно передать значение гостевой функции. Удерживать значение при выделении памяти или повторном входе нужно по действующему контракту корней C API. Используются тот же отзываемый шлюз и трассируемый якорь, что в AVM1; новые публичные ABI и неявное разрешение нативных глобальных имён AS3 не добавлены.

| Операция AVM2 | Локальная поддержка |
| --- | --- |
| Прямой вызов, обычные или вычисляемые имена `Function.call` и `Function.apply` | Действующий вызов C получает аргументы и объект того же контекста. Null/undefined используют правило глобального получателя C API. Примитивный получатель вызывает TypeError. |
| `typeof`, `is Function`, `length` | Тип функции сохраняется после отзыва; length равен 0, так как ABI C не задаёт формальную арность. |
| Сохранённая функция после закрытия | Шлюз возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49), выгруженный код не исполняется. Активный вызов отклоняет вложенное закрытие модуля. |

Мост проверяет регистрацию шлюза, вид ресурса, владельца и трассируемый якорь, а не произвольные функции хоста. Общий путь [`fvm_function_invoke`](../include/flashvm/function.h#L79) удерживает аргументы, получателя и результат при GC; до входа проверяются число аргументов, бюджет работы и глубина. Действующий предел глубины 64; логический снимок требует места для count+1 значений [FVM_Value](../include/flashvm/value.h#L26) и счётчика unsigned int. Проверки не ограничивают внутреннее выделение памяти нативной библиотекой. Конструкторы, дополнительные callbacks коллекций/событий/worker, удалённые прокси, ANE/FRE и G8 остаются открытыми. Песочница и новые разрешения не добавляются.

[Мост](../src/avm2/native_lease_call.cpp) · [Шлюз](../src/capi/native_lease.cpp) · [Регрессия с реальной динамической библиотекой](../tests/native_module/avm2.cpp). Исходный ABC проверяет SWF9 и явный AIR SWF51, интерпретатор и JIT, встроенный NUL, корни GC и выгрузку/отзыв. Linux x86-64 minimal-JIT, CMake 3.10.3: 15 выбранных регрессий прошли после объединения с обновлённым register JIT, включая проверку вложенных циклов с границами из вызывающего метода.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ABI_VERSION` | macro / define | [include/flashvm/flashvm.h:25](../include/flashvm/flashvm.h#L25) |
| `FVM_AIR_33_1` | enum constant | [include/flashvm/air.h:19](../include/flashvm/air.h#L19) |
| `FVM_AIR_50` | enum constant | [include/flashvm/air.h:20](../include/flashvm/air.h#L20) |
| `FVM_AIR_51` | enum constant | [include/flashvm/air.h:21](../include/flashvm/air.h#L21) |
| `fvm_air_inspect` | function | [include/flashvm/air.h:33](../include/flashvm/air.h#L33) |
| `fvm_air_load_memory` | function | [include/flashvm/air.h:45](../include/flashvm/air.h#L45) |
| `FVM_AIRProfile` | enum | [include/flashvm/air.h:17](../include/flashvm/air.h#L17) |
| `fvm_avm1_set_camera_source` | function | [include/flashvm/avm1_camera.h:34](../include/flashvm/avm1_camera.h#L34) |
| `fvm_avm1_set_microphone_source` | function | [include/flashvm/avm1_microphone.h:27](../include/flashvm/avm1_microphone.h#L27) |
| `fvm_avm2_set_camera_source_for_movie` | function | [include/flashvm/avm1_camera.h:50](../include/flashvm/avm1_camera.h#L50) |
| `fvm_avm2_set_microphone_source_for_movie` | function | [include/flashvm/avm1_microphone.h:43](../include/flashvm/avm1_microphone.h#L43) |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `fvm_get_global` | function | [include/flashvm/value.h:125](../include/flashvm/value.h#L125) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movieclip_advance` | function | [include/flashvm/movieclip.h:167](../include/flashvm/movieclip.h#L167) |
| `fvm_native_api_query_v2` | function | [include/flashvm/native_lease.h:69](../include/flashvm/native_lease.h#L69) |
| `fvm_native_api_query_v3` | function | [include/flashvm/native_lease.h:94](../include/flashvm/native_lease.h#L94) |
| `FVM_NATIVE_API_VERSION_2` | macro / define | [include/flashvm/native_lease.h:13](../include/flashvm/native_lease.h#L13) |
| `FVM_NATIVE_API_VERSION_3` | macro / define | [include/flashvm/native_lease.h:72](../include/flashvm/native_lease.h#L72) |
| `fvm_native_lease_register` | function | [include/flashvm/native_lease.h:26](../include/flashvm/native_lease.h#L26) |
| `fvm_native_lease_revoke` | function | [include/flashvm/native_lease.h:36](../include/flashvm/native_lease.h#L36) |
| `fvm_native_lease_revoke_many` | function | [include/flashvm/native_lease.h:49](../include/flashvm/native_lease.h#L49) |
| `fvm_native_module_close` | function | [include/flashvm/native_module.h:134](../include/flashvm/native_module.h#L134) |
| `fvm_native_module_export_count` | function | [include/flashvm/native_module.h:96](../include/flashvm/native_module.h#L96) |
| `fvm_native_module_export_name` | function | [include/flashvm/native_module.h:97](../include/flashvm/native_module.h#L97) |
| `fvm_native_module_open` | function | [include/flashvm/native_module.h:84](../include/flashvm/native_module.h#L84) |
| `fvm_native_module_register` | function | [include/flashvm/native_module.h:113](../include/flashvm/native_module.h#L113) |
| `FVM_NativeApiV2` | struct | [include/flashvm/native_lease.h:54](../include/flashvm/native_lease.h#L54) |
| `FVM_NativeApiV3` | struct | [include/flashvm/native_lease.h:77](../include/flashvm/native_lease.h#L77) |
| `FVM_NativeFunction` | callback typedef | [include/flashvm/value.h:41](../include/flashvm/value.h#L41) |
| `FVM_NativeModule` | struct | [src/capi/native_module.cpp:12](../src/capi/native_module.cpp#L12) |
| `FVM_NativeModuleCallV1` | struct | [include/flashvm/native_module.h:61](../include/flashvm/native_module.h#L61) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:233](../src/core/runtime.hpp#L233) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_standard_install` | function | [include/flashvm/standard.h:23](../include/flashvm/standard.h#L23) |
| `FVM_SWF_DEFAULT_LIMIT` | macro / define | [include/flashvm/swf.h:15](../include/flashvm/swf.h#L15) |
| `fvm_swf_root` | function | [include/flashvm/swf.h:146](../include/flashvm/swf.h#L146) |
| `FVM_SWFInfo` | struct | [include/flashvm/swf.h:19](../include/flashvm/swf.h#L19) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
