/* Copyright (c) 2027 bhgv
 * [GC:] EN: Original AMF3 wire records, rollback, aliases and exact budgets.
 * RU: Собственные записи AMF3, откат, ссылки и точные бюджеты памяти.
 */


/* EN: Check complete bytes and release the exclusive view.
 * RU: Сверить все байты и освободить исключительное представление. */
bool amf_wire(FREObject bytes, const unsigned char *expected, size_t count)
{
    FREByteArray view = {0,0};
    CHECK(FREAcquireByteArray(bytes, &view) == FRE_OK);
    const bool equal = view.length == count && !std::memcmp(view.bytes, expected, count);
    return FREReleaseByteArray(bytes) == FRE_OK && equal;
}


/* [GC:] EN: Verify network U29 groups, UTF-8, null, self-reference and
 * malformed input. No failure may change the result or the next cursor.
 * RU: Проверить U29, UTF-8, null, самоссылку и ошибочный ввод.
 * При отказе сохранять выход и положение следующего чтения. */
bool amf_fields()
{
    FREObject bytes = 0, array = 0, value = 0, out = sentinel(), exception = sentinel();
    CHECK(FRENewObject(name("ByteArray"), 0, 0, &bytes, 0) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("writeObject"),0,0,&out,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(bytes,name("readObject"),1,&value,&out,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(bytes,name("writeObject"),1,&out,&out,0) == FRE_INVALID_OBJECT);
    CHECK(out == sentinel() && at(bytes,0));
    CHECK(put(bytes,"writeObject",128) && put(bytes,"writeObject",16384) && put(bytes,"writeObject",-1));
    CHECK(FRECallObjectMethod(bytes,name("writeObject"),1,&value,&out,&exception) == FRE_OK && !out);
    const uint8_t text[] = {'a',0,'b',0};
    CHECK(FRENewObjectFromUTF8(sizeof(text),text,&value) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("writeObject"),1,&value,0,0) == FRE_OK);
    const uint8_t expected[] = {4,129,0,4,129,128,0,4,255,255,255,255,1,6,7,'a',0,'b'};
    CHECK(amf_wire(bytes,expected,sizeof(expected)) && seek(bytes,0));
    CHECK(get(bytes,"readObject",128) && get(bytes,"readObject",16384) && get(bytes,"readObject",-1));
    CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&out,&exception) == FRE_OK && !out);
    CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&out,&exception) == FRE_OK);
    const uint8_t *copy = 0;
    uint32_t length = 0;
    CHECK(FREGetObjectAsUTF8(out,&length,&copy) == FRE_OK && length == sizeof(text));
    CHECK(!std::memcmp(text,copy,sizeof(text)) && at(bytes,sizeof(expected)));
    FREObject record = 0, field = 0;
    /* EN: A dynamic record with one existing null property.
     * RU: Динамическая запись с одним уже созданным полем null. */
    const uint8_t seed[] = {10,11,1,15,'c','a','p','t','i','o','n',1,1};
    for (size_t i = 0; i < sizeof(seed); ++i)
    {
        CHECK(put(bytes,"writeByte",seed[i]));
    }
    CHECK(seek(bytes,sizeof(expected)));
    CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&record,0) == FRE_OK);
    CHECK(FRESetObjectProperty(record,name("caption"),value,0) == FRE_OK && seek(bytes,sizeof(expected)));
    CHECK(FRECallObjectMethod(bytes,name("writeObject"),1,&record,0,0) == FRE_OK);
    CHECK(seek(bytes,sizeof(expected)));
    CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&out,0) == FRE_OK);
    CHECK(FREGetObjectProperty(out,name("caption"),&field,0) == FRE_OK);
    CHECK(FREGetObjectAsUTF8(field,&length,&copy) == FRE_OK && length == sizeof(text));
    CHECK(!std::memcmp(text,copy,sizeof(text)) && seek(bytes,sizeof(expected)));
    /* EN: Build a fresh return record and round-trip both field kinds.
     * RU: Создать возвращаемую запись и проверить оба типа полей. */
    CHECK(FRENewObject(name("Object"),0,0,&record,0) == FRE_OK);
    CHECK(FRESetObjectProperty(record,name("caption"),value,0) == FRE_OK);
    CHECK(FRESetObjectProperty(record,name("7"),record,0) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("writeObject"),1,&record,0,0) == FRE_OK);
    CHECK(seek(bytes,sizeof(expected)));
    CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&out,0) == FRE_OK);
    CHECK(FREGetObjectProperty(out,name("7"),&field,0) == FRE_OK);
    CHECK(FRESetObjectProperty(field,name("caption"),0,0) == FRE_OK);
    CHECK(FREGetObjectProperty(out,name("caption"),&field,0) == FRE_OK && !field);
    CHECK(FRESetObjectProperty(out,name("newKey"),0,0) == FRE_NO_SUCH_NAME);
    CHECK(seek(bytes,sizeof(expected)));
    CHECK(FRENewObject(name("Array"),0,0,&array,0) == FRE_OK);
    CHECK(FRESetArrayElementAt(array,0,array) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("writeObject"),1,&array,0,0) == FRE_OK);
    CHECK(seek(bytes,sizeof(expected)));
    CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&out,0) == FRE_OK);
    FREObject alias = 0;
    CHECK(FREGetArrayElementAt(out,0,&alias) == FRE_OK);
    CHECK(FRESetArrayLength(alias,3) == FRE_OK && FREGetArrayLength(out,&length) == FRE_OK && length == 3);
    CHECK(FREGetArrayLength(array,&length) == FRE_OK && length == 1);

    CHECK(FRENewObject(name("ByteArray"),0,0,&bytes,0) == FRE_OK);
    CHECK(put(bytes,"writeByte",42));
    CHECK(FRECallObjectMethod(bytes,name("writeObject"),1,&bytes,0,0) == FRE_OK);
    const uint8_t self[] = {42,12,3,42};
    CHECK(amf_wire(bytes,self,sizeof(self)) && seek(bytes,1));
    CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&out,0) == FRE_OK && amf_wire(out,self,1));
    CHECK(put(bytes,"writeByte",6) && put(bytes,"writeByte",7) && seek(bytes,4));
    out = sentinel();
    CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&out,&exception) == FRE_ILLEGAL_STATE);
    CHECK(at(bytes,4) && out == sentinel() && exception == sentinel());
    CHECK(FRENewObject(name("ByteArray"),0,0,&bytes,0) == FRE_OK);
    CHECK(put(bytes,"writeByte",10) && put(bytes,"writeByte",7));
    CHECK(put(bytes,"writeByte",3) && put(bytes,"writeByte",88) && seek(bytes,0));
    CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&out,&exception) == FRE_ILLEGAL_STATE);
    CHECK(at(bytes,0) && out == sentinel() && exception == sentinel());
    CHECK(put(bytes,"writeByte",9) && put(bytes,"writeByte",0) && seek(bytes,0));
    CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&out,&exception) == FRE_ILLEGAL_STATE);
    CHECK(at(bytes,0) && out == sentinel() && exception == sentinel());
    CHECK(put(bytes,"writeObject",42) && seek(bytes,0));
    CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,0,0) == FRE_OK && at(bytes,2));
    FREByteArray view = {0,0};
    CHECK(FREAcquireByteArray(bytes,&view) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&out,0) == FRE_ILLEGAL_STATE);
    CHECK(FRECallObjectMethod(bytes,name("writeObject"),1,&bytes,&out,0) == FRE_ILLEGAL_STATE);
    CHECK(FREReleaseByteArray(bytes) == FRE_OK && at(bytes,2));
    CHECK(seek(bytes,4));
    CHECK(FRENewObjectFromUint32(0,&value) == FRE_OK);
    CHECK(FRESetObjectProperty(bytes,name("objectEncoding"),value,0) == FRE_OK);
    CHECK(put(bytes,"writeObject",-12.5) && at(bytes,13));
    CHECK(seek(bytes,4) && get(bytes,"readObject",-12.5) && at(bytes,13));
    return true;
}


