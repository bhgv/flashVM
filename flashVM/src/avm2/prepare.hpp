/* Copyright (c) 2026 bhgv
 * EN: Worklist and validated tables for one ABC block during playback preparation.
 * RU: Очередь и проверенные таблицы блока ABC при подготовке к воспроизведению.
 */
#ifndef FVM_AVM2_PREPARE_HPP
#define FVM_AVM2_PREPARE_HPP
#include "initializer.hpp"
#include "constants.hpp"
#include "../details/hash_table.hpp"
#include "../details/string.hpp"

namespace fvm_avm2
{


/* EN: Keep one script's numeric slots and sparse instruction links.
 * RU: Хранить числовые слоты скрипта и разрешённые ссылки инструкций. */
struct ScriptLink
{
    fvm_detail::map<unsigned long, size_t> slot_ids;  /* Authored slot ID to script-relative ordinal. */
    fvm_detail::map<unsigned long, size_t> names;     /* Used multiname indices to linked properties. */
    size_t entry;                                    /* Script's stable movie entry number. */
};


/* EN: Borrow one ABC's records until its callable methods are verified.
 * RU: Хранить записи одного ABC до проверки вызываемых методов. */
struct Block
{
    FVM_AVM2BlockSource source;                    /* Layout borrowing the movie's ABC copy. */
    Constants constants;                          /* Decoded scalar and identifier pools. */
    fvm_detail::vector<FVM_ABCBody> bodies;        /* Method bodies indexed by method_info. */
    fvm_detail::vector<FVM_ABCMethod> signatures;   /* Method signatures in ABC order. */
    fvm_detail::vector<ScriptLink> scripts;         /* Per-script declarations and linked properties. */
    fvm_detail::map<TraitKey, Property> traits;      /* QName declarations in the local ABC pool. */
    size_t base;                                   /* First slot in the movie's method table. */
    size_t first_entry;                            /* First script entry owned by this block. */
    size_t first_class;                            /* First class index in the domain. */
    fvm_detail::vector<unsigned long> class_names; /* ABC name pool indices of paired class records. */
    fvm_detail::vector<FVM_ABCClass> class_records; /* Class-side metadata by relative class index. */
    fvm_detail::vector<FVM_ABCInstance> instances;  /* Paired instance headers until all class names are declared. */


    /* EN: Start a declaration scope at the given movie table offsets.
     * RU: Создать область объявлений по указанным смещениям таблиц фильма. */
    Block(const FVM_AVM2BlockSource &abc, size_t base_index, size_t entry_index, size_t class_index)
        : source(abc), bodies(abc.layout.method_count), signatures(abc.layout.method_count),
          scripts(abc.layout.script_count), base(base_index), first_entry(entry_index), first_class(class_index)
    {
    }
};


/* EN: Own declaration tables and the verification worklist for one movie.
 * RU: Владеть объявлениями и очередью проверки одного фильма. */
struct Linker
{
    FVM_AVM2Movie &movie;                              /* Unpublished plan. */
    FVM_Object *scope;                                 /* Borrowed application scope for external bases. */
    fvm_detail::vector<Block *> blocks;                /* Owned ABC parsing state in tag order. */
    fvm_detail::map<TraitKey, size_t> packages;         /* Namespace kind and URI to stable identity. */
    fvm_detail::map<TraitKey, Property> exports;       /* Package-visible declarations in this domain. */
    fvm_detail::vector<size_t> pending;                /* Absolute method indices to verify. */
    fvm_detail::vector<unsigned char> queued;           /* Whether each method has entered the worklist. */
    size_t limit;                                      /* Memory available for the plan after linker storage. */
    size_t lookup_budget;                              /* Remaining work for counted namespace lookup. */
    size_t next_namespace;                             /* Next available movie-local namespace identity. */
    fvm_detail::map<fvm_detail::string, size_t> class_names; /* Public dotted class name to domain index. */


    /* EN: Prepare a linker for the unpublished domain with a shared allocation allowance.
     * RU: Подготовить связывание неопубликованного домена с общим лимитом памяти. */
    Linker(FVM_AVM2Movie &plan, size_t allowance, FVM_Object *scope);


    /* EN: Release temporary tables on all paths. RU: Освободить временные таблицы. */
    ~Linker();


    /* EN: Charge temporary bytes after reserving the retained plan.
     * RU: Учесть временные байты после вычета сохранённого плана. */
    bool charge(size_t bytes);


    /* EN: Enqueue an absolute method, using entry if the method has no declared owner.
     * RU: Поставить абсолютный метод в очередь, используя entry при отсутствии владельца. */
    void enqueue(size_t method, size_t entry);

  private:

