/* Copyright (c) 2026 bhgv
 * EN: Rooted AVM2 script state and method activations for a verified ABC.
 * RU: Укоренённое состояние скрипта AVM2 и активации методов проверенного ABC.
 */
#ifndef FVM_AVM2_ACTIVATION_HPP
#define FVM_AVM2_ACTIVATION_HPP
#include "script.hpp"
#include "class_layout.hpp"
#include "function_members.hpp"
#include "instance.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../gc/common/value_buffer.hpp"

namespace fvm_avm2
{

struct Invocation; /* Shared interpreter and native instruction state. */


/* [GC:] EN: A method's locals and stacks root all live values between calls.
 * RU: Локальные ячейки и стеки метода удерживают значения между вызовами. */
class Activation
{
    friend struct RegisterLoopFrame;             /* Publishes live Int32 locals at a native loop exit. */
    friend class ArrayOrder;                       /* Uses regular AVM2 coercion, calls and property access. */
    friend class GraphicsOperation;                /* Uses AS3 numeric and string coercion. */
    friend class DisplayOperation;                 /* Converts display-list operands before taking a snapshot. */
    friend class TimelineOperation;                /* Coerces frame addresses and rooted callback registrations. */
    friend class EventOperation;                   /* Coerces event arguments and borrows call-depth accounting. */
    friend class TimerOperation;                   /* Coerces delays and borrows callback work. */
    friend class BitmapOperation;                  /* Coerces pixels and geometry before native mutation. */
    friend class DisplayGeometry;                  /* Coerces Points and bounds query targets. */
    friend class TextOperation;                    /* Coerces text, indices and format arguments. */
    friend class FontOperation;                    /* Roots and coerces font operands. */
    friend class XmlOperation;                     /* Uses AVM2 string conversion and the shared work budget. */
    friend class SocketOperation;                  /* Coerces typed host and port with rooted operands. */
    friend class ProxyOperation;                   /* Calls the authored override in its lexical scope. */
    friend class Player9Operation;                 /* Coerces native Player 9 service operands. */
    friend class ServiceOperation;                 /* Runs standard service calls in this rooted frame. */
    friend class LibraryOperation;                 /* Uses lexical scope and coercion for standard library types. */
    friend class QueryOperation;                   /* Uses script coercion and budget for form fields. */
    friend class ReflectionOperation;              /* Resolves a definition within the current call budget. */
    friend class ProjectionOperation;              /* Coerces projection properties in this frame. */
    friend class Matrix3DOperation;                /* Coerces 3D transforms and charges vertex traversal. */
    friend class Vector3DOperation;                /* Coerces typed spatial coordinates and arguments. */
    friend class MatrixOperation;                  /* Coerces typed coefficients and method arguments. */
    friend class DateOperation;                    /* AS3 coercion for Date methods and properties. */
    friend class ObjectPropertyOperation;          /* Object property argument coercion. */
    friend FVM_Result write_amf_stream(Activation &, FVM_Object &, const FVM_Value &, const FVM_Value &);
    friend FVM_Result add_amf_property(Activation &, FVM_Object &, size_t, const FVM_Value *, FVM_Value &);
    friend class VectorOperation;                  /* Coerces and retains typed Vector entries. */
    friend class ByteArrayOperation;               /* Uses regular AVM2 argument and property coercion. */
    friend class RegexOperation;                   /* Uses regular AVM2 coercion and callback invocation. */

    Script &script_;                             /* Shared lexical global and budget. */
    Method &method_;                             /* Verified signature and optional native mapping. */
    const FVM_Value *outer_;                      /* Borrowed rooted enclosing scopes. */
    size_t outer_count_;                         /* Actual enclosing entries for this invocation. */
    size_t available_;                           /* Remaining allocation allowance for callees. */
    unsigned int depth_;                         /* Current bounded native call depth. */
    fvm_detail::string default_xml_uri_;          /* Owned counted default namespace for this activation. */
    FVM_Object *initial_receiver_;               /* Constructor receiver retained by the caller. */
    fvm_detail::vector<FVM_Value> locals_;        /* [GC:] Indexed registers. */
    FVM_GCValueBuffer stack_;                     /* [GC:] Operands with write-time reference publication. */
    fvm_detail::vector<FVM_Value> scopes_;        /* [GC:] Local scope entries. */
    fvm_detail::vector<size_t> with_scopes_;      /* One-based depths of local dynamic entries. */
    FVM_GCReferencePages local_references_;       /* [GC:] Reference projection of active locals_. */
    FVM_GCReferencePages scope_references_;       /* [GC:] Reference projection of active scopes_. */
    FVM_ValueVectorRootScope local_roots_;         /* [GC:] Roots for locals_. */
    FVM_ValueVectorRootScope operand_roots_;       /* [GC:] Roots for stack_. */
    FVM_ValueVectorRootScope scope_roots_;         /* [GC:] Roots for scopes_. */

