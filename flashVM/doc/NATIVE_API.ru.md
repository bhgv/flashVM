# Таблица нативного API v1 / v2 (основа R55)

[Объекты расширений и независимые контексты](NATIVE_EXTENSION_OBJECTS.ru.md).

[Операции точной геометрии CAD](CAD_MODULE.ru.md).

[Модули стека с состоянием](NATIVE_MODULE_STACK.ru.md).

**0.3101 · Экспорт функций.** Когда включена [передача функций](REMOTE_FUNCTIONS.ru.md), в брокере могут оказаться несколько поколений одного имени или методы разных экземпляров модуля. При успешном одиночном или групповом отзыве, закрытии расширения или [выгрузке модуля DisVM](FVM_STYXRPC_MODULE_UNLOAD.ru.md) брокер за один проход снимает соответствующие закрепления. При отказе группы все её цели остаются доступны. Хост может по-прежнему удерживать старую локальную функцию. Вызов и повторный экспорт отозванной функции возвращают [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). Если явно отозвать только адрес в брокере, действующую функцию можно экспортировать снова. Перед выгрузкой верните кучу хосту и сохраняйте сеанс до возврата из вызова.

[English](NATIVE_API.md) · [Нативные callback](EXTENDING_API.ru.md) · [Lua-подобный API](LUA_STYLE_API.ru.md) · [Туториал C89](../examples/extending/native_api/README.ru.md)

## Архитектура

FlashVM уже предоставляет C callback, имена и значения заданной длины,
функции-объекты, конструкторы, аксессоры, корни GC и отдельный Lua-подобный
стек аргументов. [Роадмап R55](AIR_COMPATIBILITY_ROADMAP.ru.md) предусматривает
повторное использование этих интерфейсов для доверенных расширений и вызовов
DisVM, а не их дублирование. Здесь закрывается вопрос согласования адресов:
нативная часть, которую загрузил хост, может получить таблицу вместо
линковки с каждым символом FlashVM.

Фиксированная таблица v1 отдаёт отдельные адреса существующих функций.
Она копируется в память вызывающего. В ней нет VM, скрытого реестра,
жизненного цикла модулей или новой реализации стека. Вызов указателя —
это исходный C API с тем же договором потока-владельца и GC. Регистрация
записывается в указанный контекст; обычный интерпретатор AVM1 и нативный JIT
используют те же записи.

## ABI и время жизни

