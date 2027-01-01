/* Copyright (c) 2027 bhgv
 * EN: Shared pointer-free capture records and the AMD64 scalar call ABI.
 * RU: Общие записи захвата без указателей и ABI скалярного вызова AMD64.
 */
#ifndef FLASHVM_AVM2_REGISTER_INVOKE_BOUNDED_HPP
#define FLASHVM_AVM2_REGISTER_INVOKE_BOUNDED_HPP

namespace fvm_avm2
{


/* EN: Capture requirements, followed in the same record by home descriptors.
 * RU: Входные требования. В той же записи за ними следуют описания ячеек. */
struct RegisterInvokeNumeric
{
    size_t entry;      /* Byte offset of the pure native body in the shared code group. */
    size_t words;      /* Scratch cells including spills. Nonzero for an emitted body. */
    size_t homes;      /* Explicit local and temporary cell descriptors. */
    size_t depth;      /* Deepest call elided inside the body. */
    size_t bytes;      /* Sum of the live guest frame sizes at that depth. */
    size_t calls;      /* Receiver and binding guards serialized after homes. */
    size_t outputs;    /* Scalars to copy to the consumer, zero for an XMM0-only result. */
    size_t output_cell; /* First scalar result cell when outputs is nonzero. */
};


/* EN: AMD64 SysV returns these lanes in RAX and XMM0, respectively.
 * RU: AMD64 SysV возвращает эти значения в RAX и XMM0 соответственно. */
struct RegisterInvokeResult
{
    unsigned long work; /* Exact work of the inlined methods. Zero on bailout. */
    double value;       /* Number when work is nonzero. */
};

}
#endif
