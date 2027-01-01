/* Copyright (c) 2026 bhgv
 * EN: Declare the activated frame's property lookup and mutation operations.
 * RU: Объявить операции поиска и изменения свойств для активного кадра.
 */

    /* [GC:] EN: Raise the missing-receiver TypeError after resolving key when supplied.
     * RU: Бросить TypeError отсутствующего получателя после разрешения переданного key. */
    FVM_Result null_property_receiver(FVM_ValueType receiver, const FVM_Value *key);


    /* EN: Check the receiver after resolving key. Super dispatch first coerces missing values to null.
     * RU: Проверить получателя после разрешения key. Доступ через super сначала приводит отсутствующее значение к null. */
    FVM_Result check_property_receiver(const FVM_Value &receiver, const FVM_Value *key = 0, bool super = false)
    {
        return receiver.type == FVM_VALUE_NULL || receiver.type == FVM_VALUE_UNDEFINED ?
            null_property_receiver(super ? FVM_VALUE_NULL : receiver.type, key) : FVM_OK;
    }


    /* [GC:] EN: Read or write an approved public member using the rooted stack key.
     * RU: Прочитать либо записать публичный член с удерживаемым ключом со стека. */
    FVM_Result late_property(const Instruction &ins);


    /* [GC:] EN: Execute ins with rooted receiver, key and optional assignment.
     * Return the read/delete result in value, leaving the operand stack to the caller.
     * RU: Выполнить ins на удерживаемых получателе, ключе и необязательном значении.
     * Чтение и удаление дают результат в value. Стеком управляет вызывающая сторона. */
    FVM_Result public_property(const Instruction &ins, const FVM_Value &receiver, const FVM_Value &key,
                               const FVM_Value *assigned, FVM_Value &value);


    /* [GC:] EN: Dispatch a verified name with qualified stack operands.
     * RU: Разрешить проверенное имя с квалифицированными операндами стека. */
    FVM_Result qualified_property(const Instruction &ins);


    /* [GC:] EN: Find a runtime name in the rooted scope chain, requiring a match in strict mode.
     * RU: Найти динамическое имя в удерживаемой цепочке областей, в строгом режиме требовать совпадение. */
    FVM_Result find_qualified_scope(const XmlName &selector, const Property *set, bool strict, FVM_Value &out);


    /* [GC:] EN: Dispatch qualified operands borrowed from the rooted stack.
     * RU: Выполнить операцию с квалифицированными операндами из удерживаемого стека. */
    FVM_Result dispatch_qualified(const Instruction &, const Property &, const FVM_Value &,
                                 const FVM_Value *, const FVM_Value *, FVM_Value &);


    /* [GC:] EN: Resolve one public stack key, which may address declared or dynamic properties.
     * RU: Разрешить публичный ключ стека в объявленное либо динамическое свойство. */
    FVM_Result access_late(const FVM_Value &receiver, const FVM_Value &key, const FVM_Value *assigned, FVM_Value &out);


    /* [GC:] EN: Delete a public stack key, preserving Dictionary and Table key identity.
     * RU: Удалить открытый ключ стека с сохранением идентичности ключей Dictionary и Table. */
    FVM_Result delete_late_property(const FVM_Value &receiver, const FVM_Value &key, FVM_Value &out);


    /* EN: Delete a public name, checking fixed members without invoking accessors.
     * RU: Удалить публичное имя, проверяя фиксированные свойства без вызова аксессоров. */
    FVM_Result remove_property(const FVM_Value &receiver, const FVM_Value &name, const ClassMember *fixed, FVM_Value &out);