Вызовите [fvm_native_api_query](FVM_NATIVE_API_QUERY.ru.md) с
[FVM_NATIVE_API_VERSION_1](../include/flashvm/native_api.h#L16), [FVM_ABI_VERSION](../include/flashvm/flashvm.h#L25) и точным
sizeof([FVM_NativeApiV1](../include/flashvm/native_api.h#L26)). При несовпадении версии таблицы или ядра — отказ;
адреса публикуются только при успехе. Разметка v1 фиксирована, несовместимое
или расширенное представление потребует новой версии и формы.
Это не согласование архитектуры или бинарной совместимости ОС:
код уже должен быть загружаемым в адресное пространство хоста с
соответствующими ABI и архитектурой.

Таблица содержит **локальные для процесса** указатели на функции.
Их нельзя передавать удалённой VM, вызывать после выгрузки библиотеки
хоста или использовать как capability доступа. Контекст непрозрачен и
подчиняется прежнему договору потока-владельца. Получение таблицы
не передаёт владение контекстом или разрешение на I/O. Userdata
и захваченные ресурсы callback живут, пока его регистрация или
сохранившееся значение функции может быть вызвано.

## Группы таблицы

| Группа | Повторно используемые интерфейсы |
| --- | --- |
| Значения и объекты | Инициализация примитивов заданной длины, создание объектов, свойства и глобальные значения по полным именам. [value.h](../include/flashvm/value.h). |
| Регистрация и вызов | Rooted-регистрация по длине имени, глобальный вызов, создание и вызов функции-объекта. [function.h](../include/flashvm/function.h), [value.h](../include/flashvm/value.h). |
| Корни GC | Pin/unpin и явные LIFO-области корней. [Договор корней](GC_NATIVE_ROOTS.ru.md) описывает удержание значений при сборке. |
| Lua-подобные callback | Регистрация по длине имени, чтение, проверки, добавление, поля и глобальные операции с существующим [FVM_Stack](../src/capi/stack_c.cpp#L19). [auxlib.h](../include/flashvm/auxlib.h), [stack.h](../include/flashvm/stack.h). |

В [заголовке](../include/flashvm/native_api.h) каждый указатель описан
исходной сигнатурой. Используйте связанные договоры C API, а не
предположения о другом ABI, владении или правилах ошибок.

## Что остаётся открытым

Хост управляет загрузкой модуля и всеми обработчиками вне регистраций v2.
Адаптер ANE/FRE и протокол удалённых контекстов Dis остаются отдельными задачами.
Существующие [живые вызовы StyxRPC](STYX_RPC_LIVE_DIS.ru.md) и
[capability API](../include/flashvm/capability.h) независимы. Удалённая
служба направляет сериализованные сообщения и непрозрачные идентификаторы
с помощью своей стороны-владельца, а не передаёт указатели из таблицы.
Новый формат пакетов не определяется, включая авторский сотовый формат.

[Туториал](../examples/extending/native_api/README.ru.md) показывает
согласование хостом и числовой callback. [Тест](../tests/native_api.c)
проверяет отказ по версиям, неизменность таблицы при ошибке, адреса прежних
функций, владение и корни GC, неверный чужой capture, обе формы callback
и фактические счётчики входов в машинный код. Приёмка платформ зависит
от фактических тестов, а не от объявления.

## Время жизни локального обработчика

[Таблица v2](AIR_RUNTIME.ru.md#native-leases) сохраняет v1 и добавляет отзыв отдельной регистрации.

[Групповой отзыв и тест выгрузки в Linux](AIR_RUNTIME.ru.md#native-group).

[Рабочие потоки и отмена](AIR_RUNTIME.ru.md#native-workers).

[Согласуемая локальная таблица v3](AIR_RUNTIME.ru.md#native-table-v3).

[Локальный загрузчик нативных C-модулей](AIR_RUNTIME.ru.md#native-module-loader).

[Уничтожение владельца нативного модуля](AIR_RUNTIME.ru.md#native-module-owner-teardown).

0.2877: [Вызов явно переданных нативных функций из AVM2](AIR_RUNTIME.ru.md#native-module-avm2).

0.2880: [Нативные lease-callbacks Array и Vector](AIR_RUNTIME.ru.md#native-module-collections).

0.2882: [Доставка событий AVM2 нативным lease-функциям](AIR_RUNTIME.ru.md#native-module-events).

0.2883: [Таймеры AS3 с нативными lease-функциями](AIR_RUNTIME.ru.md#native-module-timers).

0.2885: [Нативные lease-callbacks String.replace](AIR_RUNTIME.ru.md#native-module-replace).

0.2895 — [Одна кнопка AS3 со сменными обработчиками C и DisVM](../examples/embedding/lease_button/README.ru.md). Исходник SWF, настоящая DSO, DisVM, переключение и отзыв функций: урок с кликами и двумя режимами VM.

0.2889 — [Передача функций локальных модулей и DisVM без глобальных имён](AIR_RUNTIME.ru.md#native-private).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ABI_VERSION` | macro / define | [include/flashvm/flashvm.h:25](../include/flashvm/flashvm.h#L25) |
| `fvm_native_api_query` | function | [include/flashvm/native_api.h:86](../include/flashvm/native_api.h#L86) |
| `FVM_NATIVE_API_VERSION_1` | macro / define | [include/flashvm/native_api.h:16](../include/flashvm/native_api.h#L16) |
| `FVM_NativeApiV1` | struct | [include/flashvm/native_api.h:26](../include/flashvm/native_api.h#L26) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Stack` | struct | [src/capi/stack_c.cpp:19](../src/capi/stack_c.cpp#L19) |
<!-- source-links:end -->
