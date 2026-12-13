# Текст AS3, фокус и поиск классов

[English](AVM2_TEXT_REFLECTION.md) · [План завершения SWF 9](SWF9_COMPLETION.ru.md)

`new TextField()` создаёт листовой узел сцены размером 100×100 пикселей.
Добавьте его через `addChild`. FlashVM использует нативные состояние,
раскладку и отрисовку текста, общие с авторскими полями. Для проверки
глифов нужна сборка со шрифтами и зарегистрированный шрифт хоста.
[Реализация текста](../src/avm2/text_field.cpp) ·
[Авторский текст](SWF_AUTHORED_TEXT.ru.md)

| API | Поведение |
| --- | --- |
| Содержимое и индексы | `text`, `htmlText`, `appendText`, `replaceText` и `length` используют общий движок текста. Смещения в скрипте заданы в единицах UTF-16. |
| Стиль и раскладка | `textColor`, флаги и цвета фона и рамки, `wordWrap`, `multiline`, `autoSize`, `textWidth`, `textHeight` и прокрутка используют нативные поля. HTML и выбор шрифта имеют ограничения общего движка. |
| Форматирование | `new TextFormat(...)`, `defaultTextFormat`, `getTextFormat(beginIndex, endIndex)` и `setTextFormat(format, beginIndex, endIndex)` используют управляемые объекты стиля. Если оба индекса опущены, диапазон покрывает весь текст. |
| Ввод | `TextFieldType.INPUT`, `displayAsPassword`, `maxChars`, `restrict` и `selectable` используют существующие средства TextField. Полный API выделения и курсора, таблицы стилей, дополнительные события текста и регистрация шрифтов из AS3 остаются в плане. |

`TextFormatAlign` задаёт `LEFT`, `CENTER`, `RIGHT` и `JUSTIFY` для
`TextFormat.align`. У `FontStyle` доступны `REGULAR`, `BOLD`, `ITALIC` и
`BOLD_ITALIC`, у `FontType` — `DEVICE` и `EMBEDDED`. Строковые константы
доступны только для чтения, в том числе по вычисляемому публичному имени.
`getDefinitionByName` возвращает тот же объект класса, что и статический
импорт. [Привязки констант](../src/avm2/text_field.cpp) ·
[Исходник проверки текста](../tests/fixtures/avm2/demo/TextMovie.as)

Запись прикреплённого интерактивного объекта в `Stage.focus` отправляет
всплывающее событие `FocusEvent.FOCUS_OUT` прежнему получателю и
`FOCUS_IN` новому. `relatedObject` содержит вторую сторону или `null`.
Установка того же объекта сохраняет фокус без повторной доставки.
Смена фокуса из обработчика сохраняется после его возврата.
Автоматический фокус с клавиатуры и мыши остаётся в плане.
[Stage](../src/avm2/stage.cpp) · [События фокуса](../src/avm2/input_events.cpp)

| Функция `flash.utils` | Поведение |
| --- | --- |
| `getDefinitionByName(name)` | Находит видимый публичный класс активного домена по `package.Name` или `package::Name`, возвращая существующую ссылку на класс. При необходимости запускается отложенная инициализация скрипта. Отсутствие определения даёт `ReferenceError` #1065. |
| `getQualifiedClassName(value)` | Возвращает авторское имя по экземпляру или объекту класса. В числе нативных типов `flash.geom::Transform` и расширения `flashvm` Channel, Mutex, Table, Ref, Async, Task и TaskResult. |
| `getQualifiedSuperclassName(value)` | Возвращает имя непосредственного авторского или поддержанного нативного родителя. У корневого класса возвращает `null`. |

Поиск охватывает активный домен фильма и зарегистрированные встроенные классы.
`Math`, `flash.utils::Endian`, `flash.display::GradientType` и
`flash.filters::BitmapFilterQuality` возвращают те же объекты классов,
что и статические ссылки. [Встроенные классы](../src/avm2/loader_values.cpp)
Поля типа `Class`, `is Class` и `as Class` распознают объекты авторских
классов, встроенные классы и классы установленных расширений.
[Реализация типа Class](../src/avm2/types.cpp)

Остаются поиск между доменами, функции и глобальные значения пакета, полный
набор метаданных Player 9 и `describeType`.
[Реализация рефлексии](../src/avm2/reflection.cpp) ·
[Сборка проверок текста и ввода](../tests/fixtures/avm2/README.ru.md)
