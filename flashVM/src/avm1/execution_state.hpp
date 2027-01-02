/* Copyright (c) 2027 bhgv
 * [GC:] EN: Own resumable AVM1 state and account for its final root retirement.
 * RU: Владеть возобновляемым состоянием AVM1 и учитывать снятие его корней.
 */
#ifndef FVM_EXECUTION_STATE_HPP
#define FVM_EXECUTION_STATE_HPP /* Private state guard. */
#include "../gc/common/raw_roots.hpp"


/* Define Execution struct and its representation. */
struct Execution
{
    FVM_Context *context;                              /* Owner of the frame and GC debt. */
    fvm_detail::vector<fvm_detail::string> constants; /* Captured constant pool. */
    fvm_detail::vector<FVM_Value> registers, stack;   /* [GC:] Rooted interpreter slots. */
    unsigned long steps;                              /* Counted executed instructions. */
    bool global_registers;                            /* Whether instructions use the persistent context value bank. */
    bool returned;                                    /* Whether a Return terminated the block. */
    bool target_initialized; /* Whether this execution has entered its initial display-target scope.
                              */


    /* [GC:] EN: Construct empty state for its owner; nested blocks borrow it.
     * RU: Создать пустое состояние владельца; вложенные блоки заимствуют его. */
    explicit Execution(FVM_Context *owner)
        : context(owner), steps(0), global_registers(false), returned(false), target_initialized(false)
    {
    }


    /* [GC:] EN: Retire private registers and operands exactly at state exit,
     * after diagnostics and nested blocks have released their borrows.
     * RU: Снять частные регистры и операнды при выходе, после диагностики
     * и вложенных блоков. */
    ~Execution()
    {
        if (context)
        {
            fvm_gc_retire_raw_values(context, registers);
            fvm_gc_retire_raw_values(context, stack);
        }
    }

private:

    Execution(const Execution &);             /* An activation has a single owner. */
    Execution &operator=(const Execution &);  /* Shared blocks borrow, never copy. */
};
#endif
