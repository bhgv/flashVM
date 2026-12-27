# Описания Shader SWF 10

[English](AVM2_SWF10_SHADER_DATA.md) · [Типизированный C API PBJ](PBJ_INFO.ru.md) · [Туториал](../examples/actionscript/swf10_shader_data/README.ru.md)

## Доступные классы и поля

| Класс (flash.display) | Допущенные операции |
| --- | --- |
| Shader | Конструктор с необязательным ByteArray; чтение/запись data; запись byteCode; чтение/запись precisionHint, по умолчанию full. |
| ShaderData | Конструктор из ByteArray; динамические имя программы, метаданные, входные параметры и текстуры. |
| ShaderParameter | index и type (только чтение), value (Array или null), динамические name и метаданные. |
| ShaderInput | index и channels (только чтение), width/height (int), input (Object или null), динамическое name. |
| ShaderParameterType | FLOAT, FLOAT2–4, INT, INT2–4, BOOL, BOOL2–4, MATRIX2X2, MATRIX3X3, MATRIX4X4. |
| ShaderPrecision | FULL и FAST (выбор хранится, пока не применяется в рендерере). |

Классы допущены начиная со SWF 10, но не в SWF 9. Нативная регистрация
и доступ к полям используют существующий диспетчер классов и исполнения AVM2;
без отдельной реализации для JIT и без подставленных определений на AS.

## Нативный путь и владение

Конструктор открывает тот же [неизменяемый каталог записей PBJ](PBJ_RECORDS.ru.md),
что и C API. Типы и метаданные читаются через
[fvm_pbj_parameter_info](FVM_PBJ_PARAMETER_INFO.ru.md) и
[fvm_pbj_metadata_info](FVM_PBJ_METADATA_INFO.ru.md). Конечные числа
преобразуются через [fvm_pbj_binary32_number](FVM_PBJ_BINARY32_NUMBER.ru.md).
Исходный ByteArray читается с начала видимых байтов без изменения позиции
и порядка байтов. Управляемый объект данных хранит частную независимую
копию. При ошибке он не публикуется.

Глобальный скаляр int становится числом, строковые метаданные — строкой
с длиной, прочие числа — Array. Параметры-регистры и текстуры имеют
отдельные индексы с нуля (не индексы регистра/текстуры формата).
Выходы и _OutCoord не видны среди публичных полей. defaultValue становится
начальным массивом value регистра. Объект параметра и значения
динамических/фиксированных полей — обычные управляемые связи графа.
При ошибке декодирования или материализации Shader.byteCode старые
данные остаются на месте.

## Проверка

[Исходник фильма](../examples/actionscript/swf10_shader_data/ShaderDataMovie.as)
формирует PBJ через запись в ByteArray, проверяет идентичность,
метаданные, динамические и неизменяемые поля, присваивание и
транзакционную замену. [Второй фильм](../tests/fixtures/avm2/swf10_shader_gc/ShaderGCMovie.as)
удерживает граф через явные сборки мусора в обработчике кадров.
CI компилирует оптимизированный и неоптимизированный ABC и
упаковывает каждый в настоящий SWF: трассы интерпретатора и
нативного JIT должны совпасть без fallback в интерпретатор.
Допуск классов отдельно проверяется для SWF 9.

## Границы

Этот слой — доступ к описаниям. См. [синхронный адаптер ShaderJob](AVM2_SWF10_SHADER_JOB.ru.md); сам слой не исполняет ShaderFilter,
BitmapData, заливки Graphics или какой-либо рендерер. Не заявляются
точность рендеринга, неконечные метаданные
на AS, метаданные владельца-текстуры и полная историческая совместимость
рефлексии/прототипов. C-просмотр сохраняет сырые неконечные биты.
См. [роадмап](SWF13_3D_ROADMAP.ru.md) и [журнал границ](SWF_HOST_LIMITS.ru.md).
Для проверки и снимков входов при исполнении см. [ShaderJob](AVM2_SWF10_SHADER_JOB.ru.md#входы-текстур).

Общий [декодер с диагностикой](FVM_PBJ_OPEN_DIAGNOSTIC.ru.md) выдаёт EOFError #2030 при нехватке байтов записи, ArgumentError #2004 при пустом или ином отклонённом входе. Полный неподдерживаемый NOP не принимается.

Корректный структурно поток без объявления выхода отвергается здесь с ArgumentError #2004, не декодером записей. Лишь квалификатор 2 — выход, прочие байты — входные параметры. Все объявления выхода скрыты. [Запрос последнего выхода](FVM_PBJ_LAST_OUTPUT.ru.md) и [пример](../examples/actionscript/swf10_shader_declarations/README.ru.md).

[Проверка банков IF/SELECT](FVM_PBJ_VALIDATE_CONTROL_BANKS.ru.md) отвергает вещественные условия и смешанные банки выбора/результата SELECT до публикации с ArgumentError #2004. Это не полная проверка плана. [Туториал](../examples/actionscript/swf10_shader_control/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_binary32_number` | function | [include/flashvm/pbj_info.h:160](../include/flashvm/pbj_info.h#L160) |
| `fvm_pbj_metadata_info` | function | [include/flashvm/pbj_info.h:142](../include/flashvm/pbj_info.h#L142) |
| `fvm_pbj_parameter_info` | function | [include/flashvm/pbj_info.h:119](../include/flashvm/pbj_info.h#L119) |
<!-- source-links:end -->
