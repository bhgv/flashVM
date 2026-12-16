/* Copyright (c) 2026 bhgv
 * EN: Collect package names and adapt scalar parsing to project FIR.
 * RU: Собирать имена пакетов и адаптировать скалярный разбор к FIR проекта.
 */
#ifndef FIR_SOURCE_PROJECT_H
#define FIR_SOURCE_PROJECT_H
#include "fir_abc_class.h"
#include "lower.h"


/* EN: Select caller-owned staging metadata for the serial parser, or clear it.
 * RU: Выбрать временные метаданные владельца для последовательного парсера либо сбросить их. */
void source_project_use(FirAbcSourceUnit *unit);


/* EN: Tell the grammar whether this source is a linked AS3 unit.
 * RU: Сообщить грамматике, относится ли файл к проектной сборке AS3. */
int source_project_active(void);


/* EN: Tell the scalar return emitter whether it is compiling a package function.
 * RU: Сообщить транслятору return, что компилируется функция пакета. */
int source_project_function(void);


/* EN: Report the result of the active package function or method. A constructor
 * or a script has no result. The wildcard is reported separately from void.
 * RU: Вернуть тип результата функции пакета или метода. У конструктора
 * и скрипта результата нет. Звёздочка отличается от void. */
FirType source_project_result_kind(void);


/* EN: Report the current document's native base, or no base for a script or function.
 * RU: Вернуть нативную базу документа либо отсутствие базы для скрипта и функции. */
FirAbcDisplayBase source_project_document(void);


/* EN: Append a counted scanner token to a checked dotted name with optional separator.
 * RU: Добавить токен сканера к проверяемому имени с возможной точкой. */
void source_project_part(char *name, const char *part, size_t size, SourceMark at);


/* EN: Record a borrowed explicit import at its authored position.
 * RU: Записать заимствованное имя импорта и его координаты. */
void source_project_import(const char *name, SourceMark at);


/* EN: Record one function name after the parsed package prefix, without borrowing it.
 * RU: Записать имя функции после разобранного имени пакета без заимствования. */
void source_project_export(char *name, const char *function, size_t size, SourceMark at);


/* EN: Resolve the declared native base through the authored imports, borrowing name.
 * RU: Разрешить объявленную нативную базу через импорты, заимствуя name. */
void source_project_base(const char *name, int final_class, int dynamic_class, SourceMark at);


/* EN: Retain the checked constructor arity for users of the authored class.
 * RU: Сохранить арность проверенного конструктора для вызовов класса. */
void source_project_constructor_arity(unsigned parameters, unsigned optional);


/* EN: Tell whether a borrowed class member name names its constructor.
 * RU: Проверить, обозначает ли имя члена конструктор класса. */
int source_project_is_constructor(const char *name);


/* EN: Select caller-owned staging for extra document members, or clear it.
 * RU: Выбрать таблицу дополнительных членов документа либо сбросить её. */
void source_class_use(FirAbcClassSource *declarations);


/* EN: Test whether this entry admits independently compiled instance members.
 * RU: Проверить, допускает ли вход отдельные члены экземпляра. */
int source_class_active(void);


/* EN: Begin a separate authored body with borrowed name and authored span.
 * RU: Начать отдельное тело с заимствованным именем и координатами. */
void source_class_begin(const char *name, int constructor, FirAbcVisibility visibility, int static_member, int override_member,
    int final_member, FirAbcAccessor accessor, SourceMark at);


/* EN: Finish the staged body and return the lowerer to its original stream.
 * RU: Закончить тело и вернуть транслятор к исходному потоку. */
void source_class_end(void);


/* EN: Borrow the active method signature while parsing it, or return NULL.
 * RU: Заимствовать сигнатуру разбираемого метода либо вернуть NULL. */
FirAbcClassMember *source_class_method(void);


/* EN: Reserve a class or instance slot and return its borrowed declaration for the initializer.
 * RU: Зарезервировать поле класса или экземпляра и вернуть декларацию для начального значения. */
FirAbcClassMember *source_class_slot(const char *name, FirAbcVisibility visibility, int static_member,
    int constant_member, SourceMark at);


/* EN: Set the slot type and optional literal decoded from the captured token.
 * RU: Записать тип поля и необязательный литерал из захваченного токена. */
void source_abc_slot_default(FirAbcClassMember *slot, const FirAbcType *type, FirAbcDefaultKind kind, int negative);


/* EN: Stage an initializer for the borrowed slot using its declared type.
 * RU: Подготовить инициализатор заимствованного поля с указанным типом. */
