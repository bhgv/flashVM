/* Copyright (c) 2026 bhgv
 * [GC:] EN: Borrow one rooted ABC frame for debugger and crash inspection.
 * RU: Заимствовать кадр ABC с корнями для отладчика и диагностики.
 */
#ifndef FVM_AVM2_DEBUG_FRAME_HPP
#define FVM_AVM2_DEBUG_FRAME_HPP
#include "initializer.hpp"
#include "../core/crash_internal.hpp"

namespace fvm_avm2
{

/* [GC:] EN: Publish locations and live storage for either execution engine.
 * RU: Предоставлять позиции и живые значения для обоих режимов исполнения. */
class DebugFrame
{
    FVM_Context *context_;              /* Owner of the active frame chain. */
    const FVM_AVM2Movie &movie_;        /* Rooted, immutable map of ABC positions. */
    const Method &method_;             /* Verified body and instruction extent. */
    fvm_detail::string name_;          /* Stable name borrowed by the crash frame. */
    fvm_detail::string saved_name_;    /* Context name restored after nested execution. */
    fvm_detail::string saved_source_;  /* Context source restored after nested execution. */
    unsigned long saved_offset_;       /* Caller's byte offset. */
    unsigned long saved_line_;         /* Caller's source line. */
    const char *file_;                  /* Last source file installed in the context. */
    FVM_CrashScope scope_;             /* Restores the previous frame and FORCE roots. */

    /* EN: Map a verified byte offset for the active or a suspended ABC frame.
     * RU: Сопоставить смещение в активном или приостановленном кадре ABC. */
    static FVM_Result source(const void *frame, unsigned long offset, FVM_DebugSourcePosition *out);

    /* EN: Borrow slot's name and optional indirection flag at a byte offset described by ABC.
     * RU: Заимствовать имя slot и необязательный признак косвенности по смещению ABC. */
    static FVM_Result register_name(const void *frame, unsigned long offset, unsigned int slot,
                                    const char **name, size_t *length, bool *indirect);

  public:

    /* EN: Test whether this owner uses traceback or breakpoint metadata.
     * RU: Проверить, нужны ли владельцу метаданные отладчика или отчёта. */
    static bool enabled(const FVM_Context *context);

    /* [GC:] EN: Borrow the existing argument vector, register bank and RX mapping.
     * RU: Заимствовать готовые аргументы, регистры и область машинного кода. */
    DebugFrame(FVM_Context *context, const FVM_AVM2Movie &movie, const Method &method,
               const FVM_Value *locals, unsigned int argc, const FVM_Value *argv, const FVM_JitCode *native);

    /* EN: Restore caller coordinates and execution depth.
     * RU: Восстановить позицию вызывающего кадра и глубину исполнения. */
    ~DebugFrame();

    /* EN: Check whether this execution needs diagnostic coordinates.
     * RU: Проверить, нужны ли координаты диагностики в данном запуске. */
    bool active() { return scope_.frame() != 0; }

    /* EN: Publish the position before running a verified instruction.
     * RU: Записать позицию перед выполнением проверенной инструкции. */
    void locate(const Instruction &ins);


    /* EN: Check inclusive, one-based source mark indices against the current owner's line stops.
     * RU: Сверить включительный диапазон меток от единицы с точками строк текущего владельца. */
    bool has_line_stop(unsigned int first, unsigned int last) const;
};
}
#endif