    struct Enumeration
    {
        const Instruction *site;                 /* Verified loop instruction within the method. */
        size_t length;                           /* Counted key snapshot length, or zero. */
        unsigned int depth;                      /* Number of prototype links already traversed. */
    };

    fvm_detail::vector<Enumeration> enumerations_; /* Each active loop owns a distinct cursor. */
    fvm_detail::vector<FVM_Value> enumeration_roots_; /* [GC:] Receiver and key snapshot per cursor slot. */
    FVM_ValueVectorRootScope enum_roots_;         /* [GC:] Roots for enumeration_roots_. */


    /* [GC:] Snapshot own enumerable keys for receiver and root them at slot.
     * RU: Снять снимок собственных перечислимых ключей receiver и удержать в slot. */
    FVM_Result snapshot_keys(size_t slot, const FVM_Value &receiver);

    /* EN: Retire a cursor slot and release its snapshot and receiver roots.
     * RU: Освободить позицию перечисления, снимок и корень получателя. */
    void retire_enumeration(size_t slot);

    /* [GC:] Step an own or prototype enumeration, updating its receiver and index.
     * RU: Продвинуть перечисление собственных свойств или прототипов и обновить операнды. */
    FVM_Result advance_enumeration(const Instruction &ins, FVM_Value &receiver, size_t &cursor);


    /* EN: Allocate one verified frame. Parameters are populated by invoke.
     * RU: Выделить проверенный кадр. Параметры заполняет invoke. */
    Activation(Script &script, Method &method, const FVM_Value *outer, size_t outer_count,
               size_t available, unsigned int depth);


    /* EN: Run the method through the current execution policy.
     * RU: Исполнить метод согласно текущему режиму исполнения. */
    FVM_Result run(FVM_Value &out, unsigned int argc, const FVM_Value *argv);


    /* [GC:] EN: Convert receiver through public valueOf/toString and write a primitive to out.
     * RU: Преобразовать receiver публичными valueOf/toString и записать скаляр в out. */
    FVM_Result primitive(const FVM_Value &receiver, bool string_first, FVM_Value &out);


    /* [GC:] EN: Invoke receiver's public conversion member, marking found when dispatch starts.
     * RU: Вызвать публичное преобразование receiver и отметить found при начале диспетчеризации. */
    FVM_Result primitive_member(const FVM_Value &receiver, const Instance &target, const FVM_Value &name, FVM_Value &out, bool &found);


    /* [GC:] EN: Convert a rooted operand to type, with klass for authored types.
     * explicit_string converts null and undefined to their spelling.
     * RU: Преобразовать удерживаемый операнд к type, для авторского типа использовать klass.
     * explicit_string преобразует null и undefined в строки. */
    FVM_Result coerce_operand(FVM_Value &operand, Type type, size_t klass, bool explicit_string = false);


