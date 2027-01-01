/* Copyright (c) 2027 bhgv
 * EN: Floating-point and counted UTF-8 field checks in the real SWF51 callback.
 * RU: Проверки вещественных полей и строк UTF-8 в обработчике SWF51.
 */


/* EN: Match an exact FRE string including its terminating zero.
 * RU: Сверить точную строку FRE с завершающим нулём. */
bool string_matches(FREObject token, const char *expected)
{
    uint32_t length = 0;
    const uint8_t *text = 0;
    return FREGetObjectAsUTF8(token, &length, &text) == FRE_OK &&
        length == std::strlen(expected)+1 && !std::memcmp(text, expected, length);
}


/* EN: Compare both byte orders against independent binary32/64 bytes,
 * including negative zero, infinity, a rounded input, and a short double.
 * RU: Сверить оба порядка с независимыми байтами binary32/64, включая
 * отрицательный ноль, бесконечность, округление и неполное поле double. */
bool floating_fields(FREObject bytes)
{
    const uint8_t expected[] = {
        0x3f,0xc0,0,0, 0xc0,0x22,0x80,0,0,0,0,0,
        0x80,0,0,0, 0x7f,0xf0,0,0,0,0,0,0,
        0,0,0xc0,0x3f, 0,0,0,0,0,0x80,0x22,0xc0, 0,0,0x80,0x4b
    };
    FREObject value = 0;
    FREObject out = sentinel();
    FREObject exception = sentinel();
    const double inf = std::numeric_limits<double>::infinity();
    CHECK(put(bytes,"writeFloat",1.5) && put(bytes,"writeDouble",-9.25));
    CHECK(put(bytes,"writeFloat",-0.0) && put(bytes,"writeDouble",inf));
    CHECK(seek(bytes,0) && get(bytes,"readFloat",1.5) && get(bytes,"readDouble",-9.25));
    CHECK(get(bytes,"readFloat",0) && get(bytes,"readDouble",inf) && at(bytes,24));
    const uint8_t little[] = "littleEndian";
    CHECK(FRENewObjectFromUTF8(sizeof(little),little,&value) == FRE_OK &&
        FRESetObjectProperty(bytes,name("endian"),value,0) == FRE_OK);
    CHECK(put(bytes,"writeFloat",1.5) && put(bytes,"writeDouble",-9.25) && put(bytes,"writeFloat",16777217.0));
    FREByteArray view = {0,0};
    CHECK(FREAcquireByteArray(bytes,&view) == FRE_OK && view.length == sizeof(expected) &&
        !std::memcmp(view.bytes,expected,sizeof(expected)) && FREReleaseByteArray(bytes) == FRE_OK);
    CHECK(seek(bytes,24) && get(bytes,"readFloat",1.5) && get(bytes,"readDouble",-9.25));
    CHECK(FRECallObjectMethod(bytes,name("readDouble"),0,0,&out,&exception) == FRE_ILLEGAL_STATE && at(bytes,36));
    CHECK(get(bytes,"readFloat",16777216.0));
    CHECK(FRECallObjectMethod(bytes,name("writeFloat"),1,&value,&out,&exception) == FRE_TYPE_MISMATCH);
    CHECK(out == sentinel() && exception == sentinel() && at(bytes,40));
    CHECK(put(bytes,"writeDouble",std::numeric_limits<double>::quiet_NaN()) && seek(bytes,40));
    double n = 0;
    CHECK(FRECallObjectMethod(bytes,name("readDouble"),0,0,&out,0) == FRE_OK &&
        FREGetObjectAsDouble(out,&n) == FRE_OK && n != n);
    return true;
}


/* EN: Exercise prefix endianness, BOM removal, NUL truncation, full cursor
 * advancement, strict UTF-8, rollback, and the 16-bit UTF length boundary.
 * RU: Проверить порядок длины, BOM, нулевой байт, полный сдвиг позиции,
 * строгий UTF-8, откат и границу длины UTF в 16 бит. */