/* [GC:] EN: Exercise AMF0 data in the live FRE callback. Check network order,
 * serial cursor boundaries, aliases and deliberate rejection of constructor paths.
 * RU: Проверить AMF0 в обработчике FRE, порядок байтов, границы записей,
 * общие ссылки и явный отказ от путей с вызовом конструкторов. */
bool legacy_fields()
{
    FREObject bytes = 0, zero = 0, out = sentinel(), exception = sentinel();
    FREObject value = 0, field = 0, alias = 0;
    CHECK(FRENewObject(name("ByteArray"),0,0,&bytes,0) == FRE_OK);
    CHECK(FRENewObjectFromUint32(0,&zero) == FRE_OK);
    CHECK(FRESetObjectProperty(bytes,name("objectEncoding"),zero,0) == FRE_OK);
    CHECK(put(bytes,"writeObject",42));
    CHECK(FRECallObjectMethod(bytes,name("writeObject"),1,&value,&out,0) == FRE_OK && !out);
    const uint8_t text[] = {'z',0,'b',0};
    CHECK(FRENewObjectFromUTF8(sizeof(text),text,&value) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("writeObject"),1,&value,0,0) == FRE_OK);
    const uint8_t wire[] = {0,64,69,0,0,0,0,0,0,5,2,0,3,'z',0,'b'};
    CHECK(amf_wire(bytes,wire,sizeof(wire)) && seek(bytes,0));
    CHECK(get(bytes,"readObject",42) && at(bytes,9));
    CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&out,&exception) == FRE_OK && !out);
    CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&out,&exception) == FRE_OK);
    const uint8_t *copy = 0;
    uint32_t length = 0;
    CHECK(FREGetObjectAsUTF8(out,&length,&copy) == FRE_OK && length == sizeof(text));
    CHECK(!std::memcmp(copy,text,length) && at(bytes,sizeof(wire)));
    CHECK(FRENewObject(name("Object"),0,0,&value,0) == FRE_OK);
    CHECK(FRESetObjectProperty(value,name("child"),value,0) == FRE_OK);
    CHECK(FRESetObjectProperty(value,name("label"),out,0) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("writeObject"),1,&value,0,0) == FRE_OK);
    CHECK(seek(bytes,sizeof(wire)));
    CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&out,0) == FRE_OK);
    CHECK(FREGetObjectProperty(out,name("child"),&alias,0) == FRE_OK);
    CHECK(FRESetObjectProperty(alias,name("label"),0,0) == FRE_OK);
    CHECK(FREGetObjectProperty(out,name("label"),&field,0) == FRE_OK && !field);
    CHECK(FRENewObject(name("Array"),0,0,&value,0) == FRE_OK);
    CHECK(FRESetArrayElementAt(value,0,value) == FRE_OK && seek(bytes,0));
    CHECK(FRECallObjectMethod(bytes,name("writeObject"),1,&value,0,0) == FRE_OK);
    CHECK(seek(bytes,0) && FRECallObjectMethod(bytes,name("readObject"),0,0,&out,0) == FRE_OK);
    CHECK(FREGetArrayElementAt(out,0,&alias) == FRE_OK && FRESetArrayLength(alias,3) == FRE_OK);
    CHECK(FREGetArrayLength(out,&length) == FRE_OK && length == 3);
    out = sentinel();
    CHECK(FRECallObjectMethod(bytes,name("writeObject"),1,&bytes,&out,0) == FRE_TYPE_MISMATCH);
    const uint8_t bad[] = {7,0,0,15,0,0,0,0,16,0,0,0,0,9,17,1,2,0,2,'a'};
    CHECK(FRENewObject(name("ByteArray"),0,0,&bytes,0) == FRE_OK);
    CHECK(FRESetObjectProperty(bytes,name("objectEncoding"),zero,0) == FRE_OK);
    for (size_t i = 0; i < sizeof(bad); ++i)
    {
        CHECK(put(bytes,"writeByte",bad[i]));
    }
    const uint32_t starts[] = {0,3,8,14,16};
    for (size_t i = 0; i < sizeof(starts)/sizeof(starts[0]); ++i)
    {
        CHECK(seek(bytes,starts[i]));
        CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&out,&exception) == FRE_ILLEGAL_STATE);
        CHECK(out == sentinel() && exception == sentinel() && at(bytes,starts[i]));
    }
    return amf_wire(bytes,bad,sizeof(bad));
}


