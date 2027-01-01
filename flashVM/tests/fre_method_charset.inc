/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise counted multibyte and whole-array strings through FRE.
 * RU: Проверить строки в разных кодировках и весь массив через FRE.
 */


/* EN: Return a counted string token from a terminated test literal.
 * RU: Вернуть строковый токен тестового литерала с конечным нулём. */
bool literal(const char *text, FREObject &out)
{
    return FRENewObjectFromUTF8(static_cast<uint32_t>(std::strlen(text)+1),name(text),&out) == FRE_OK;
}


/* [GC:] EN: Check actual Windows-1251 bytes, UTF-16 endian selection,
 * whole-buffer BOM semantics, embedded NUL, short reads and invalid handles.
 * RU: Сверить байты Windows-1251, порядок UTF-16, BOM всего массива,
 * вложенный ноль, короткое чтение и неверные токены. */
bool charset_fields()
{
    FREObject bytes = 0, args[2], out = sentinel(), exception = sentinel();
    CHECK(FRENewObject(name("ByteArray"),0,0,&bytes,0) == FRE_OK);
    CHECK(literal("Привет",args[0]) && literal("Windows_1251",args[1]));
    CHECK(FRECallObjectMethod(bytes,name("writeMultiByte"),2,args,&out,&exception) == FRE_OK && !out);
    const uint8_t expected[] = {0xcf,0xf0,0xe8,0xe2,0xe5,0xf2};
    CHECK(at(bytes,6) && matches_bytes(bytes,expected,sizeof(expected)) && seek(bytes,0));
    CHECK(FRENewObjectFromUint32(6,args) == FRE_OK && literal("cp1251",args[1]));
    CHECK(FRECallObjectMethod(bytes,name("readMultiByte"),2,args,&out,&exception) == FRE_OK &&
        string_matches(out,"Привет") && at(bytes,6));
    out = sentinel();
    CHECK(FRECallObjectMethod(bytes,name("readMultiByte"),2,args,&out,&exception) == FRE_ILLEGAL_STATE);
    CHECK(FRECallObjectMethod(bytes,name("writeMultiByte"),2,args,&out,0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(bytes,name("readMultiByte"),1,args,&out,0) == FRE_INVALID_ARGUMENT);
    args[1] = sentinel();
    CHECK(FRECallObjectMethod(bytes,name("readMultiByte"),2,args,&out,0) == FRE_INVALID_OBJECT);
    args[1] = bytes;
    CHECK(FRECallObjectMethod(bytes,name("writeMultiByte"),2,args,&out,0) == FRE_TYPE_MISMATCH);
    CHECK(out == sentinel() && exception == sentinel() && at(bytes,6));
    CHECK(FRENewObject(name("ByteArray"),0,0,&bytes,0) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("toString"),0,0,&out,0) == FRE_OK && string_matches(out,""));
    CHECK(put(bytes,"writeShort",0xfeff) && literal("Ж🌍",args[0]) && literal("UTF-16BE",args[1]));
    CHECK(FRECallObjectMethod(bytes,name("writeMultiByte"),2,args,0,0) == FRE_OK);
    const uint8_t wide[] = {0xfe,0xff,4,0x16,0xd8,0x3c,0xdf,0x0d};
    CHECK(matches_bytes(bytes,wide,sizeof(wide)) && seek(bytes,2));
    CHECK(FRECallObjectMethod(bytes,name("toString"),0,0,&out,0) == FRE_OK &&
        string_matches(out,"Ж🌍") && at(bytes,2));
    CHECK(FRENewObjectFromUint32(6,args) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("readMultiByte"),2,args,&out,0) == FRE_OK &&
        string_matches(out,"Ж🌍") && at(bytes,8));
    CHECK(literal("utf8",args[1]) && FRENewObjectFromUTF8(4,name("a\0b"),args) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("writeMultiByte"),2,args,&out,0) == FRE_OK && at(bytes,11));
    CHECK(seek(bytes,8) && FRENewObjectFromUint32(3,args) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("readMultiByte"),2,args,&out,0) == FRE_OK && at(bytes,11));
    const uint8_t *raw = 0;
    uint32_t size = 0;
    CHECK(FREGetObjectAsUTF8(out,&size,&raw) == FRE_OK && size == 4 && !std::memcmp(raw,"a\0b",4));
    return true;
}


/* EN: Attempt one complete read or write with no additional tokens except
 * the result. RU: Прочитать либо записать целое поле без других токенов. */
FREObject charset_boundary(FREContext, void *writing, uint32_t argc, FREObject argv[])
{
    FREObject out = sentinel(), exception = sentinel();
    const FREResult result = FRECallObjectMethod(argv[0],name(writing ? "writeMultiByte" : "readMultiByte"),
        argc-1,argv+1,&out,&exception);
    passed = exception == sentinel() && (short_budget ?
        result == FRE_INSUFFICIENT_MEMORY && out == sentinel() :
        result == FRE_OK && (writing ? !out : string_matches(out,"Ж")));
    return 0;
}


/* [GC:] EN: Compare the one-byte code page field and three-byte string
 * token at the exact owner budget and one byte short, including the cursor.
 * RU: Сверить однобайтовое поле и трёхбайтовый токен на точной границе
 * бюджета и при нехватке одного байта, включая позицию. */
bool charset_budget(FVM_Context *owner, bool writing)
{
    FVM_Value args[3], out;
    CHECK(fvm_avm2::new_byte_array(owner,3,args[0]) == FVM_OK);
    FVM_ObjectRootScope root(owner,args[0].object);
    fvm_avm2::ByteArray *data = fvm_avm2::byte_array(owner,args[0]);
    CHECK(data && fvm_value_string(args+2,"cp1251") == FVM_OK);
    if (writing)
    {
        CHECK(fvm_value_string(args+1,"Ж") == FVM_OK);
    }
    else
    {
        args[1] = number(1);
        data->data.push_back(0xc6);
    }
    passed = false;
    CHECK(fvm_fre_invoke(owner,&passed,charset_boundary,writing ? &passed : 0,3,args,&out) == FVM_OK && passed);
    CHECK(data->position == (short_budget ? 0U : 1U));
    CHECK(data->data.size() == (writing && short_budget ? 0U : 1U));
    CHECK(data->data.empty() || data->data[0] == 0xc6);
    return true;
}
