# Copyright (c) 2026 bhgv
# EN: IDE completion catalogues for ActionScript and Limbo with parameter help.
# RU: Каталоги автодополнения для ActionScript и Limbo со справкой по параметрам.


# EN: Expose declaration kinds and independent catalogue and call-tip values.
# RU: Предоставлять виды деклараций и независимые записи каталога и подсказок.
Idebuiltins: module
{
    PATH: con "idebuiltins.dis";  # Module resource / Путь к модулю.
    Keyword,                      # Language keyword / Ключевое слово языка.
    TypeName,                     # Builtin type or constructor / Тип или конструктор языка.
    Function,                     # Global function / Глобальная функция.
    ModuleName,                   # Limbo module interface / Интерфейс модуля Limbo.
    ObjectName,                   # ActionScript system object / Системный объект ActionScript.
    Method,                       # Method or module function / Метод или функция модуля.
    Property,                     # Property or constant / Свойство или константа.
    Operator: con iota;           # Language operator / Оператор языка.


    # EN: One overload's call tip with its own parameter record.
    # RU: Подсказка для одной перегрузки с отдельной записью параметра.
    Calltip: adt
    {
        name: string;                           # Qualified name / Полное имя.
        signature: string;                      # Displayed signature / Сигнатура для показа.
        summary: string;                        # Plain-text help / Краткий текст справки.
        active: int;                            # Parameter index or -1 / Номер параметра или -1.
        parameter: ref Idecomplete->Parameter;  # Selected record or nil / Выбранный параметр или nil.
    };


    # EN: Read fresh ActionScript declarations from help/providers. Availability
    # varies with the runtime profile. The read can block. Missing catalogue gives nil.
    # RU: Прочитать свежие декларации ActionScript из help/providers. Доступность
    # зависит от профиля VM. Чтение может блокировать поток. Без каталога вернуть nil.
    actionscript: fn(): array of ref Idecomplete->Item;


    # EN: Read fresh Limbo declarations and selected Sys signatures from
    # help/providers. The read can block. Missing catalogue gives nil.
    # RU: Прочитать свежие декларации Limbo и выбранные сигнатуры Sys из
    # help/providers. Чтение может блокировать поток. Без каталога вернуть nil.
    limbo: fn(): array of ref Idecomplete->Item;


    # EN: Build fresh Projection declarations from Idevalue and its catalogue.
    # Loading may block. Unavailable inputs or malformed templates give nil.
    # RU: Построить свежие декларации Projection по Idevalue и его каталогу.
    # Загрузка может блокировать поток. При недоступных данных или неверном шаблоне вернуть nil.
    projection: fn(): array of ref Idecomplete->Item;


    # EN: Select exact-name overloads from borrowed candidates and return copied
    # tips. Pass a qualified name and a zero-based argument index. Invalid sizes
    # or indices give nil. A variadic parameter covers subsequent arguments.
    # RU: Выбрать перегрузки по полному имени name из candidates и вернуть копии
    # подсказок. argument задаётся с нуля. Неверный размер массива или индекс
    # дают nil. Вариативный параметр охватывает последующие аргументы.
    help: fn(candidates: array of ref Idecomplete->Item, name: string,
             argument: int): array of ref Calltip;
};