void source_class_initializer_begin(FirAbcClassMember *slot, const FirAbcType *type, SourceMark at);


/* EN: Test whether unqualified names can refer to fields of the current instance.
 * RU: Проверить, могут ли имена без квалификации обозначать поля экземпляра. */
int source_class_instance_initializer(void);


/* EN: Return the staged expression's value and restore the class parser's stream.
 * RU: Вернуть значение выражения и восстановить поток разбора класса. */
void source_class_initializer_end(int value, SourceMark at);


/* EN: Record the decoded result type for the active instance method.
 * RU: Сохранить разобранный тип результата текущего метода экземпляра. */
void source_abc_method_result(const FirAbcType *type);


/* EN: Convert a boxed project operand in a numeric context and return its SSA id.
 * RU: Привести общий операнд проекта в числовом контексте и вернуть индекс SSA. */
int source_abc_number_value(int value);


/* EN: Classify an evaluated AS3 value by its actual runtime kind and return a string SSA id.
 * RU: Определить фактический тип вычисленного значения AS3 и вернуть индекс строки SSA. */
int source_abc_typeof(int value);


/* EN: Emit a Boolean SSA test of evaluated left and right operands for in or instanceof.
 * RU: Записать логическую операцию SSA in или instanceof над вычисленными left и right. */
int source_abc_relation(FirOp op, int left, int right);


/* EN: Start a complete header and reset lowering for an owned method stream.
 * Return the old entry stream, which remains owned by the source driver.
 * RU: Записать заголовок и сбросить транслятор для потока метода.
 * Вернуть прежний поток, принадлежащий драйверу исходников. */
FILE *source_abc_body_begin(FILE *body);


/* EN: Finish the active body, then continue processing declarations on entry.
 * RU: Завершить активное тело и продолжить обработку деклараций потока entry. */
void source_abc_body_end(FILE *entry, FirType result);


/* EN: Retarget debug line markers between staged bodies without taking ownership.
 * RU: Переключить поток меток отладки без передачи владения. */
void fir_source_body_marks(FILE *body);


/* EN: Test whether this source request reserves cells for all named Debug locals.
 * RU: Проверить, выделяет ли запрос ячейки для всех именованных переменных Debug. */
int fir_source_debug_locals(void);


/* EN: Admit a formal of type or the final rest Array. Return its one-based incoming register,
 * or zero with a diagnostic at at for an invalid annotation, order or arity.
 * RU: Принять параметр type или завершающий массив rest. Вернуть входной регистр
 * от единицы либо ноль с диагностикой в at при неверном типе, порядке или арности. */
unsigned source_project_parameter(const FirAbcType *type, int rest, SourceMark at);


/* EN: Set the parsed package function's value result type.
 * RU: Сохранить разобранный тип результата функции пакета. */
void source_project_result(const FirAbcType *type);


/* EN: Match a borrowed unqualified name to its explicit import or the current
 * package function. Return parser-owned spelling, or NULL with a diagnostic.
 * RU: Сопоставить короткое имя с явным импортом или текущей функцией пакета.
 * Вернуть принадлежащее парсеру имя либо NULL с диагностикой. */
const char *source_project_target(const char *name, SourceMark at);


/* EN: Bind the interned name to the current AS3 frame's typed formal or rest Array.
 * RU: Связать имя name с типизированным параметром или массивом rest текущего кадра. */
void source_abc_parameter(int name, const FirAbcType *type, int rest);


/* EN: Commit a typed default or check the order of required parameters at at.
 * RU: Сохранить типизированное умолчание или проверить порядок обязательных параметров в at. */
void source_abc_parameter_default(FirType type, const FirAbcDefault *value, SourceMark at);


/* EN: Decode the captured default literal of kind and sign into caller-owned value.
 * RU: Декодировать захваченный литерал с видом kind и знаком в значение вызывающего. */
void source_abc_default_atom(FirAbcDefaultKind kind, int negative, FirAbcDefault *value);


/* EN: Lower the captured built-in member of qualifier to an ABC constant in value.
 * RU: Преобразовать захваченный член встроенного qualifier в константу ABC в value. */
void source_abc_qualified_default(const char *qualifier, FirAbcDefault *value);


/* EN: Append the captured segment of a class-qualified default to the bounded path.
 * RU: Дописать захваченную часть имени класса из умолчания в ограниченный путь. */
void source_abc_default_part(char *path);


/* EN: Fold the numeric operands at source operator at, updating left with the result.
 * RU: Вычислить числовые операнды операции at, записав результат в left. */
