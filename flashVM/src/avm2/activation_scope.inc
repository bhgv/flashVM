/* Copyright (c) 2026 bhgv
 * [GC:] EN: Declare lexical-scope operations inside Activation.
 * RU: Объявить операции лексических областей внутри Activation.
 */


    /* EN: Borrow one live scope across the enclosing and local segments.
     * RU: Заимствовать одну область по индексу во внешнем и локальном сегментах. */
    const FVM_Value &scope_at(size_t index) const;


    /* EN: Recognize the marked entry at index. / RU: Распознать область with по индексу. */
    bool with_scope_at(size_t index) const;


    /* [GC:] EN: Retain a possibly dynamic scope for the lifetime of a closure.
     * RU: Удержать область, в том числе динамическую, на время жизни замыкания. */
    FVM_Result capture_scope(size_t index, FVM_Value &out);


    /* [GC:] EN: Retain count entries of this scope chain in a new closure for index.
     * RU: Сохранить count элементов цепочки областей в новом замыкании для index. */
    FVM_Result capture_function(size_t index, size_t count, FVM_Value &out);