bool string_fields(FREObject bytes)
{
    FREObject value = 0;
    FREObject out = sentinel();
    FREObject exception = sentinel();
    const uint8_t raw[] = {0xef,0xbb,0xbf,0xd0,0x96,0,0x31,0};
    CHECK(FRENewObjectFromUTF8(sizeof(raw),raw,&value) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("writeUTF"),1,&value,&out,&exception) == FRE_OK && !out);
    CHECK(FRECallObjectMethod(bytes,name("writeUTFBytes"),1,&value,0,0) == FRE_OK && at(bytes,16));
    FREByteArray view = {0,0};
    CHECK(FREAcquireByteArray(bytes,&view) == FRE_OK && view.length == 16 &&
        view.bytes[0] == 0 && view.bytes[1] == 7 && !std::memcmp(view.bytes+2,raw,7) &&
        !std::memcmp(view.bytes+9,raw,7) && FREReleaseByteArray(bytes) == FRE_OK);
    CHECK(seek(bytes,0) && FRECallObjectMethod(bytes,name("readUTF"),0,0,&out,&exception) == FRE_OK);
    CHECK(string_matches(out,"Ж") && at(bytes,9) && exception == sentinel());
    CHECK(FRENewObjectFromUint32(7,&value) == FRE_OK &&
        FRECallObjectMethod(bytes,name("readUTFBytes"),1,&value,&out,0) == FRE_OK &&
        string_matches(out,"Ж") && at(bytes,16));
    const uint8_t little[] = "littleEndian";
    CHECK(FRENewObjectFromUTF8(sizeof(little),little,&value) == FRE_OK &&
        FRESetObjectProperty(bytes,name("endian"),value,0) == FRE_OK);
    CHECK(FRENewObjectFromUTF8(2,name("x"),&value) == FRE_OK &&
        FRECallObjectMethod(bytes,name("writeUTF"),1,&value,0,0) == FRE_OK);
    CHECK(FREAcquireByteArray(bytes,&view) == FRE_OK && view.bytes[16] == 1 && view.bytes[17] == 0 &&
        view.bytes[18] == 'x' && FREReleaseByteArray(bytes) == FRE_OK);
    CHECK(seek(bytes,16) && FRECallObjectMethod(bytes,name("readUTF"),0,0,&out,0) == FRE_OK &&
        string_matches(out,"x") && at(bytes,19));
    CHECK(put(bytes,"writeShort",3) && put(bytes,"writeByte",65) && seek(bytes,19));
    out = sentinel();
    CHECK(FRECallObjectMethod(bytes,name("readUTF"),0,0,&out,&exception) == FRE_ILLEGAL_STATE && at(bytes,19));
    CHECK(put(bytes,"writeShort",1) && put(bytes,"writeByte",255) && seek(bytes,19));
    CHECK(FRECallObjectMethod(bytes,name("readUTF"),0,0,&out,&exception) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObjectFromDouble(1.5,&value) == FRE_OK &&
        FRECallObjectMethod(bytes,name("readUTFBytes"),1,&value,&out,0) == FRE_TYPE_MISMATCH);
    CHECK(out == sentinel() && exception == sentinel() && at(bytes,19));
    CHECK(FRENewObjectFromUint32(0,&value) == FRE_OK &&
        FRECallObjectMethod(bytes,name("readUTFBytes"),1,&value,&out,0) == FRE_OK &&
        string_matches(out,"") && at(bytes,19));
    std::vector<uint8_t> text(65537U,'t');
    text.back() = 0;
    CHECK(FRENewObjectFromUTF8(text.size(),&text[0],&value) == FRE_OK &&
        FRECallObjectMethod(bytes,name("writeUTF"),1,&value,0,0) == FRE_INVALID_ARGUMENT && at(bytes,19));
    text[65535U] = 0;
    CHECK(FRENewObjectFromUTF8(65536U,&text[0],&value) == FRE_OK &&
        FRECallObjectMethod(bytes,name("writeUTF"),1,&value,0,0) == FRE_OK && at(bytes,65556U));
    CHECK(seek(bytes,19) && FRECallObjectMethod(bytes,name("readUTF"),0,0,0,0) == FRE_OK && at(bytes,65556U));
    return true;
}


/* EN: Probe UTF token publication or growth at the exact callback budget.
 * RU: Проверить выдачу токена UTF либо рост на точной границе бюджета. */
FREObject text_boundary(FREContext, void *, uint32_t argc, FREObject argv[])
{
    FREObject result = sentinel();
    FREObject exception = sentinel();
    const bool writing = argc == 2;
    const FREResult status = FRECallObjectMethod(argv[0],name(writing ? "writeUTF" : "readUTF"),
        writing ? 1U : 0U,writing ? argv+1 : 0,&result,&exception);
    passed = exception == sentinel() && (short_budget ?
        status == FRE_INSUFFICIENT_MEMORY && result == sentinel() :
        status == FRE_OK && (writing ? !result : string_matches(result,"Ж")));
    return 0;
}


/* [GC:] EN: Charge two UTF-8 bytes plus the token terminator, and separately
 * the complete prefixed field. A one-byte shortage cannot publish any prefix.
 * RU: Учесть два байта UTF-8 и ноль токена, отдельно всё поле с длиной.
 * При нехватке одного байта не должен публиковаться даже префикс. */
bool utf_budget(FVM_Context *owner, bool writing)
{
    const unsigned char expected[] = {0,2,0xd0,0x96};
    FVM_Value args[2], out;
    CHECK(fvm_avm2::new_byte_array(owner,3,args[0]) == FVM_OK);
    FVM_ObjectRootScope root(owner,args[0].object);
    CHECK(fvm_value_string(args+1,"Ж") == FVM_OK);
    fvm_avm2::ByteArray *data = fvm_avm2::byte_array(owner,args[0]);
    CHECK(data);
    if (!writing)
    {
        data->data.resize(sizeof(expected));
        std::memcpy(data->data.begin(),expected,sizeof(expected));
    }
    passed = false;
    CHECK(fvm_fre_invoke(owner,&passed,text_boundary,0,writing ? 2 : 1,args,&out) == FVM_OK && passed);
    CHECK(data->position == (short_budget ? 0U : sizeof(expected)));
    CHECK(data->data.size() == (writing && short_budget ? 0U : sizeof(expected)));
    CHECK(data->data.empty() || !std::memcmp(data->data.begin(),expected,sizeof(expected)));
    return true;
}