void source_abc_default_binary(FirAbcDefault *left, int op, const FirAbcDefault *right, SourceMark at);


/* EN: Resolve an explicit import for name, or return NULL for a short name shadowed by the current declaration.
 * RU: Разрешить явный импорт для name либо вернуть NULL для короткого имени собственного объявления. */
const char *source_project_default_owner(const char *name);


/* EN: Resolve the captured type token for a formal parameter.
 * RU: Разрешить захваченный токен типа формального параметра. */
void source_abc_annotation(const char *name, FirAbcType *type, SourceMark at);


/* EN: Emit a typed AS3 membership test or nullable reference cast for a borrowed SSA operand.
 * RU: Выпустить проверку типа AS3 или мягкое приведение ссылки для заимствованного операнда SSA. */
int source_abc_type_operation(int value, const FirAbcType *type, int test);


/* EN: Find an initialized local with borrowed spelling without interning a new name.
 * RU: Найти инициализированную локальную переменную по имени без регистрации имени. */
int source_abc_local_value_named(const char *spelling);


/* EN: Return the live Ref for a supported mutable local or report a source error at mark.
 * RU: Вернуть живой Ref поддерживаемой изменяемой переменной или сообщить ошибку в mark. */
int source_abc_local_ref(int name, SourceMark mark);


/* EN: Lower an is test or an as cast with the evaluated runtime type operand.
 * RU: Выпустить проверку is или приведение as с вычисленным операндом типа. */
int source_abc_late_type_operation(int value, int type, int test);


/* EN: Resolve and record one named type or constructor dependency.
 * RU: Разрешить и сохранить зависимость ссылочного типа либо конструктора. */
void source_project_class_type(const char *name, FirAbcType *type, SourceMark at, int construct);


/* EN: Resolve an unbound value name to a platform, imported or already referenced class.
 * RU: Разрешить несвязанное имя значения как нативный, импортированный или уже упомянутый класс. */
int source_project_value_class(const char *name, FirAbcType *type, SourceMark at);


/* EN: Recognize true, false, null or undefined in a captured default token.
 * RU: Распознать true, false, null или undefined в захваченном токене умолчания. */
FirAbcDefaultKind source_abc_named_default(void);


/* EN: Retain a parameter default in the active signature, preserving source order.
 * RU: Сохранить умолчание параметра текущей сигнатуры в порядке исходника. */
void source_project_default(const FirAbcDefault *value, SourceMark at);


/* EN: Append one evaluated SSA argument to the fixed parser vector.
 * RU: Добавить вычисленный SSA-аргумент в ограниченный вектор парсера. */
void source_abc_argument(int *values, unsigned *count, int value, SourceMark at);


/* EN: Emit a typed direct call after arguments have evaluated from left to right.
 * RU: Выпустить типизированный прямой вызов после вычисления аргументов слева направо. */
int source_abc_call(int name, const int *arguments, unsigned count, int discard);


/* EN: Return the argument flags of a borrowed native method path, or zero.
 * RU: Вернуть флаги аргументов нативного метода по path либо ноль. */
unsigned source_abc_argument_flags(const char *path);


/* EN: Read an unshadowed imported package function from its parser name index.
 * RU: Прочитать незатенённую импортированную функцию по индексу имени парсера. */
int source_abc_function(int name);


/* EN: Bind the local callable or package function named by the launch prefix.
 * RU: Связать локальное вызываемое значение или функцию пакета по имени запуска. */
int source_abc_launch_entry(int name);


/* EN: Launch the resolved entry with evaluated arguments and discard its Task.
 * RU: Запустить найденную функцию с вычисленными аргументами и отбросить Task. */
void source_abc_launch(int entry, const int *arguments, unsigned count, SourceMark at);


/* EN: Read a bound callback on this, using the declared member spelling.
 * RU: Прочитать связанный метод this по имени члена. */
int source_abc_bound(const char *name);


/* EN: Invoke a value-returning instance method with ordered borrowed SSA operands.
 * RU: Вызвать метод с результатом с заимствованными упорядоченными операндами. */
int source_abc_method(const char *name, const int *arguments, unsigned count);


/* EN: Return whether the interned name can start a class qualifier.
 * RU: Проверить, может ли имя начинать квалификатор класса. */
int source_abc_static_candidate(int name);


