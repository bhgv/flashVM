# Как передать функцию FRE в FlashVM

**0.3189 · Статусы FRE.** [Регистрация нативного сигнала](FVM_FRE_EXTENSION_STATUS_NOTIFY.ru.md) и [общий счётчик очередей](FVM_FRE_EXTENSION_STATUS_PENDING.ru.md) позволяют событийное встраивание без изменения ABI AIR.

**0.3136 · [FRENewObject](FRENEWOBJECT.ru.md).** В вызове AIR можно создать экземпляр публичного наследника Object, уже инициализированного в вызывающем фильме.

**0.3135 · [FRE](FRECALLOBJECTMETHOD.ru.md).** Публичные методы, слоты и аксессоры локальных наследников Object доступны с общим бюджетом AIR.

**0.3130 · FRE.** У [ошибок AVM2](FREGETOBJECTPROPERTY.ru.md) доступны три поля только для чтения из нативного кода. Скриптовые подклассы и удалённые токены не входят в профиль.

**0.3129 · FRE.** Для синхронного [вызова из AIR](FRECALLOBJECTMETHOD.ru.md) нужно собственное поле обычного Object с замыканием ABC. Поиск в прототипах и удалённые токены пока не поддерживаются.

**0.3128.** [FRECallObjectMethod](FRECALLOBJECTMETHOD.ru.md#vector) поддерживает slice и concat для типизированных векторов, а также push, unshift, pop, shift и reverse для чисел.

**0.3127.** [FRENewObject](FRENEWOBJECT.ru.md#vector) создаёт типизированные векторы. Чтение и запись length и fixed доступны через свойства. При fixed=true длина защищена, существующие элементы можно менять.

**0.3126.** [Matrix3D](FRECALLOBJECTMETHOD.ru.md#matrix3d) имеет тип FRE_TYPE_OBJECT. Свойство position возвращает независимый Vector3D, rawData — копию Vector.&lt;Number&gt; из 16 чисел по столбцам. Для записи присвойте изменённую копию обратно. Для rawData значение null и длина, отличная от 16, не меняют матрицу. determinant доступен только для чтения.

**0.3122.** [Vector3D](FRECALLOBJECTMETHOD.ru.md#vector3d) имеет тип FRE_TYPE_OBJECT. Расширение может изменять x, y, z и w конечными Number. Свойства length и lengthSquared доступны только для чтения.

**0.3121 · Date.** [FRENewObject](FRENEWOBJECT.ru.md) создаёт встроенные даты. Объекты Date из AMF0 и AMF3 поддерживают тот же набор методов [FRECallObjectMethod](FRECALLOBJECTMETHOD.ru.md#date).

**0.3119.** В локальном частном ByteArray с objectEncoding 0 доступны чтение и запись [AMF0](FRECALLOBJECTMETHOD.ru.md#данные-amf0).

**0.3115 · Обычный Object.** [FRESetObjectProperty](FRESETOBJECTPROPERTY.ru.md) создаёт собственные поля в Object, созданном FRENewObject в текущем вызове. У входных объектов сохраняется возможность заменить уже имеющееся записываемое поле.

**0.3114 · ByteArray.** [FRECallObjectMethod](FRECALLOBJECTMETHOD.ru.md) поддерживает readObject() и writeObject(value) на полном локальном ByteArray с objectEncoding 3. При сериализации гостевые обработчики не запускаются. При отказе позиция и данные сохраняются.

**0.3113 · AIR 50/51.** [ExtensionContext.getExtensionInfo и ExtensionInfo.load](AIR_EXTENSION_INFO.ru.md) позволяют проверить регистрацию, прочитать метаданные и запустить расширение. Для переводов выбирается первая непустая запись XML в порядке документа.

**0.3112 · ExtensionContext.call.** Для экземпляра из AS3 неизвестная функция или неправильное имя, включая встроенный ноль, дают ArgumentError. После dispose и при недействительном токене результата возникает Error. У этих исключений errorID равен 0. Закрытая метка принадлежит функции, поэтому правило сохраняется после сборки мусора и при вызове сохранённой ссылки с другим получателем. Указатель на уничтоженный контекст не нужен. [Адаптер AVM2](../src/avm2/native_lease_call.cpp) сохраняет ошибки памяти, неподдерживаемых данных и лимитов выполнения. Для объектов, созданных хостом, и прямых вызовов через [fvm_function_invoke](../include/flashvm/function.h#L79) действуют коды C API. [Тест](../tests/fre_air.cpp) проверяет SWF 44, 50 и 51 в обоих режимах.

**0.3111 · AIR 50/51.** Для активации через `ExtensionContext.loadExtension(id, null)` хост может заранее зарегистрировать [проверенный ANE](FVM_FRE_EXTENSION_DEFER_ANE.ru.md) или [обработчики FRE](FVM_FRE_EXTENSION_DEFER.ru.md). До активации createExtensionContext возвращает null, а [fvm_fre_context_create](../include/flashvm/fre.h#L101) возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49).

**0.3107 · StatusEvent.** Каждый успешный вызов [fvm_advance](FVM_ADVANCE.ru.md) для активного корня AIR вне паузы, даже с нулевым временем, после обычной работы плеера доставляет не более одного уведомления в созданный из AS3 ExtensionContext. [Диспетчер](../src/capi/fre_dispatch.cpp) чередует расширения и экземпляры до входа в слушатель. У каждого экземпляра своя очередь FIFO. Во время вызова слушателя блокировка реестра снята. Слушатель вправе вызвать dispose, который удалит оставшиеся сообщения своего контекста. При исключении ошибка передаётся вызывающему, событие уже извлечено. Контексты, явно созданные хостом, по-прежнему используют [ручную доставку](FVM_FRE_CONTEXT_DISPATCH_STATUS.ru.md). Прямой шаг MovieClip не опрашивает очередь. [Тест](../tests/fre_air.cpp) проверяет паузу, повторный вход, исключения, самоотзыв и три одновременные очереди.

Для [фабрики AIR](FVM_FRE_EXTENSION_PUBLISH.ru.md) копируется ID длиной от 1 до 1024 байт. Хост задаёт положительный лимит живых экземпляров AS3. При исчерпании лимита создание возвращает null без входа в инициализатор. [Тесты](../tests/fre_air.cpp) проверяют отказ, завершение и повторное использование места.

**0.3104 · Общие данные.** На [объекте, выданном хостом](FVM_FRE_CONTEXT_OBJECT.ru.md), используйте `ctx.actionScriptData = value` или `ctx["actionScriptData"]`. [Чтение](FREGETCONTEXTACTIONSCRIPTDATA.ru.md) и [запись](FRESETCONTEXTACTIONSCRIPTDATA.ru.md) в FRE обращаются к тому же значению. Начальное значение null. Данные хоста и других контекстов независимы. Допустимы null, Boolean, Number, корректные строки UTF-8 явной длины и поддерживаемые локальные объекты FRE. Объект закрепляется с сохранением идентичности. Строка копируется вместе с внутренними нулями. Новое значение проверяется до освобождения старого. При неподдерживаемом типе или нехватке бюджета FRE сохраняются прежние данные. После закрытия контекста сохранённые ссылки теряют доступ.

**0.3100 · Срок действия экспорта.** Хост может передать [диспетчер](FVM_FRE_CONTEXT_DISPATCHER.ru.md) или [именованную функцию](FVM_FRE_CONTEXT_FUNCTION.ru.md) через [брокер функций](REMOTE_FUNCTIONS.ru.md). Передавайте только необходимые полномочия. Диспетчер открывает доступ ко всей таблице. Обработчик работает в потоке брокера с исходной кучей. Токены FRE и указатели хоста остаются на источнике. Перед чтением очереди событий или [закрытием контекста](FVM_FRE_CONTEXT_DISPOSE.ru.md) верните кучу вызовом `fvm_context_function_serve(owner, 0)`. Закрытие контекста снимает его корни в брокере. Пока брокер доступен, вызовы старых прокси возвращают [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). После остановки брокера возможна ошибка транспорта.

[fvm_fre_context_object](FVM_FRE_CONTEXT_OBJECT.ru.md) · [fvm_fre_context_dispatcher](FVM_FRE_CONTEXT_DISPATCHER.ru.md)

[fvm_fre_extension_open_ane](FVM_FRE_EXTENSION_OPEN_ANE.ru.md) связывает проверенную пару библиотек ANE с обработчиками хоста.

[Локальные вызовы геометрии](FRECALLOBJECTMETHOD.ru.md) принимают токены Point и Rectangle. Корень результата сохраняется до выхода из обработчика.

[ColorTransform](FRENEWOBJECT.ru.md) поддерживает [чтение](FREGETOBJECTPROPERTY.ru.md), [запись](FRESETOBJECTPROPERTY.ru.md), [concat и применение к растру](FRECALLOBJECTMETHOD.ru.md). Адаптер сверяет встроенные функции в текущем локальном обработчике.

**0.3029 · R55.** [Поиск границ цвета в BitmapData через FRE](FRECALLOBJECTMETHOD.ru.md#bitmapdata). Метод getColorBoundsRect возвращает независимый Rectangle.

**0.3024 · R55.** [Обмен пикселями BitmapData и ByteArray через FRE](FRECALLOBJECTMETHOD.ru.md#bitmapdata). getPixels и setPixels используют общий с AVM2 код ARGB.

**0.3023 · R55.** [Каналы BitmapData через FRE](FRECALLOBJECTMETHOD.ru.md#bitmapdata). Методы copyChannel и merge используют общий с ActionScript обход без временного растра.

**0.3017 · R55.** [Point и Rectangle](FRENEWOBJECT.ru.md) для [fillRect и copyPixels](FRECALLOBJECTMETHOD.ru.md#bitmapdata) с отсечением, альфа-маской и перекрытием.

**0.3009 · R55.** [Операции с BitmapData из расширения FRE](FRECALLOBJECTMETHOD.ru.md#bitmapdata). Добавлены clone, scroll и floodFill. Произвольные методы гостя пока не поддерживаются.

**0.3005 · R55.** [Доступ FRE к пикселям BitmapData](FRECALLOBJECTMETHOD.ru.md). Четыре метода и три свойства только для чтения. Произвольный код гостя и удалённые вызовы остаются открыты.

[English](FRE_ADAPTER.md) · [Среда AIR](AIR_RUNTIME.ru.md#fre) · [C API](API_INDEX.ru.md) · [Задачи R55](AIR_COMPATIBILITY_ROADMAP.ru.md)

Хост знает адрес инициализатора доверенного расширения. Он запрашивает у него таблицу имён, получает обычную отзываемую Function и передаёт её в ActionScript. Например, два окна могут вызывать одну функцию с разными счётчиками. Закрытие первого контекста отзывает только функции первого окна.

Для поиска файла внутри архива есть отдельный [разбор ANE](FVM_ANE_READ_LIBRARY.ru.md). Он не запускает код. Этот адаптер связывает совместно собранные исходники через [fre.h](../include/flashvm/fre.h) и [fre_values.h](../include/flashvm/fre_values.h). Нужен доверенный нативный код в том же процессе. Ошибка такого кода может остановить процесс.

## Запуск счётчика на C89

Из корня репозитория в Linux с CMake 3.10, компиляторами C и C++ и Make выполните команды ниже. Отдельный AIR SDK для этого примера не требуется.

```sh
ROOT="$PWD"
mkdir -p ../fre-lab
cd ../fre-lab
cmake -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/minimal-jit.defs" \
  -DFVM_BUILD_TESTS=ON -DFVM_BUILD_EXAMPLES=OFF -DFVM_BUILD_STEPCODE=OFF \
  -DFVM_BUILD_MODELIO=OFF -DFVM_BUILD_DESKTOP_FRONTEND=OFF "$ROOT/flashVM"
cmake --build . --target flashvm_tests_fre_example
./flashvm_tests_fre_example
```

[Исходник](../tests/fre_example.c) содержит и расширение, и вызывающую программу. Сначала найдите count_args. Она принимает число аргументов argc и возвращает его как Number. Затем проследите за вызовами в run_counter.

1. [fvm_fre_extension_open](FVM_FRE_EXTENSION_OPEN.ru.md) вызывает initialize один раз и получает counter_init. Хост сохраняет код и его данные до закрытия расширения.
2. [fvm_fre_context_create](FVM_FRE_CONTEXT_CREATE.ru.md) вызывает counter_init. Имя count копируется. На каждую функцию можно передать свой указатель functionData. Ещё один указатель общий для функций экземпляра. Его записывает [FRESetContextNativeData](FRESETCONTEXTNATIVEDATA.ru.md), читает [FREGetContextNativeData](FREGETCONTEXTNATIVEDATA.ru.md).
3. [fvm_fre_context_function](FVM_FRE_CONTEXT_FUNCTION.ru.md) находит count по пяти байтам. Закрепите функцию дополнительно, если она нужна после отзыва. Два числовых аргумента дают строку `count(10, 20) = 2`.
4. [fvm_fre_context_dispose](FVM_FRE_CONTEXT_DISPOSE.ru.md) отзывает все ссылки экземпляра перед его финализатором. После сборки мусора сохранённая функция возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Хост снимает своё закрепление.
5. [fvm_fre_extension_close](FVM_FRE_EXTENSION_CLOSE.ru.md) освобождает расширение после последнего экземпляра. При успехе пример печатает `Revoked count returned FVM_NOT_FOUND.`. При ошибке он сообщает операцию и завершается с ненулевым кодом.

## Значения и границы

Определите тип через [FREGetObjectType](FREGETOBJECTTYPE.ru.md). NULL означает null ActionScript. Другие токены действуют до выхода из текущего обработчика. Даже если значение не меняется, в другом вызове старый токен недействителен.

| Тип | Прочитать | Создать |
| --- | --- | --- |
| Number | [FREGetObjectAsDouble](FREGETOBJECTASDOUBLE.ru.md) | [FRENewObjectFromDouble](FRENEWOBJECTFROMDOUBLE.ru.md) |
| Boolean | [FREGetObjectAsBool](FREGETOBJECTASBOOL.ru.md) | [FRENewObjectFromBool](FRENEWOBJECTFROMBOOL.ru.md) |
| String | [FREGetObjectAsUTF8](FREGETOBJECTASUTF8.ru.md) | [FRENewObjectFromUTF8](FRENEWOBJECTFROMUTF8.ru.md) |
| ByteArray | [FREAcquireByteArray](FREACQUIREBYTEARRAY.ru.md) | Передать из AVM2 |
| BitmapData | [FREAcquireBitmapData2](FREACQUIREBITMAPDATA2.ru.md) | Передать из AVM2 |
| Array / Vector | [FREGetArrayLength](FREGETARRAYLENGTH.ru.md), [FREGetArrayElementAt](FREGETARRAYELEMENTAT.ru.md) | Из AVM2 |
| Object | [FREGetObjectProperty](FREGETOBJECTPROPERTY.ru.md), [FRESetObjectProperty](FRESETOBJECTPROPERTY.ru.md) | Из AVM2 |

У строк байтовая длина FRE **включает** конечный ноль. Встроенные нули сохраняются. Функции Double, Bool и UTF-8 требуют точного соответствия типа. Объекты, кроме обычного Object, Point, Rectangle, ColorTransform, Array, Vector, ByteArray и BitmapData, а также undefined и одиночные суррогаты на входе дают [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) до вызова обработчика.

[Контекст](../src/capi/fre_context.cpp) допускает до 4096 уникальных функций, имя или тип занимает до 1024 байтов UTF-8 без завершающего нуля. [Хранилище значений](../src/capi/fre_values.cpp) ограничивает вызов 64 МиБ либо меньшим ненулевым memory_limit_bytes. Учитываются массив argc × sizeof(FREObject), sizeof([FVM_Value](../include/flashvm/value.h#L26)) на каждый ненулевой токен и копии строк с конечным нулём. Это лимит полезных данных без накладных расходов контейнеров. Токены контекстов и значений выдаются из одного счётчика до UINTPTR_MAX без повторений.

Операции с функциями и данными выполняются синхронно в потоке владельца. Из других потоков доступна отправка событий. Нельзя повторно входить в обработчик или закрывать активный экземпляр. Удаление VM отсоединяет хостовые записи. После этого хост всё равно завершает экземпляры и закрывает расширение. При исключении из финализатора запись уже удалена, повторять вызов нельзя.

[Тест AVM2](../tests/fre_context.cpp) передаёт Function в ABC для SWF 9 и AIR SWF 51. [Таблицы](../tests/fre_tables.cpp) и [бюджеты](../tests/fre_budget.cpp) отдельно проверяют отказы. Привязка класса ExtensionContext, произвольные объекты, наследники Array и загрузка произвольных бинарных расширений остаются открытыми. Сравните с [моделью контекстов AIR](https://docs.ruffle.rs/en_US/air/extensions/WSb464b1207c184b14-2c95362d12937e5c13e-7fff.html).

<a id="script-data"></a>
## R55 · Сохранение значений ActionScript между вызовами FRE

[FRESetContextActionScriptData](FRESETCONTEXTACTIONSCRIPTDATA.ru.md) · [FREGetContextActionScriptData](FREGETCONTEXTACTIONSCRIPTDATA.ru.md)

С v0.2972 контекст хранит копию одного примитива или отдельное закрепление GC для допущенного локального Object, Point, Rectangle, ColorTransform, Array, Vector, ByteArray, BitmapData. Каждый вызов получает свежий токен, чтение объекта создаёт ещё один корень текущего кадра. Объект не копируется и сохраняет идентичность. Начальное значение null, передача NULL очищает слот. При уничтожении VM объектный слот становится null до отсоединённого финализатора; примитивы остаются доступны. Нативный указатель независим. Никогда не сохраняйте сам FREObject. Установка объекта расходует sizeof([FVM_Value](../include/flashvm/value.h#L26)), чтение — два sizeof([FVM_Value](../include/flashvm/value.h#L26)); копии строк учитывают байты с нулём. Каждый инициализатор и финализатор имеет отдельный бюджет. При отказе прежний слот сохраняется. [Проверки объектов](../tests/fre_properties.cpp) включают два независимых закрепления, отказ бюджета, явный GC и отсоединение.

[UTF-8, GC, rollback](../tests/fre_script_data.cpp) · [API](../src/capi/fre_script_data.cpp).

<a id="status"></a>
## R55 · Асинхронные события FRE в AVM2

[FREDispatchStatusEventAsync](FREDISPATCHSTATUSEVENTASYNC.ru.md) · [fvm_fre_context_poll_status](FVM_FRE_CONTEXT_POLL_STATUS.ru.md) · [fvm_fre_context_dispatch_status](FVM_FRE_CONTEXT_DISPATCH_STATUS.ru.md)

Поток расширения отправляет две строки UTF-8 по токену. Владелец извлекает событие в C или доставляет его в AVM2 как StatusEvent. Для созданного вручную контекста диспетчер задаёт хост. Для созданного из AS3 контекста сообщение доставляет цикл AIR. В инициализаторе передайте рабочему потоку только токен FREContext. Для передачи используйте обычную синхронизацию приложения. Отправьте job.done с уровнем info. При обновлении хоста выберите один способ получения события. Вызов poll забирает запись, после него dispatch получит уже следующую. При закрытии непрочитанные записи удаляются. Завершите рабочие потоки до выгрузки нативного кода.

[FIFO](../tests/fre_status.cpp) · [AVM2](../tests/fre_status_avm2.cpp).

<a id="integers"></a>
## R55 · Точные целые числа в FRE

[FREGetObjectAsInt32](FREGETOBJECTASINT32.ru.md) · [FRENewObjectFromInt32](FRENEWOBJECTFROMINT32.ru.md) · [FREGetObjectAsUint32](FREGETOBJECTASUINT32.ru.md) · [FRENewObjectFromUint32](FRENEWOBJECTFROMUINT32.ru.md)

В FlashVM целые представлены Number. Сохраняются все 32 бита. Чтение принимает также Boolean как 0 или 1. Дробь, NaN, бесконечность и число вне диапазона отклоняются без изменения результата.

[C++](../src/capi/fre_integers.cpp) · [int32_t, uint32_t](../tests/fre_integers.cpp) · [AVM2](../tests/fre_context.cpp).

<a id="byte-array"></a>
## R55 · Изменение ByteArray из расширения на C

Передайте локальный ByteArray в [функцию расширения](FVM_FRE_CONTEXT_FUNCTION.ru.md).
Например, для замены первого байта пакета сначала прочитайте остальные аргументы.
Затем вызовите [FREAcquireByteArray](FREACQUIREBYTEARRAY.ru.md), проверьте длину,
измените копию и вызовите [FREReleaseByteArray](FRERELEASEBYTEARRAY.ru.md)
с тем же токеном. Верните токен, чтобы код AVM2 получил исходный объект
с изменёнными байтами и прежней позицией. Сохранять ByteArray в
[данных контекста](FRESETCONTEXTACTIONSCRIPTDATA.ru.md) нельзя.

На время захвата адаптер вычитает полную длину массива из остатка бюджета
вызова. В этом потоке остальные операции FRE, включая отправку статуса,
возвращают `FRE_ILLEGAL_STATE`. Другой поток по-прежнему может отправить
статус. Внутренние буферы потоков данных и общая память Worker недоступны.
При выходе без освобождения вызов завершается ошибкой, изменения незакрытой
копии теряются.

Соберите [тест AIR SWF 51](../tests/fre_byte_array.cpp) в каталоге сборки
из примера выше. Он проверяет границу бюджета, интерпретатор и доступный JIT.

```sh
cmake --build . --target flashvm_tests_fre_byte_array
./flashvm_tests_fre_byte_array
```

<a name="bitmap"></a>

## R55 · Изменение BitmapData из C

[FREAcquireBitmapData](FREACQUIREBITMAPDATA.ru.md) · [FREAcquireBitmapData2](FREACQUIREBITMAPDATA2.ru.md) · [FREInvalidateBitmapDataRect](FREINVALIDATEBITMAPDATARECT.ru.md) · [FREReleaseBitmapData](FRERELEASEBITMAPDATA.ru.md)

Один захват ByteArray или BitmapData на вызов одновременно. Прямой ARGB32 в отдельном буфере, отметки образуют точное объединение областей; запись только при освобождении. Временная память 4N + ceil(N/8) байт для N пикселей в общем бюджете вызова. При незакрытом захвате правки отбрасываются. Слот контекста принимает также освобождённые BitmapData и ByteArray с отдельным закреплением. [Урок](../../ide/tutorials/fre-c-bitmap.ru.md).

Проверка: [flashvm_tests_fre_bitmap_data](../tests/fre_bitmap_data.cpp).

<a name="collections"></a>

## R55 · Array и Vector в C

[FREGetArrayLength](FREGETARRAYLENGTH.ru.md) · [FREGetArrayElementAt](FREGETARRAYELEMENTAT.ru.md) · [FRESetArrayLength](FRESETARRAYLENGTH.ru.md) · [FRESetArrayElementAt](FRESETARRAYELEMENTAT.ru.md)

Обычный локальный Array поддерживает разреженные индексы до 0xfffffffe, логическую длину до 0xffffffff; Vector — плотные типизированные ячейки, с проверкой фиксированной длины. Пропущенная ячейка даёт недействительный ненулевой токен; AS null — нулевой. Чтение объекта удерживает его до конца обработчика, за дополнительный sizeof([FVM_Value](../include/flashvm/value.h#L26)). Записи применяются сразу, копия строки принадлежит VM. Скриптовые геттеры, авторские наследники Array, произвольные объекты и удалённые токены не входят в этот адаптер. [Урок](../../ide/tutorials/fre-c-array.ru.md). [Проверка](../tests/fre_collections.cpp).

<a id="properties"></a>
## v0.2966 — Свойства обычного Object

[FREGetObjectProperty](FREGETOBJECTPROPERTY.ru.md) · [FRESetObjectProperty](FRESETOBJECTPROPERTY.ru.md)

Локальный обычный Object без вызываемого или непрозрачного ресурса, с исходным встроенным прототипом Object, получает FRE_TYPE_OBJECT. Разрешено точное чтение и замена уже существующих собственных открытых данных (включая числовые ключи). Только корректное UTF-8 имя до 1024 байтов без завершающего нуля; ведущие управляющие символы и __proto__ недоступны. Добавлять поля можно только у обычных объектов, созданных FRENewObject в текущем обработчике. Дескриптор accessor/watcher, альтернативное индексное представление и неподдержанные флаги дают FRE_ILLEGAL_STATE, readonly даёт FRE_READ_ONLY при записи. Геттеры, сеттеры, скриптовые исключения и приведение не выполняются. Настоящий undefined получает недействительный ненулевой токен; null — ноль. Результат извлечения объекта удерживается дополнительным корнем, запись использует общий GC-барьер, строки копируются в VM и расходуют общий бюджет. Создание объектов по имени вне [встроенного подмножества](FRENEWOBJECT.ru.md), полный прототипный поиск, вызовы методов, произвольные объекты/классы и загрузка чужого SDK ABI открыты. [Проверки](../tests/fre_properties.cpp): AIR SWF51, интерпретатор/JIT, две границы бюджета и сборка после отсоединения.

## v0.2987 — Создание и заполнение ByteArray

[FRENewObject](FRENEWOBJECT.ru.md) создаёт локальный ByteArray; [FRESetObjectProperty](FRESETOBJECTPROPERTY.ru.md) меняет length, position, objectEncoding и endian; [FREGetObjectProperty](FREGETOBJECTPROPERTY.ru.md) также читает bytesAvailable. После задания длины используется прежний FREAcquireByteArray/FREReleaseByteArray. Без доступа к общей памяти, исполнения гостя или произвольного расширения класса.

[FRECallObjectMethod](FRECALLOBJECTMETHOD.ru.md) выполняет 22 метода локальных ByteArray для чисел, логических значений, текста UTF-8 и переноса данных без исполнения кода гостя. Общий вызов методов, исключения гостя и удалённые токены не реализованы.

## v0.2989 — Создание BitmapData

[FRENewObject](FRENEWOBJECT.ru.md) создаёт ограниченный заполненный BitmapData с точными примитивами ширины, высоты, прозрачности и ARGB. Используется тот же внутренний формат RGBA и запись через [FREAcquireBitmapData2](FREACQUIREBITMAPDATA2.ru.md), без вызова свойств гостя. Пиксели удерживаются после возврата, если результат передан вызывающему.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `fvm_context_function_serve` | function | [include/flashvm/capability.h:80](../include/flashvm/capability.h#L80) |
| `fvm_fre_context_create` | function | [include/flashvm/fre.h:101](../include/flashvm/fre.h#L101) |
| `fvm_fre_context_dispatch_status` | function | [include/flashvm/fre.h:219](../include/flashvm/fre.h#L219) |
| `fvm_fre_context_dispatcher` | function | [include/flashvm/fre.h:228](../include/flashvm/fre.h#L228) |
| `fvm_fre_context_dispose` | function | [include/flashvm/fre.h:121](../include/flashvm/fre.h#L121) |
| `fvm_fre_context_function` | function | [include/flashvm/fre.h:111](../include/flashvm/fre.h#L111) |
| `fvm_fre_context_object` | function | [include/flashvm/fre.h:237](../include/flashvm/fre.h#L237) |
| `fvm_fre_context_poll_status` | function | [include/flashvm/fre.h:210](../include/flashvm/fre.h#L210) |
| `fvm_fre_extension_close` | function | [include/flashvm/fre.h:128](../include/flashvm/fre.h#L128) |
| `fvm_fre_extension_open` | function | [include/flashvm/fre.h:63](../include/flashvm/fre.h#L63) |
| `fvm_fre_extension_open_ane` | function | [include/flashvm/fre.h:93](../include/flashvm/fre.h#L93) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
