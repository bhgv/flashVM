# Файловые каналы и метатаблицы значений — версия 0.4, ABI 2

Для файлов дерева Styx используется [общее пространство монтирований](STYX_RPC_FILESYSTEM.ru.md).

Маске `<"file", путь, режим>` соответствует `channel.create("file", path[, mode])` в подключаемом API ActionScript. В C89 используется `fvm_channel_open_file(path, mode, &channel)`. Путь — непустая строка UTF-8. Режим задаётся точно как `r`, `w` или `rw`; пропуск/NULL означает `rw`. Пустой или неизвестный режим и неверные типы аргументов отвергаются.

| Режим | Чтение | Запись | Открытие |
| --- | --- | --- | --- |
| `r` | Да | Ошибка | Существующий файл без изменений |
| `w` | Ошибка | Да | Создание или очистка |
| `rw` | Да | Да | Сохранение или создание; дописывание |

Позиции чтения и записи независимы. Чтение начинается с нулевого байта. После успешной отправки данные сбрасываются через stdio. Один общий удерживаемый дескриптор защищён мьютексом канала; разные дескрипторы и процессы этим мьютексом не синхронизируются. Для нескольких отправителей используйте общий дескриптор. Адаптер использует stdio и позиции `long`: файлы за пределами `LONG_MAX` на платформах с 32-битным `long` не заявлены. Сброс stdio не гарантирует атомарность при аварии или сохранность уровня fsync.

