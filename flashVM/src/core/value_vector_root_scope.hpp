/* [GC:] FlashVM: allocation-free temporary roots for a caller-owned mutable value vector. */
#ifndef FVM_CORE_VALUE_VECTOR_ROOT_SCOPE_HPP
#define FVM_CORE_VALUE_VECTOR_ROOT_SCOPE_HPP /* Guard the private C++98 root scope. */
#include "runtime.hpp"


/* [GC:] Borrow an initialized vector that outlives this scope; mutations remain visible to GC. */
class FVM_ValueVectorRootScope
{
    FVM_Context *context_;  /* Context owning the temporary root chain. */
    FVM_GCRootFrame frame_; /* [GC:] Frame retaining current vector elements until scope exit. */
    /* [GC:] A linked frame has unique stack ownership. */
    FVM_ValueVectorRootScope(const FVM_ValueVectorRootScope &);
    /* [GC:] Assignment would break root-chain nesting. */
    FVM_ValueVectorRootScope &operator=(const FVM_ValueVectorRootScope &);

  public:


    /* [GC:] Link the prepared vector. A null context leaves the frame unlinked.
     * RU: Укоренить подготовленный вектор. Нулевой контекст не связывает кадр. */
    FVM_ValueVectorRootScope(FVM_Context *context, const fvm_detail::vector<FVM_Value> &values) : context_(context)
    {
        if (context)
        {
            frame_.previous = context->gc_frames;
            frame_.stack = &values;
            frame_.locals = 0;
            frame_.receiver = 0;
            context->gc_frames = &frame_;
        }
    }


    /* [GC:] EN: Attach an initialized mirror for background capture. The
     * caller owns it for the remaining lifetime of this root scope.
     * RU: Подключить готовое отражение для фонового снимка. Владелец
     * сохраняет его до конца этой области корней. */
    void publish(const FVM_GCReferencePages &values)
    {
        frame_.published = &values;
    }


    /* [GC:] EN: Unlink before the owner vector dies. / RU: Отвязать до удаления вектора. */
    ~FVM_ValueVectorRootScope()
    {
        if (context_)
        {
            context_->gc_frames = frame_.previous;
        }
    }
};
#endif