/* EN: Initialize path from the lexer-owned identifier, then resolve the class
 * prefix of a dotted path and emit its lexical lookup. Keep only the member in path.
 * RU: Заполнить path именем сканера. Разрешить префикс класса и выпустить
 * лексический поиск. Оставить в path только имя члена. */
void source_abc_path_start(int name, char *path);
int source_abc_static_receiver(char *path, SourceMark at);


/* EN: Stage the read, write or call on an already evaluated class value.
 * RU: Подготовить чтение, запись или вызов на уже вычисленном объекте класса. */
int source_abc_static_read(int receiver, const char *member);
void source_abc_static_write(int receiver, const char *member, int value);
int source_abc_static_call(int receiver, const char *member, const int *arguments, unsigned count, int discard);


/* EN: Resolve one supported builtin constructor before parsing its operands.
 * RU: Разрешить поддерживаемый нативный конструктор до разбора аргументов. */
int source_abc_constructor(const char *name);


/* EN: Emit an intrinsic constructor reference used by XML markup and namespace expressions.
 * RU: Выпустить ссылку на встроенный конструктор, используемый разметкой XML и пространствами имён. */
int source_abc_class_value(const char *name);


/* EN: Emit construction using the captured constructor and evaluated arguments.
 * RU: Выпустить создание объекта с сохранённым конструктором и вычисленными аргументами. */
int source_abc_construct(int constructor, const int *arguments, unsigned count);


/* EN: Prepend an evaluated literal value to the reversed internal list.
 * RU: Добавить вычисленное значение в начало обратного списка литерала. */
int source_abc_literal_item(int list, int value);


/* EN: Record an elided array index and reserve its position in the value list.
 * RU: Учесть пропущенный индекс массива и зарезервировать его позицию в списке. */
int source_abc_array_elision(int list, int *holes, unsigned index);


/* EN: Produce one native literal from evaluated entries and optional elisions.
 * RU: Выпустить нативный литерал из вычисленных записей и возможных пропусков. */
int source_abc_literal_value(int list, int holes, int array);


/* EN: Read a dynamic E4X key from the captured receiver.
 * RU: Прочитать вычисляемый ключ E4X у сохранённого получателя. */
int source_abc_computed_read(int receiver, int key);


/* EN: Read a literal public name from the captured receiver.
 * RU: Прочитать буквальное публичное имя у сохранённого получателя. */
int source_abc_public_read(int receiver, const char *name);


/* EN: Call a public method using the receiver and arguments in evaluation order.
 * RU: Вызвать публичный метод с получателем и аргументами в порядке вычисления. */
int source_abc_public_call(int receiver, const char *name, const int *arguments, unsigned count);


/* EN: Clear namespace declarations and use directives for the next source.
 * RU: Сбросить объявления и use namespace перед следующим исходником. */
void source_abc_reset_namespaces(void);


/* EN: Bind an immutable namespace with its constant URI in the entry script.
 * RU: Связать неизменяемое пространство с постоянным URI во входном скрипте. */
void source_abc_namespace(int name, int uri);


/* EN: Open the declared namespace for subsequent selectors in this entry script.
 * RU: Открыть объявленное пространство для последующих выборок входного скрипта. */
void source_abc_use_namespace(int name);


/* EN: Save a declaration's identifier and the captured quoted URI for this source unit.
 * RU: Сохранить идентификатор объявления и захваченный URI в кавычках для единицы исходника. */
void source_abc_scoped_namespace(const char *name, int in_class);


/* EN: Write a canonical member operand using the class or package namespace named by qualifier.
 * RU: Записать канонический операнд члена по имени пространства класса или пакета. */
void source_abc_qualify_member(char *member, const char *qualifier);


/* EN: Preserve the active literal namespace scope for a later instance lookup.
 * RU: Сохранить активные литеральные пространства для поиска члена при компоновке. */
void source_abc_open_member(char *name);


/* EN: Copy a namespace snapshot into the active class and return its one-based index.
 * RU: Скопировать снимок в текущий класс и вернуть индекс от единицы. */
unsigned source_class_open_set(const FirAbcOpenSet *set, SourceMark at);


/* EN: Open a namespace named by an ensuing package or class selector.
 * RU: Открыть пространство для последующих выборок пакета или класса. */
void source_abc_open_namespace(const char *name, int in_class);


/* EN: Emit the captured qualifier as a local value or a declared Namespace.
 * RU: Выпустить захваченный квалификатор как локальное значение или объявленный Namespace. */
int source_abc_xml_namespace(const char *name);


/* EN: Emit an E4X selector with flags and an optional explicit namespace SSA value.
 * RU: Выпустить выборку E4X с флагами и необязательным SSA пространства. */
