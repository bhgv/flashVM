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
    CHECK(FRECallObjectMethod(bytes,name("writeObject"),1,&value,&out,0) == FRE_NO_SUCH_NAME);
    CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&out,0) == FRE_NO_SUCH_NAME);
    CHECK(at(bytes,4) && out == sentinel());
    return true;
}


/* EN: Check a two-byte integer and the cursor just below and at the budget.
 * RU: Проверить двухбайтовое целое и курсор на границе бюджета. */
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
bool amf_budget(FVM_Context *owner, bool writing)
{
    FVM_Value args[2], out;
    CHECK(fvm_avm2::new_byte_array(owner,3,args[0]) == FVM_OK);
    FVM_ObjectRootScope root(owner,args[0].object);
    args[1] = number(42);
    fvm_avm2::ByteArray *data = fvm_avm2::byte_array(owner,args[0]);
    CHECK(data);
    if (!writing)
    {
        data->data.push_back(4);
        data->data.push_back(42);
    }
    passed = false;
    CHECK(fvm_fre_invoke(owner,&passed,amf_edge,0,writing ? 2 : 1,args,&out) == FVM_OK && passed);
    CHECK(data->position == (short_budget ? 0U : 2U));
    CHECK(data->data.size() == (writing && short_budget ? 0U : 2U));
    CHECK(data->data.empty() || (data->data[0] == 4 && data->data[1] == 42));
    return writing || short_budget || (out.type == FVM_VALUE_NUMBER && out.number == 42);
}
