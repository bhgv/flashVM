/* Copyright (c) 2026 bhgv
 * [GC:] EN: Borrow a verified script and its managed domain across calls.
 * RU: Заимствовать проверенный скрипт и его управляемый домен между вызовами.
 */
#ifndef FVM_AVM2_SCRIPT_HPP
#define FVM_AVM2_SCRIPT_HPP
#include "initializer.hpp"
#include "../core/execution_work_scope.hpp"

namespace fvm_avm2
{

/* [GC:] EN: Borrow one script in the rooted domain for an activation or initializer.
 * RU: Заимствовать скрипт из удерживаемого домена для активации или инициализации. */
class Script
{
    Entry &entry_;                         /* Persistent script entry, including rooted domain state. */

  public:

    size_t index;                          /* Stable script entry index. */
    FVM_Object *root;                      /* Borrowed root of this domain's movie. */
    FVM_Context *context;                 /* Owning interpreter and native services. */
    FVM_AVM2Movie &movie;                  /* Borrowed verified code and writable native cache. */
    FVM_ExecutionWorkScope &work;         /* Budget shared with playback and nested calls. */


    /* [GC:] EN: Borrow lexical entry in code, its rooted clip and shared work budget.
     * RU: Заимствовать запись entry из code, удерживаемый клип и общий бюджет. */
    Script(FVM_Context *owner, FVM_AVM2Movie &code, size_t entry, FVM_Object *clip, FVM_ExecutionWorkScope &budget);


    /* EN: Initialize this visible script once, within available bytes and call depth.
     * RU: Один раз инициализировать видимый скрипт с данным бюджетом и глубиной вызова. */
    FVM_Result initialize(size_t available, unsigned int depth);


    /* [GC:] EN: Allocate the global receiver and linked defaults before restoring slots.
     * RU: Создать глобальный объект и значения по умолчанию перед восстановлением слотов. */
    FVM_Result prepare_global(size_t available);


    /* EN: Resolve and initialize entry on first reference. Return its rooted global in out.
     * RU: Разрешить и при первом обращении инициализировать entry. Вернуть глобал в out. */
    FVM_Result resolve(size_t entry, size_t available, unsigned int depth, FVM_Value &out);


    /* [GC:] EN: Return the global receiver retained by the script root vector.
     * RU: Вернуть глобальный объект, удерживаемый в векторе корней скрипта. */
    const FVM_Value &global() const;


    /* EN: Test whether receiver addresses this script's global object.
     * RU: Проверить, указывает ли receiver на глобальный объект этого скрипта. */
    bool owns(const FVM_Value &receiver) const;


    /* EN: Check that receiver belongs to the given script in this domain.
     * RU: Проверить принадлежность receiver скрипту данного домена. */
    bool owns_entry(size_t entry, const FVM_Value &receiver) const;


    /* EN: Check whether this profile can use receiver as a lexical scope.
     * RU: Проверить, поддерживается ли receiver как лексическая область. */
    bool scope_receiver(const FVM_Value &receiver) const;


    /* [GC:] EN: Read or allocate the scoped native class identity for id.
     * RU: Прочитать или создать удерживаемый в скрипте объект класса id. */
    FVM_Result read_class(GlobalNative id, FVM_Value &out);


    /* [GC:] EN: Validate base, copy the rooted outer and local scopes, and run
     * the static initializer under available bytes at depth. Publish the class in out on success.
     * RU: Проверить base, скопировать внешние и локальные области и выполнить
     * статический инициализатор с бюджетом available на глубине depth. При успехе записать класс в out. */
    FVM_Result new_class(size_t index, const FVM_Value &base, const FVM_Value *outer, size_t outer_count,
                         const fvm_detail::vector<FVM_Value> &local, size_t available, unsigned int depth,
                         FVM_Value &out);


    /* EN: Read a verified script-relative slot number.
     * RU: Прочитать проверенный слот по номеру в скрипте. */
    FVM_Result get(size_t slot, FVM_Value &out) const;


    /* [GC:] EN: Convert and publish value to a verified slot. init permits a const's first write.
     * RU: Преобразовать и записать value в слот. init разрешает первую запись const. */
    FVM_Result set(size_t slot, const FVM_Value &value, bool init);

};


}
#endif
