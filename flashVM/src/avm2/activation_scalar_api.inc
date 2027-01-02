/* Copyright (c) 2027 bhgv
 * EN: Scalar class, filter and numeric member operations of one Activation.
 * RU: Операции скалярных классов, фильтров и числовых членов Activation.
 * Included inside Activation. / Включается в Activation.
 */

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
