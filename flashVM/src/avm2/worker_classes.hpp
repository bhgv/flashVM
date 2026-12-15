/* Copyright (c) 2026 bhgv
 * [GC:] EN: Describe worker class scopes and static slots without references into the owner heap.
 * RU: Описывать области классов и статические слоты потока без указателей в кучу владельца.
 */
#ifndef FVM_AVM2_WORKER_CLASSES_HPP
#define FVM_AVM2_WORKER_CLASSES_HPP
#include "initializer.hpp"
#include "worker_input.hpp"

namespace fvm_avm2
{


/* EN: Select the heap-independent identity of a saved scope.
 * RU: Выбрать независимый от кучи идентификатор сохранённой области. */
enum WorkerScopeKind
{
    GlobalScope,   /* Ready script entry. */
    ClassScope,    /* Authored class in the same ABC domain. */
    BuiltinScope,  /* Native class identifier. */
    CapturedScope, /* Activation with serializable fields. */
    RepeatedScope, /* An earlier scope in this closure. */
    WithScope      /* One serialized dynamic receiver. */
};


/* EN: One scope reference and the number of serialized activation fields it owns.
 * RU: Ссылка на область и число её сериализованных полей активации. */
struct WorkerScope
{
    WorkerScopeKind kind; /* Interpretation of index. */
    size_t index;         /* Script, class, native id, method or prior scope index. */
    size_t fields;        /* Nonzero for saved activation fields only. */
};


/* EN: Describe a direct authored or built-in class value in movie by its local ID.
 * The borrowed value stays in the source heap. Return false for all other values.
 * RU: Описать прямое значение авторского или встроенного класса movie по его ID.
 * Заимствованное значение остаётся в исходной куче. Для остальных значений вернуть false. */
bool describe_worker_class(const FVM_AVM2Movie &movie, const FVM_Value &value, WorkerScope &out);


/* EN: Resolve an initialized script or class scope while charging the caller's work.
 * RU: Разрешить готовую область скрипта или класса с учётом бюджета вызывающего. */
FVM_Result describe_worker_scope(const FVM_AVM2Movie &movie, const FVM_Value &value,
                                 FVM_ExecutionWorkScope &work, WorkerScope &out);


/* [GC:] EN: Resolve the receiving heap's equivalent of a described direct scope.
 * RU: Разрешить аналог описанной прямой области в принимающей куче. */
FVM_Result restore_worker_scope(class Script &script, const WorkerScope &scope, FVM_Value &out);


/* [GC:] EN: Resolve a detached class result in movie with the owner's budget.
 * Initialize its script if needed, then publish the exact local class token.
 * RU: Разрешить отделённый класс результата в movie с бюджетом владельца.
 * При необходимости запустить скрипт класса и вернуть его локальный объект. */
FVM_Result read_worker_result_class(FVM_AVM2Movie &movie, const WorkerScope &scope,
                                    FVM_ExecutionWorkScope &work, FVM_Value &out);


/* EN: Own native class metadata and indices into the worker's separate argument packet.
 * RU: Владеть метаданными классов и индексами в отдельном пакете аргументов потока. */
class WorkerClasses
{
    enum Storage
    {
        PacketSlot,  /* Captured value at a packet index. */
        ClassSlot,   /* Alias of another class reconstructed in the worker. */
        BuiltinSlot, /* Built-in class alias by native identifier. */
        OmittedSlot  /* Owner-local value with no transferable representation. */
    };

    struct Field
    {
        size_t ordinal; /* Slot relative to the owning class layout. */
        Storage kind;   /* Interpretation of the source index. */
        size_t source;  /* Packet offset, authored class index or built-in identifier. */
    };

    struct Image
    {
        size_t index;        /* Verified class index. */
        size_t first_scope;  /* Offset in scopes_. */
        size_t scope_count;  /* Includes the class value at the end. */
        size_t first_field;  /* Offset in fields_. */
        size_t field_count;  /* Number of entered slots represented in fields_. */
    };

    fvm_detail::vector<Image> classes_;      /* Ready classes in the source domain. */
    fvm_detail::vector<WorkerScope> scopes_; /* Direct identities in each class's scope. */
    fvm_detail::vector<Field> fields_;       /* Entered fields only, preserving const initialization. */

  public:


    /* [GC:] EN: Describe ready classes in movie and append supported rooted values to packet.
     * RU: Описать готовые классы movie и добавить допустимые удерживаемые значения в packet. */
    FVM_Result capture(const FVM_AVM2Movie &movie, fvm_detail::vector<FVM_Value> &packet,
                       WorkerSlots &slots, FVM_ExecutionWorkScope &work);


    /* [GC:] EN: Allocate all class identities within limit before restoring references to them.
     * RU: Выделить идентификаторы всех классов в пределах limit до восстановления ссылок. */
    FVM_Result allocate(FVM_AVM2Movie &movie, size_t limit) const;


    /* [GC:] EN: Restore class scopes and entered slots after script globals have been allocated.
     * movie owns both receiving objects and the accounting limit. packet stays rooted.
     * RU: Восстановить области и записанные поля классов после подготовки глобалов.
     * movie владеет объектами и учитывает limit. packet удерживается вызывающим. */
    FVM_Result restore(FVM_AVM2Movie &movie, FVM_Object *root, FVM_Object *packet, size_t limit,
                       FVM_ExecutionWorkScope &work) const;
};
}
#endif