    /* EN: Block parsing state has unique ownership. RU: Таблицы блоков имеют одного владельца. */
    Linker(const Linker &);
    Linker &operator=(const Linker &);
};


/* EN: Stage script traits in the ABC pool and register package members in the domain.
 * RU: Подготовить члены скрипта в пуле ABC и зарегистрировать члены пакета в домене. */
FVM_Result read_script_traits(Linker &linker, Block &block, ScriptLink &script, size_t at, unsigned long count);


/* EN: Link the activation traits of body and record their range in method.
 * RU: Связать члены активации body и сохранить их диапазон в method. */
FVM_Result read_activation_traits(Linker &linker, const Block &block, ScriptLink &script,
                                  const FVM_ABCBody &body, Method &method);


/* EN: Read paired display class records and their instance trait tables.
 * RU: Прочитать парные записи классов сцены и таблицы членов экземпляров. */
FVM_Result read_classes(Linker &linker, Block &block);


/* EN: Resolve inheritance, then install fields and methods in base-first order.
 * RU: Разрешить наследование и установить поля и методы в порядке от базы. */
FVM_Result link_classes(Linker &linker);


/* EN: Link count traits at offset to the instance or static member layout of owner.
 * RU: Связать count членов по offset с раскладкой экземпляра или статикой owner. */
FVM_Result link_members(Linker &linker, const Block &block, ScriptLink &script, size_t owner, size_t offset,
                        unsigned long count, bool statics);


/* EN: Inherit the verified interfaces of parent, optionally including parent itself.
 * RU: Унаследовать проверенные интерфейсы parent и при необходимости сам parent. */
FVM_Result inherit_interfaces(Linker &linker, Class &klass, size_t parent, bool direct);


/* EN: Verify concrete interface contracts and record their public dispatch aliases.
 * RU: Проверить реализации интерфейсов и запомнить привязки к открытым методам. */
FVM_Result bind_interfaces(Linker &linker, size_t owner);


/* EN: Find an exact class name, including a one-namespace Multiname, in block or its domain.
 * RU: Найти точное имя класса, включая Multiname с одним пространством, в блоке или домене. */
FVM_Result class_definition(Linker &linker, const Block &block, unsigned long name, size_t &klass);


/* EN: Resolve a signature or instruction type after all blocks were declared.
 * RU: Разрешить тип сигнатуры или инструкции после объявления всех блоков. */
FVM_Result resolve_type(Linker &linker, const Block &block, unsigned long name, Type &type, size_t &klass);


/* EN: Link a method or operand type, retaining unresolved exact public names for runtime lookup.
 * RU: Связать тип метода или операнда, оставив неразрешённые точные публичные имена для выполнения. */
FVM_Result resolve_runtime_type(Linker &linker, const Block &block, ScriptLink &script,
                                unsigned long name, size_t temporary, Type &type, size_t &klass);


/* EN: Resolve an authored type previously held as a name in a fixed slot.
 * RU: Разрешить авторский тип, сохранённый в слоте как имя. */
FVM_Result resolve_slot_type(Linker &linker, const Block &block, ScriptLink &script, Slot &slot, size_t reserved);


/* EN: Match SymbolClass records to previously registered classes in this movie.
 * RU: Сопоставить записи SymbolClass с ранее объявленными классами фильма. */
FVM_Result link_symbols(Linker &linker, const fvm_detail::vector<FVM_AVM2SymbolSource> &symbols);


/* EN: Interpret a field's scalar type, default and mutability.
 * RU: Прочитать скалярный тип, значение по умолчанию и изменяемость поля. */
FVM_Result read_slot(const Constants &constants, const FVM_ABCTrait &trait, Slot &out);


/* EN: Resolve one static property and cache its stable plan index.
 * RU: Разрешить статическое свойство и запомнить его индекс в плане. */
FVM_Result link_property(Linker &linker, const Block &block, ScriptLink &script, unsigned long name,
                         size_t &index, size_t temporary);


/* EN: Decode the typed signature of one reachable method into the movie plan.
 * RU: Перенести типизированную сигнатуру достижимого метода в план фильма. */
FVM_Result prepare_signature(Block &block, Linker &linker, size_t method);


/* EN: Check both declaring blocks for compatible override signatures.
 * RU: Проверить совместимость сигнатур переопределения в обоих блоках. */
FVM_Result verify_override(Linker &linker, size_t inherited, size_t overriding);


/* EN: Logical bytes retained in the movie plan, for preparation budgets.
 * RU: Логический объём плана фильма для учёта при подготовке. */
size_t plan_size(const FVM_AVM2Movie &movie);


/* EN: Intern public and package-internal namespaces in the current movie.
 * RU: Присвоить общие номера публичным и внутренним пространствам пакетов текущего фильма. */
FVM_Result link_packages(Linker &linker, Block &block);
}


/* EN: Verify one reachable method in block and enqueue its callees.
 * RU: Проверить один достижимый метод block и поставить вызываемые методы в очередь. */
FVM_Result fvm_avm2_compile(fvm_avm2::Linker &linker, fvm_avm2::Block &block, size_t method);

#endif