int source_abc_xml_select(int receiver, int key, int space, unsigned flags);


/* EN: Stage a property write using its evaluated receiver, key, namespace and value.
 * RU: Подготовить запись свойства по вычисленным получателю, имени, пространству и значению. */
void source_abc_xml_write(int receiver, int key, int space, int value, unsigned flags);


/* EN: Stage deletion through the selected namespace and return its Boolean result as a boxed value.
 * RU: Подготовить удаление через выбранное пространство и вернуть логический результат как общее значение. */
int source_abc_xml_delete(int receiver, int key, int space, unsigned flags);


/* EN: Change the active method's default XML namespace using an evaluated value.
 * RU: Задать пространство XML по умолчанию для метода по вычисленному значению. */
void source_abc_default_xml(int value);


/* EN: Lower one bounded slice of the original XML spelling as a FIR string.
 * RU: Понизить ограниченный отрезок исходного написания XML в строку FIR. */
int source_abc_xml_text(const char *text, size_t size);


/* EN: Join staged XML pieces, or take the right piece if there is no left slice.
 * RU: Соединить части XML или взять правую часть, если левой ещё нет. */
int source_abc_xml_join(int left, int right);


/* EN: Escape an evaluated interpolation for text or attribute position in the literal.
 * RU: Экранировать вычисленную подстановку для содержимого или атрибута литерала. */
int source_abc_xml_escape(int constructor, int value, int attribute);


/* EN: Resolve the captured annotation of a native local and reuse the shared scalar types.
 * RU: Разрешить захваченный тип локальной привязки и переиспользовать общие скалярные типы. */
void source_abc_typed_binding(int name, int value, int constant, const FirAbcType *type);


/* EN: Declare a scalar or an immutable object or string in the native project.
 * RU: Объявить скаляр или неизменяемый объект либо строку в нативном проекте. */
void source_abc_binding(int name, int value, int constant, FirType annotation);


/* EN: Write a captured key and value on a managed receiver.
 * RU: Записать вычисленный ключ и значение у управляемого получателя. */
void source_abc_computed_write(int receiver, int key, int value);


/* EN: Emit a scalar read from a borrowed path relative to the document receiver.
 * RU: Выпустить чтение скаляра по заимствованному пути от объекта документа. */
int source_abc_read(const char *path);


/* EN: Write the evaluated scalar to a borrowed display property path.
 * RU: Записать вычисленный скаляр в свойство по заимствованному пути. */
void source_abc_write(const char *path, int value);


/* EN: Evaluate a method receiver before its operands. Return a Graphics SSA
 * index or -1 for the document receiver. Invalid paths diagnose at the call site.
 * RU: Вычислить получателя до аргументов. Вернуть индекс Graphics либо -1
 * для объекта документа. Неверный путь даёт ошибку на месте вызова. */
int source_abc_receiver(const char *path);


/* EN: Invoke a display method with borrowed, already evaluated arguments.
 * RU: Вызвать метод сцены с заимствованными вычисленными аргументами. */
void source_abc_invoke(const char *path, int receiver, const int *arguments, unsigned count);

/* EN: Stage counted numeric operands for the base constructor.
 * RU: Подготовить список числовых аргументов конструктора базы. */
void source_abc_super(const int *arguments, unsigned count);

/* EN: Mark the current source unit as an interface at its declared name.
 * RU: Обозначить текущий исходник интерфейсом с координатами имени. */
void source_project_interface(SourceMark at);

/* EN: Copy one direct interface name, resolving an import or the current package.
 * RU: Скопировать прямой интерфейс с учётом импорта или текущего пакета. */
void source_project_interface_edge(const char *name, SourceMark at);

/* EN: Record a method declaration with no body at the copied source span.
 * RU: Сохранить декларацию метода без тела с координатами исходника. */
void source_class_interface_method(const char *name, FirAbcAccessor accessor, SourceMark at);

/* EN: Record an abstract parameter name at the checked one-based slot.
 * Return one if this signature requires no executable FIR.
 * RU: Записать имя абстрактного параметра в проверенную позицию от единицы.
 * Вернуть единицу для сигнатуры без исполняемого FIR. */
int source_class_interface_parameter(int name, unsigned slot, SourceMark at);

/* EN: Borrow the active constructor's source table when parsing its body or formals.
 * RU: Заимствовать таблицу активного конструктора во время разбора тела или параметров. */
FirAbcClassSource *source_class_constructor(void);


#endif