`send()` и `recv()` передают типизированные сериализованные записи. На конце файла неблокирующее чтение возвращает [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) (`recv(channel.NOWAIT)` — undefined), блокирующее — [`FVM_ERROR`](../include/flashvm/flashvm.h#L45). Оно не ждёт бесконечно дописывания другим процессом. Нарушение режима и операции после закрытия возвращают ошибку. `available` проверяет наличие оставшихся байтов, но не корректность следующей записи. Ёмкость очереди и количество сообщений для файла не поддерживаются.

Для обычных файлов есть [`fvm_channel_file_read`](../include/flashvm/channel.h#L73) и [`fvm_channel_file_write`](../include/flashvm/channel.h#L77), работающие с необработанными байтами, включая NUL. Они используют те же позиции. Не смешивайте байты и сообщения, если байты не представляют целые записи формата. В мосте ActionScript пока доступны типизированные сообщения.

## Формат сохранения графа

[`fvm_value_serialize`](../include/flashvm/serialization.h#L20) выделяет буфер; его надо ровно один раз освободить через [`fvm_serialized_free`](../include/flashvm/serialization.h#L30). [`fvm_value_deserialize`](../include/flashvm/serialization.h#L25) восстанавливает значение в контексте получателя. Каналы графов в памяти и файловые каналы используют один формат. Снимок не содержит указателей исходной VM и остаётся доступен после её уничтожения.

Формат 1: заголовок 16 байтов (`FVMG`, три нулевых байта, версия 1, 32-битная длина тела и CRC32 тела в big-endian). Числа записываются как IEEE-754 binary64 в big-endian. Объекты ссылаются на номера узлов графа. Это собственный формат FlashVM, не SWF, AMF или формат Lua. Несовместимое представление double отвергается. CRC обнаруживает случайное повреждение и не является аутентификацией.

Сохраняются именованные и индексированные свойства, прототипы, метатаблицы, циклы, общие ссылки, нативные методы/аксессоры и захваты зарегистрированных метаметодов. Метаданные примитивов также передаются. Получатель получает независимую копию; исходные объекты остаются у отправителя. Циклы прототипов недопустимы. Ограничения: 4096 объектов, 65536 записей свойств/методов и 64 МиБ на запись. Индексы имеют 32 бита без знака. Суммарный объём строк, текста и шрифтов проверяется до копирования снимка. Некорректные длины, типы, ссылки, повторяющиеся ключи, описания callbacks, CRC и обрезанные записи отвергаются. Неудачное восстановление откатывает объекты, строки, счётчик выделений и шрифты без вызова пользовательских финализаторов.

| Нативный объект | Поддержка сейчас |
| --- | --- |
| Обычные объекты/таблицы | Свойства, индексы, прототипы, метатаблицы |
| Обёртка Boolean и метаданные класса | Внутреннее Boolean, методы прототипа, граф класса |
| Math | Свойства, методы и состояние генератора исходного контекста; восстановление меняет генератор контекста получателя |
| TextFormat и метаданные текстовых классов | Свойства и методы; самостоятельному TextFormat для измерения нужен зарегистрированный соответствующий/стандартный шрифт получателя |
| Созданный хостом TextField | Текст, текущий/будущий стиль, размеры, переносы/многострочность, методы/аксессоры, байты используемых шрифтов и индексы faces; кэши пересчитываются |
| Живые потоки/каналы, произвольный userdata, стековые callable | Отвергаются до появления соответствующих кодеков |
| Пространства расширений gc/thread/channel/metatable | Кодека пространства пока нет; отвергаются |
| MovieClip и другие ещё не реализованные классы Flash | Реализации/кодека пока нет |

Перед восстановлением TextField вызовите [`fvm_standard_text_install`](../include/flashvm/standard_text.h#L23) в получателе. Встроенные в запись шрифты регистрируются транзакционно. Если имя уже существует, байты и индекс должны полностью совпадать; конфликт отвергает восстановление. Текущий и будущий шрифты записываются отдельно без дедупликации. Индексы faces в формате — знаковые 32-битные. Ограничения реализованного подмножества TextField остаются в силе.

После восстановления доступны методы `TextField.getScalarCount()` и `TextField.setSelectionPreview()` с идентификаторами [`FVM_TEXT_CALLBACK_SCALAR_COUNT`](../src/standard/text_constants.h#L57) и [`FVM_TEXT_CALLBACK_SELECTION_PREVIEW`](../src/standard/text_constants.h#L58). При восстановлении поля выделение скрыто. Чтобы показать его, вызовите `setSelectionPreview()`.

Пользовательский нативный callback должен иметь одинаковое устойчивое имя в обоих контекстах, зарегистрированное через [`fvm_serialization_register_callback`](../include/flashvm/serialization.h#L38). Адрес кода не записывается. Userdata может быть NULL либо в точности указателем на отслеживаемый корень callback; корень копируется и привязка восстанавливается. Произвольная нативная память и callbacks входа в сборщик отвергаются. Встроенные callbacks и селекторы TextField имеют зарезервированные внутренние ID, которые нельзя заменить регистрацией. Отсутствие пользовательского callback вызывает ошибку восстановления. Именованные определения AVM1-функций и исполняемый байткод этим механизмом не переносятся.

Примитивное C-чтение возвращает [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48), не снимая граф объекта/метаданных: затем можно использовать чтение с контекстом. Повреждённое или обрезанное обрамление файла не сдвигает позицию. Контекстное чтение снимает полностью обрамлённую запись даже при ошибке её CRC/кодека, как снимается неудачно восстановленный пакет очереди. Ошибка частичной записи блокирует дальнейшие операции с этим дескриптором; хвост файла может потребовать восстановления извне.

## Метатаблицы всех существующих типов значений

[`fvm_value_set_metatable`](../include/flashvm/metamethod.h#L44) / [`fvm_value_get_metatable`](../include/flashvm/metamethod.h#L48) работают с undefined, null, Boolean, числами, строками и объектами. У примитива метатаблица принадлежит значению и сохраняется при присваивании/копировании. Замена через [`fvm_value_number`](../include/flashvm/value.h#L50), [`fvm_value_string`](../include/flashvm/value.h#L58) и другие инициализаторы очищает её. У объекта она принадлежит общей идентичности, включая поддержанные встроенные объекты. Метатаблица должна принадлежать тому же контексту; NULL снимает привязку.

В ActionScript: `value = metatable.attach(value, table)` и `metatable.get(value)`. Второй аргумент null/undefined снимает привязку. Пространство устанавливается через [`fvm_extensions_install`](../include/flashvm/extensions.h#L19). GC отслеживает метаданные через глобальные переменные, свойства/индексы, стеки/регистры/локальные переменные AVM1, нативные корни и явные C root scopes. Локальная переменная C автоматически корнем не становится: используйте root scope, глобальную ссылку или закреплённый объект.

[`fvm_value_meta_invoke`](../include/flashvm/metamethod.h#L54) вызывает зарегистрированный нативный метаметод с аргументами `[значение-владелец, определяющая метатаблица, аргументы операции...]`. Receiver равен NULL для примитива и объекту для объекта. Отсутствующий метод даёт [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). Поиск цепочки ограничен; результат callback проверяется на принадлежность контексту.

Допустимые имена: `__index`, `__newindex`, `__iterate`, `__gc`, `__call`, `__add`, `__sub`, `__mul`, `__div`, `__mod`, `__pow`, `__unm`, `__eq`, `__lt`, `__le`, `__concat`, `__tostring`. Обобщённый доступ к свойствам и AVM1 GetMember/SetMember вызывают `__index`/`__newindex` примитивов. AVM1 Add/Subtract/Multiply/Divide и Equals/Less сначала ищут обработчик слева, затем справа; аргументы операции сохраняют исходный порядок. Остальные обработчики доступны через явный вызов, но ещё не подключены ко всем опкодам и преобразованиям. Существующие API индексации, итерации, вызова и финализации объектов сохраняются. `__gc` относится к объектам со стабильной идентичностью, а не к отдельным копиям скаляров.

ABI 2 добавляет `FVM_Value.metatable`: пересоберите нативные клиенты и инициализируйте значения штатными helpers перед заполнением полей. Примитивные C API каналов/worker не могут удерживать указатели контекста и отвергают такие метаданные. Используйте контекстные каналы графов. Передача графов через нативный аргумент/результат worker ещё не реализована.

Исполняемый пример C89: `examples/embedding/file_channels/main.c`. Пример API ActionScript: `examples/actionscript/file_channels.as`. Файл `.as` — документация; тесты исполняют байткод AVM1 и C-вызовы моста. Буквальная маска `<...>`, стрелки и прочий расширенный синтаксис требуют соответствующего компилятора.

Тесты: `tests/file_channels.c`, `tests/value_metatables.c`, `tests/serialization_validation.c`, `tests/serialization_textfield.c` и существующие наборы для графов, GC, прототипов и потоков. Фактические результаты: `FILE_CHANNELS_CHECKPOINT.ru.md`. Этот этап не подтверждает готовность всех Flash-классов, произвольных замыканий или исполнение на всех платформах.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_channel_file_read` | function | [include/flashvm/channel.h:73](../include/flashvm/channel.h#L73) |
| `fvm_channel_file_write` | function | [include/flashvm/channel.h:77](../include/flashvm/channel.h#L77) |
| `fvm_channel_open_file` | function | [include/flashvm/channel.h:63](../include/flashvm/channel.h#L63) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_extensions_install` | function | [include/flashvm/extensions.h:19](../include/flashvm/extensions.h#L19) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `fvm_serialization_register_callback` | function | [include/flashvm/serialization.h:38](../include/flashvm/serialization.h#L38) |
| `fvm_serialized_free` | function | [include/flashvm/serialization.h:30](../include/flashvm/serialization.h#L30) |
| `fvm_standard_text_install` | function | [include/flashvm/standard_text.h:23](../include/flashvm/standard_text.h#L23) |
| `FVM_TEXT_CALLBACK_SCALAR_COUNT` | macro / define | [src/standard/text_constants.h:57](../src/standard/text_constants.h#L57) |
| `FVM_TEXT_CALLBACK_SELECTION_PREVIEW` | macro / define | [src/standard/text_constants.h:58](../src/standard/text_constants.h#L58) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
| `fvm_value_deserialize` | function | [include/flashvm/serialization.h:25](../include/flashvm/serialization.h#L25) |
| `fvm_value_get_metatable` | function | [include/flashvm/metamethod.h:48](../include/flashvm/metamethod.h#L48) |
| `fvm_value_meta_invoke` | function | [include/flashvm/metamethod.h:54](../include/flashvm/metamethod.h#L54) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../include/flashvm/value.h#L50) |
| `fvm_value_serialize` | function | [include/flashvm/serialization.h:20](../include/flashvm/serialization.h#L20) |
| `fvm_value_set_metatable` | function | [include/flashvm/metamethod.h:44](../include/flashvm/metamethod.h#L44) |
| `fvm_value_string` | function | [include/flashvm/value.h:58](../include/flashvm/value.h#L58) |
<!-- source-links:end -->