    /* [GC:] EN: Handle a scalar class call or construction with rooted args.
     * RU: Выполнить вызов или конструктор скалярного класса с удерживаемыми args. */
    FVM_Result scalar_class_call(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Construct a typed filter through the shared native factory.
     * RU: Создать типизированный фильтр через общий нативный конструктор. */
    FVM_Result construct_filter(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Coerce and set a writable filter property.
     * RU: Преобразовать значение и записать доступное свойство фильтра. */
    FVM_Result write_filter(FVM_Object &filter, GlobalNative id, const FVM_Value &key, FVM_Value value);


    /* [GC:] EN: Call key with rooted args on receiver, preserving an explicit AS3 namespace.
     * Write out on success or return NOT_FOUND before dispatch.
     * RU: Вызвать key с удерживаемыми args на receiver, сохраняя явное пространство AS3.
     * При успехе записать out, при отсутствии метода вернуть NOT_FOUND до вызова. */
    FVM_Result call_core_member(const FVM_Value &receiver, const FVM_Value &key,
                                size_t count, const FVM_Value *args, FVM_Value &out, bool as3 = false);


    /* [GC:] EN: Return a numeric value or its formatted string. Coerce the rooted radix
     * argument and propagate arity, conversion and range errors.
     * RU: Вернуть число или его строку. Привести удерживаемое основание и передать
     * ошибки арности, преобразования и диапазона. */
    FVM_Result call_number_member(const FVM_Value &receiver, const FVM_Value &key,
                                  size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Run a global Number utility using ordinary AVM2 coercion.
     * RU: Выполнить глобальную числовую функцию со штатным приведением AVM2. */
    FVM_Result call_number_utility(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Dispatch a verified global function with borrowed arguments and result storage.
     * RU: Вызвать проверенную глобальную функцию с заимствованными аргументами и местом для результата. */
    FVM_Result call_global_function(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Apply a counted-string URI, escape or XML name operation to the rooted arguments.
     * RU: Выполнить операцию URI, экранирования или проверки имени XML над удерживаемыми аргументами. */
    FVM_Result call_uri_utility(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Coerce the single borrowed argument to a native class reference, or raise a typed error.
     * RU: Привести единственный аргумент к ссылке на нативный класс либо поднять типизированную ошибку. */
    FVM_Result cast_native_reference(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Call Math using AVM2 conversion of its rooted arguments.
     * RU: Вызвать Math с преобразованием удерживаемых аргументов AVM2. */
    FVM_Result call_math(const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Call a String method with a rooted receiver and arguments.
     * RU: Вызвать метод String с удерживаемыми получателем и аргументами. */
    FVM_Result call_string(const FVM_Value &receiver, const FVM_Value &key,
                           size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: AIR 51 affix and collection queries on rooted values.
     * RU: Проверки префикса, суффикса и коллекций AIR 51 на удерживаемых значениях. */
    FVM_Result air51_string(const FVM_Value &receiver, const FVM_Value &key,
                            size_t count, const FVM_Value *args, FVM_Value &out);
    FVM_Result air51_collection(const FVM_Value &receiver, const FVM_Value &key,
                                size_t count, const FVM_Value *args, FVM_Value &out);

    /* [GC:] EN: Run an Array search or callback method on a rooted receiver.
     * RU: Выполнить поиск либо обход Array на удерживаемом получателе. */
    FVM_Result visit_array(const FVM_Value &receiver, const FVM_Value &key,
                           size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Sort rooted receiver using values or public fields and return it, indices, or zero.
     * RU: Отсортировать удерживаемый receiver по значениям либо полям и вернуть его, индексы либо ноль. */
    FVM_Result sort_array(const FVM_Value &receiver, bool fields, size_t count, const FVM_Value *args, FVM_Value &out);


    /* EN: Check a counted public name on a rooted object without invoking its getter.
     * RU: Проверить публичное имя с известной длиной на удерживаемом объекте без вызова геттера. */
    FVM_Result has_public_member(const FVM_Value &receiver, const FVM_Value &name, int &present);


    /* [GC:] EN: Search receiver for args[0], optionally starting at args[1].
     * reverse makes the first probe start at the upper end. Set out to the index or -1.
     * RU: Искать args[0] в receiver. Начальный индекс можно передать в args[1].
     * reverse задаёт обход с конца. В out записать индекс либо -1. */
    FVM_Result search_array(const FVM_Value &receiver, bool reverse, size_t count,
                             const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Read the unsigned length of the rooted Array or array-like receiver.
     * RU: Прочитать беззнаковую длину удерживаемого Array либо массива-подобного получателя. */
    FVM_Result array_scan_length(const FVM_Value &receiver, unsigned long &length);


    /* [GC:] EN: Read index from a rooted Array or read its decimal name from an object.
     * RU: Прочитать index из удерживаемого Array либо поле с десятичным именем из объекта. */
    FVM_Result array_scan_element(const FVM_Value &receiver, unsigned long index, FVM_Value &out);

    /* EN: Assign a native Array element or its length after authored trait lookup.
     * RU: Записать нативный элемент Array или его длину после поиска объявленных свойств. */
    FVM_Result write_array_subclass(const FVM_Value &receiver, const FVM_Value &key,
                                    const FVM_Value &name, const FVM_Value &value, bool sealed);


    /* [GC:] EN: Coerce each fromCharCode argument to a UTF-16 code unit.
     * RU: Привести каждый аргумент fromCharCode к единице UTF-16. */
    FVM_Result string_from_codes(size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Read a scalar property or bind a supported intrinsic to receiver.
     * RU: Прочитать свойство скаляра либо связать встроенный метод с receiver. */
    FVM_Result read_core_property(const FVM_Value &receiver, const FVM_Value &key, FVM_Value &out,
                                  bool as3_namespace = false);


    /* [GC:] EN: Emit a space-separated trace line from count rooted arguments.
     * RU: Вывести строку trace с пробелами между count удерживаемыми аргументами. */
    FVM_Result trace_values(size_t count, const FVM_Value *args);


    /* [GC:] EN: Apply opcode to two rooted operands, converting objects when required.
     * RU: Применить opcode к двум удерживаемым операндам, при необходимости преобразовать объекты. */
    FVM_Result scalar_pair(Opcode opcode, const FVM_Value &left, const FVM_Value &right, FVM_Value &out);


    /* EN: Resolve binding using ins's verified local scope skip. Start the selected lazy script if needed.
     * RU: Разрешить binding с указанным в ins пропуском областей. При необходимости запустить найденный скрипт. */
    FVM_Result lexical_receiver(const Property &binding, const Instruction &ins, FVM_Value &out);


    /* EN: Read binding on a known global, native root or extension receiver.
     * RU: Прочитать binding у глобального объекта, нативного корня или расширения. */
    FVM_Result read_property(const FVM_Value &receiver, const Property &binding, FVM_Value &out, bool super = false);


    /* EN: Resolve a verified member of receiver, the exact class token or its lexical base.
     * RU: Разрешить проверенный член receiver, объекта класса или его лексической базы. */
    FVM_Result lookup_member(size_t klass, const Instance &instance, const FVM_Value &receiver, const Property &binding,
                             MemberAccess access, bool super, const ClassMember *&out);


    /* EN: Check an instance class and return the lexical superclass through base.
     * RU: Проверить класс экземпляра и записать его лексическую базу в base. */
    FVM_Result super_base(size_t instance_class, size_t &base) const;


    /* [GC:] EN: Read a field, invoke a getter or retain receiver in a bound method.
     * RU: Прочитать поле, вызвать геттер или удержать receiver в связанном методе. */
    FVM_Result read_member(const ClassMember &member, const FVM_Value &receiver, FVM_Object *storage, FVM_Value &out);

    FVM_Result call_member(const ClassMember &member, const FVM_Value &receiver, size_t count,
                           const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Write a field or call a setter. init permits a const's first initialization.
     * RU: Записать поле или вызвать сеттер. init разрешает первую инициализацию const. */
    FVM_Result write_member(const ClassMember &member, const FVM_Value &receiver, FVM_Object *storage,
                             const FVM_Value &value, bool init);


    /* EN: Invoke a verified method with rooted arguments in its declaring script.
     * A direct ABC call selects the first method environment of the declaring class.
     * RU: Вызвать проверенный метод в скрипте-владельце с удерживаемыми аргументами.
     * Прямой вызов ABC выбирает первую область метода объявившего класса. */
    FVM_Result call_script(size_t method, const FVM_Value &receiver, size_t count,
                           const FVM_Value *args, FVM_Value &out, bool direct = false);


    /* [GC:] EN: Read function from a typed field and invoke it with receiver and rooted args.
     * RU: Прочитать функцию из типизированного поля и вызвать с receiver и удерживаемыми args. */
    FVM_Result call_value(const FVM_Value &function, const FVM_Value &receiver, size_t count,
                          const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Invoke a public data property or native method with rooted arguments.
     * RU: Вызвать публичное свойство данных или нативный метод с удерживаемыми аргументами. */
    FVM_Result call_data(const FVM_Value &owner, const FVM_Value &receiver, const FVM_Value &name,
                        size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Dispatch a verified static property call with rooted arguments.
     * RU: Выполнить проверенный вызов по статическому имени с удерживаемыми аргументами. */
    FVM_Result call_property(const Instruction &ins, const FVM_Value &receiver, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Resolve and call the supplied public key, retaining the selected function.
     * RU: Разрешить публичный ключ и вызвать его с удержанием найденной функции. */
    FVM_Result call_late_property(const FVM_Value &receiver, const FVM_Value &key,
                                  size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Construct an authored instance or delegate to the existing native constructors.
     * RU: Создать экземпляр авторского класса или вызвать существующий нативный конструктор. */
    FVM_Result construct(const FVM_Value &klass, size_t count, const FVM_Value *args, FVM_Value &out);


  public:

    /* [GC:] EN: Invoke a rooted native closure using its owner's budget and domain.
     * prototype selects a native method family, or NoNative for ordinary core dispatch.
     * RU: Вызвать удерживаемый нативный метод с бюджетом и доменом владельца.
     * prototype выбирает семейство нативных методов, NoNative означает штатный вызов. */
    static FVM_Result invoke_core(Script &script, const FVM_Value &receiver, const FVM_Value &key, GlobalNative prototype,
                                  size_t count, const FVM_Value *args, size_t available, unsigned int depth, FVM_Value &out);

    /* [GC:] EN: Charge one instruction. At poll, service background GC with
     * these locals, operands and scopes rooted. Frame identifies an audited owner scope.
     * RU: Учесть команду. При poll продвинуть фоновую сборку с корнями
     * локальных слотов, операндов и областей. Frame обозначает проверенный кадр. */
    FVM_Result checkpoint(bool poll, const void *frame);


    /* [GC:] EN: Check whether ins can only retain or discard existing frame
     * roots, without publishing an edge or calling an opaque handler.
     * RU: Проверить, может ли ins лишь копировать или удалять корни кадра
     * без публикации ребра кучи или неизвестного вызова. */
    bool preserves_gc_epoch(const Instruction &ins) const;


    /* EN: Apply a verified stack, scope or register operation in ins.
     * RU: Выполнить проверенную операцию ins со стеком, областью или регистром. */
    FVM_Result stack(const Instruction &ins);


    /* EN: Set the next instruction, return a value or propagate an exception in state.
     * RU: Задать следующую инструкцию, вернуть значение или передать исключение через state. */
    FVM_Result control(const Instruction &ins, Invocation &state);


    /* [GC:] EN: Resume a matching catch entry with the thrown value rooted on the stack.
     * RU: Перейти в подходящий обработчик, удерживая значение исключения на стеке. */
    FVM_Result handle_exception(Invocation &state);


    /* EN: Consume the switch selector and select a verified continuation.
     * RU: Снять селектор и выбрать проверенную точку продолжения. */
    FVM_Result select_case(const Instruction &ins, Invocation &state);


    /* EN: Convert the top operand using ins's resolved type.
     * RU: Преобразовать верхний операнд к типу, разрешённому для ins. */
    FVM_Result convert(const Instruction &ins);


    /* EN: Apply the scalar operator in ins to stack operands or an indexed local.
     * RU: Выполнить скалярную операцию ins над стеком или локальной переменной. */
    FVM_Result numeric(const Instruction &ins);


    /* [GC:] EN: Read or write the declaring domain's current bounded byte buffer.
     * RU: Прочитать или записать текущий ограниченный буфер объявляющего домена. */
    FVM_Result memory(const Instruction &ins);


    /* EN: Consume the verified branch operands in ins and set condition and next on state.
     * RU: Снять со стека проверенные операнды перехода ins, записать условие и адрес в state. */
    FVM_Result conditional(const Instruction &ins, Invocation &state);


    /* EN: Read or write a fixed slot on the current script global.
     * RU: Прочитать или записать слот глобального объекта текущего скрипта. */
    FVM_Result fixed_slot(const Instruction &ins);


    /* EN: Resolve a verified lexical or member access.
     * RU: Выполнить проверенный лексический поиск или доступ к члену. */
    FVM_Result property(const Instruction &ins);


    /* [GC:] EN: Build verified data literals while their inputs stay on the operand stack.
     * RU: Построить проверенный литерал данных, удерживая аргументы на стеке. */
    FVM_Result data_literal(const Instruction &ins);


    /* [GC:] Execute a verified enumeration instruction against rooted operands.
     * RU: Выполнить проверенную инструкцию перечисления над удерживаемыми операндами. */
    FVM_Result enumerate(const Instruction &ins);


    /* [GC:] Implement AS3 Array construction with sparse length or copied elements.
     * RU: Создать Array в AS3 с разреженной длиной или копиями элементов. */
    FVM_Result construct_array(size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Construct a native Object or keep its first non-null argument.
     * RU: Создать нативный Object либо сохранить первый непустой аргумент. */
    FVM_Result construct_object(size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Copy count rooted values from args into an exact-length Array in out.
     * RU: Скопировать count удерживаемых значений args в Array точной длины в out. */
    FVM_Result copy_arguments(size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Materialize the arguments local from count actuals and the active function.
     * RU: Создать локальный arguments из count фактических аргументов и активной функции. */
    FVM_Result make_arguments(size_t count, const FVM_Value *args, FVM_Object *active);

    /* [GC:] EN: Write local index and update its reference projection.
     * RU: Записать локальную ячейку index и обновить её отражение. */
    void store_local(size_t index, const FVM_Value &value);


    /* [GC:] EN: Resolve the active callee or reconstruct it from this verified frame.
     * RU: Получить активный callee либо восстановить его из проверенного кадра. */
    FVM_Result active_function(FVM_Object *active, FVM_Value &out);


#include "activation_scope.inc"

    /* [GC:] EN: Invoke function's native call/apply member with count rooted args.
     * RU: Вызвать встроенное свойство call/apply объекта function с count удерживаемыми args. */
    FVM_Result call_function_member(const FVM_Value &function, FunctionMember member, size_t count,
                                    const FVM_Value *args, FVM_Value &out);


    /* EN: Borrow the activation's current namespace for XML selection.
     * RU: Заимствовать текущее пространство кадра для выбора XML. */
    FVM_Value default_xml_uri() const;


    /* [GC:] EN: Execute dxns, dxnslate or pushnamespace, consuming checked operands.
     * RU: Выполнить dxns, dxnslate или pushnamespace с проверенными операндами. */
    FVM_Result xml_namespace_instruction(const Instruction &ins);


#include "activation_property.inc"

    /* EN: Consume the key and object of the in operator, pushing membership on success.
     * RU: Снять ключ и объект оператора in, при успехе положить признак наличия. */
    FVM_Result contains_property();


    /* EN: Call or construct using the already verified call operands.
     * RU: Вызвать метод или конструктор по проверенным операндам. */
    FVM_Result call(const Instruction &ins);


    /* [GC:] EN: Push a new scope with this method's fixed activation layout.
     * RU: Поместить на стек новую область с фиксированными слотами этого метода. */
    FVM_Result new_activation();


    /* [GC:] EN: Push a new scope with the verified catch entry's layout.
     * RU: Поместить на стек новую область с раскладкой проверенного обработчика. */
    FVM_Result new_catch(size_t handler);


    /* [GC:] EN: Push a closure over the current scopes for verified newfunction ins.
     * RU: Поместить на стек замыкание областей для проверенной инструкции newfunction ins. */
    FVM_Result new_function(const Instruction &ins);


    /* EN: Create the declared class or initialize the native base on the receiver.
     * RU: Создать объявленный класс или инициализировать нативную базу получателя. */
    FVM_Result class_operation(const Instruction &ins);


    /* [GC:] EN: Invoke a verified method with a rooted receiver and supplied args.
     * Charge the frame to available and share the script's execution budget.
     * outer borrows enclosing scopes. active borrows the rooted Function when one was called.
     * RU: Вызвать проверенный метод с укоренённым получателем и аргументами.
     * Списать размер кадра из available и использовать общий бюджет скрипта.
     * outer заимствует внешние области. active заимствует удерживаемый объект Function. */
    static FVM_Result invoke(Script &script, size_t index, const FVM_Value &receiver, size_t count,
                             const FVM_Value *args, size_t available, unsigned int depth, FVM_Value &out,
                             const FVM_Value *outer = 0, FVM_Object *active = 0);
};
}
#endif