/* EN: Check a Number and the cursor just below and at the budget.
 * RU: Проверить Number и курсор на границе бюджета. */
FREObject amf_edge(FREContext, void *, uint32_t argc, FREObject argv[])
{
    FREObject out = sentinel(), exception = sentinel();
    const bool writing = argc == 2;
    const FREResult result = FRECallObjectMethod(argv[0],name(writing ? "writeObject" : "readObject"),
        argc-1,writing ? argv+1 : 0,&out,&exception);
    passed = result == (short_budget ? FRE_INSUFFICIENT_MEMORY : FRE_OK) && exception == sentinel() &&
        (short_budget ? out == sentinel() : writing ? !out : out && out != sentinel());
    return passed && !short_budget ? out : 0;
}


/* [GC:] EN: Inspect the target after all callback tokens have expired.
 * RU: Проверить приёмник после отзыва всех токенов обработчика. */
bool amf_budget(FVM_Context *owner, bool writing, bool legacy)
{
    FVM_Value args[2], out;
    CHECK(fvm_avm2::new_byte_array(owner,legacy ? 0 : 3,args[0]) == FVM_OK);
    FVM_ObjectRootScope root(owner,args[0].object);
    args[1] = number(42);
    fvm_avm2::ByteArray *data = fvm_avm2::byte_array(owner,args[0]);
    CHECK(data);
    const unsigned char amf0[] = {0,64,69,0,0,0,0,0,0};
    const unsigned char amf3[] = {4,42};
    const unsigned char *expected = legacy ? amf0 : amf3;
    const size_t count = legacy ? sizeof(amf0) : sizeof(amf3);
    if (!writing)
    {
        for (size_t i = 0; i < count; ++i)
        {
            data->data.push_back(expected[i]);
        }
    }
    passed = false;
    CHECK(fvm_fre_invoke(owner,&passed,amf_edge,0,writing ? 2 : 1,args,&out) == FVM_OK && passed);
    CHECK(data->position == (short_budget ? 0U : count));
    CHECK(data->data.size() == (writing && short_budget ? 0U : count));
    CHECK(data->data.empty() || !std::memcmp(data->data.begin(),expected,count));
    return writing || short_budget || (out.type == FVM_VALUE_NUMBER && out.number == 42);
}
