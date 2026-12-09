/* Copyright (c) 2026 bhgv
 * EN: Worklist and validated tables for one ABC block during playback preparation.
 * RU: Очередь и проверенные таблицы блока ABC при подготовке к воспроизведению.
 */
#ifndef FVM_AVM2_PREPARE_HPP
#define FVM_AVM2_PREPARE_HPP
#include "constants.hpp"
#include "../details/hash_table.hpp"

namespace fvm_avm2
{


/* EN: Key a trait by the script's canonical namespace and counted spelling.
 * RU: Ключ члена скрипта по каноническому пространству и имени с длиной. */
struct TraitKey
{
    size_t space;      /* Canonical ABC-local namespace identity. */
    const char *text;  /* Borrowed local name. */
    size_t length;     /* Counted name byte length. */


    /* EN: Compare keys, including embedded NUL. RU: Сравнить ключи с учётом нулевых байтов. */
    bool operator==(const TraitKey &other) const;
};


/* EN: Hash the namespace and counted spelling. RU: Хешировать пространство и имя с длиной. */
unsigned long hash_key(const TraitKey &key);


/* EN: Borrow one ABC's records until its callable methods are verified.
 * RU: Хранить записи одного ABC до проверки вызываемых методов. */
struct Block
{
    Constants constants;                           /* Decoded scalar and identifier pools. */
    fvm_detail::vector<FVM_ABCBody> bodies;           /* Method bodies indexed by method_info. */
    fvm_detail::vector<FVM_ABCMethod> signatures;     /* Method signatures in ABC order. */
    fvm_detail::vector<unsigned char> queued;         /* Includes compiled and pending methods. */
    fvm_detail::vector<size_t> pending;               /* ABC-local method indices to verify. */
    fvm_detail::map<TraitKey, Property> traits;       /* Script declarations by QName. */
    fvm_detail::map<unsigned long, size_t> slot_ids;  /* Authored slot ID to script-relative ordinal. */
    fvm_detail::vector<size_t> linked_names;          /* Multiname index to retained property index plus one. */
    size_t base;                                    /* First slot in the movie's method table. */
    size_t link_budget;                             /* Remaining work for counted name lookup. */
    size_t script_init;                             /* Selected script's local initializer index. */
    size_t class_name;                              /* Multiname index of the document class. */
    bool document_class;                            /* Whether this ABC owns the document class. */


    /* EN: Prepare count slots for an ABC at base. RU: Подготовить count записей с позиции base. */
    Block(size_t count, size_t base_index)
        : bodies(count), signatures(count), queued(count), base(base_index), link_budget(0), script_init(0),
          class_name(0), document_class(false)
    {
    }


    /* EN: Add a valid local method index to the worklist once.
     * RU: Один раз добавить корректный локальный индекс метода в очередь. */
    void enqueue(size_t method)
    {
        if (!queued[method])
        {
            pending.push_back(method);
            queued[method] = 1;
        }
    }
};


/* EN: Stage the single supported script's declared traits before compiling code.
 * RU: Подготовить члены скрипта перед компиляцией кода. */
FVM_Result read_script_traits(const unsigned char *data, size_t size, size_t at, unsigned long count,
                              FVM_AVM2Movie &movie, Block &block, size_t &limit);


/* EN: Validate the paired class records, resolve root_name, and enqueue its initializers.
 * RU: Проверить парные записи класса, сопоставить root_name и поставить инициализаторы в очередь. */
FVM_Result read_document_class(const unsigned char *data, size_t size, const FVM_ABCLayout &layout,
                               const char *root_name, Block &block, DocumentClass &document);


/* EN: Resolve one static property and cache its stable plan index.
 * RU: Разрешить статическое свойство и запомнить его индекс в плане. */
FVM_Result link_property(FVM_AVM2Movie &movie, Block &block, unsigned long name, size_t &index, size_t limit);


/* EN: Decode the typed signature of one reachable method into the movie plan.
 * RU: Перенести типизированную сигнатуру достижимого метода в план фильма. */
FVM_Result prepare_signature(const unsigned char *data, size_t size, const Block &block,
                             FVM_AVM2Movie &movie, size_t method, size_t limit);


/* EN: Logical bytes retained in the movie plan, for preparation budgets.
 * RU: Логический объём плана фильма для учёта при подготовке. */
size_t plan_size(const FVM_AVM2Movie &movie);
}


/* EN: Verify one reachable method in block and enqueue its local callees.
 * RU: Проверить один достижимый метод block и поставить вызываемые методы в очередь. */
FVM_Result fvm_avm2_compile(FVM_AVM2Movie &movie, fvm_avm2::Block &block, size_t method, size_t limit);

#endif
