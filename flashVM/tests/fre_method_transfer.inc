/* Copyright (c) 2027 bhgv
 * [GC:] EN: Byte-level oracles for the FRE readBytes and writeBytes bridge,
 * including aliasing, invalid ranges, counterpart restrictions and growth.
 * RU: Побайтовая проверка readBytes и writeBytes через FRE с перекрытием,
 * проверкой границ, ограничений второго массива и бюджета роста.
 */


/* EN: Acquire a temporary view only after method return and verify a
 * complete byte sequence. Release it before making another FRE call.
 * RU: После возврата метода проверить временное представление целиком.
 * Освободить его до следующего вызова FRE. */
bool matches_bytes(FREObject object, const uint8_t *expected, size_t count)
{
    FREByteArray view = {0,0};
    CHECK(FREAcquireByteArray(object,&view) == FRE_OK);
    const bool match = view.length == count && (!count || !std::memcmp(view.bytes, expected, count));
    CHECK(FREReleaseByteArray(object) == FRE_OK && match);
    return true;
}


/* [GC:] EN: Drive transfers through actual SWF51 callback tokens. Verify
 * both cursor directions, zero-length convention, gap filling, overlap
 * extending the receiver, and rejection before any output is published.
 * RU: Передать токены настоящего вызова SWF51. Проверить курсоры, нулевую
 * длину, заполнение промежутка, перекрытие с ростом и атомарность отказов. */
bool transfer_fields()
{
    FREObject source = 0, dest = 0, offset = 0, length = 0, zero = 0;
    CHECK(FRENewObject(name("ByteArray"),0,0,&source,0) == FRE_OK);
    CHECK(FRENewObject(name("ByteArray"),0,0,&dest,0) == FRE_OK);
    CHECK(FRENewObjectFromUint32(2,&offset) == FRE_OK && FRENewObjectFromUint32(3,&length) == FRE_OK);
    CHECK(FRENewObjectFromUint32(0,&zero) == FRE_OK);
    CHECK(put(source,"writeInt",0x11223344) && seek(source,1) && seek(dest,9));
    FREObject args[4] = {dest,offset,length,zero};
    FREObject out = sentinel(), exception = sentinel();
    CHECK(FRECallObjectMethod(source,name("readBytes"),3,args,&out,&exception) == FRE_OK);
    const uint8_t first[] = {0,0,0x22,0x33,0x44};
    CHECK(!out && exception == sentinel() && at(source,4) && at(dest,5));
    CHECK(matches_bytes(dest,first,sizeof(first)));
    args[0] = source;
    CHECK(FRECallObjectMethod(dest,name("writeBytes"),2,args,0,0) == FRE_OK);
    const uint8_t second[] = {0,0,0x22,0x33,0x44,0x33,0x44};
    CHECK(at(source,4) && at(dest,7) && matches_bytes(dest,second,sizeof(second)));
    CHECK(seek(source,1));
    args[1] = offset;
    args[2] = zero;
    CHECK(FRECallObjectMethod(source,name("readBytes"),3,args,&out,0) == FRE_OK);
    const uint8_t right[] = {0x11,0x22,0x22,0x33,0x44};
    CHECK(at(source,4) && matches_bytes(source,right,sizeof(right)));
    CHECK(seek(source,0) && FRECallObjectMethod(source,name("writeBytes"),2,args,&out,0) == FRE_OK);
    const uint8_t left[] = {0x22,0x33,0x44,0x33,0x44};
    CHECK(at(source,3) && matches_bytes(source,left,sizeof(left)));
    CHECK(FRECallObjectMethod(dest,name("writeBytes"),1,args,&out,0) == FRE_OK);
    CHECK(at(dest,12) && at(source,3));
    CHECK(seek(dest,0) && FRECallObjectMethod(source,name("readBytes"),1,&dest,&out,0) == FRE_OK);
    CHECK(at(dest,0) && at(source,5) && get(dest,"readUnsignedShort",0x3344));
    FREObject huge = 0, fraction = 0;
    CHECK(FRENewObjectFromUint32(0xffffffffU,&huge) == FRE_OK && FRENewObjectFromDouble(2.5,&fraction) == FRE_OK);
    out = sentinel();
    CHECK(FRECallObjectMethod(source,name("readBytes"),0,0,&out,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(source,name("writeBytes"),4,args,&out,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(source,name("readBytes"),1,&zero,&out,0) == FRE_TYPE_MISMATCH);
    args[0] = dest;
    args[1] = fraction;
    CHECK(FRECallObjectMethod(source,name("writeBytes"),2,args,&out,0) == FRE_TYPE_MISMATCH);
    args[1] = sentinel();
    CHECK(FRECallObjectMethod(source,name("writeBytes"),2,args,&out,0) == FRE_INVALID_OBJECT);
    args[1] = huge;
    args[2] = length;
    CHECK(FRECallObjectMethod(source,name("readBytes"),3,args,&out,0) == FRE_ILLEGAL_STATE);
    CHECK(FRECallObjectMethod(source,name("writeBytes"),3,args,&out,0) == FRE_INVALID_ARGUMENT);
    CHECK(seek(source,0) && FRECallObjectMethod(source,name("readBytes"),3,args,&out,0) == FRE_INVALID_ARGUMENT);
    CHECK(at(dest,2) && at(source,0) && out == sentinel() && matches_bytes(source,left,sizeof(left)));
    CHECK(seek(source,10) && FRECallObjectMethod(source,name("writeBytes"),2,args,&out,0) == FRE_OK);
    CHECK(!out && at(source,10) && matches_bytes(source,left,sizeof(left)));
    /* EN: Force a fresh allocation on the same backing, then copy the
     * entire source suffix. No pointer from before growth can be reused.
     * RU: При копировании остатка внутри одного массива вызвать смену
     * буфера. Использовать старый адрес после роста нельзя. */
    CHECK(seek(source,0) && FRENewObjectFromUint32(100,&args[1]) == FRE_OK);
    args[0] = source;
    CHECK(FRECallObjectMethod(source,name("readBytes"),2,args,&out,0) == FRE_OK && at(source,5));
    uint8_t expanded[105] = {};
    std::memcpy(expanded,left,sizeof(left));
    std::memcpy(expanded+100,left,sizeof(left));
    CHECK(matches_bytes(source,expanded,sizeof(expanded)));
    CHECK(seek(source,105) && FRENewObjectFromUint32(110,&args[1]) == FRE_OK);
    args[0] = dest;
    CHECK(FRECallObjectMethod(source,name("readBytes"),2,args,&out,0) == FRE_OK);
    CHECK(at(source,105) && at(dest,2) && seek(dest,109) && get(dest,"readUnsignedByte",0));
    FREByteArray view = {0,0};
    CHECK(FREAcquireByteArray(dest,&view) == FRE_OK && view.length == 110);
    CHECK(FRECallObjectMethod(source,name("writeBytes"),1,&dest,&out,0) == FRE_ILLEGAL_STATE);
    CHECK(FREReleaseByteArray(dest) == FRE_OK && at(source,105) && matches_bytes(source,expanded,sizeof(expanded)));
    return true;
}


/* EN: Copy four bytes at the exact remaining callback budget. A rejected
 * growth must preserve both tokens' data and the optional outputs.
 * RU: Перенести четыре байта ровно на границе бюджета. При отказе роста
 * сохранить данные обоих токенов и выходные параметры. */
FREObject transfer_boundary(FREContext, void *reading, uint32_t argc, FREObject argv[])
{
    FREObject out = sentinel(), exception = sentinel();
    passed = argc == 2 &&
        FRECallObjectMethod(argv[0],name(reading ? "readBytes" : "writeBytes"),1,argv+1,&out,&exception) ==
            (short_budget ? FRE_INSUFFICIENT_MEMORY : FRE_OK) &&
        out == (short_budget ? sentinel() : 0) && exception == sentinel();
    return 0;
}


/* [GC:] EN: Keep source and target alive through an exact or short budget
 * invocation and inspect both after the callback releases its tokens.
 * RU: Удержать оба массива во время вызова с точным или недостаточным
 * бюджетом и проверить их после освобождения токенов. */
bool transfer_budget(FVM_Context *owner, bool reading)
{
    FVM_Value args[2], out;
    CHECK(fvm_avm2::new_byte_array(owner,3,args[0]) == FVM_OK);
    FVM_ObjectRootScope root(owner,args[0].object);
    CHECK(fvm_avm2::new_byte_array(owner,3,args[1]) == FVM_OK);
    FVM_ObjectRootScope keep(owner,args[1].object);
    fvm_avm2::ByteArray *receiver = fvm_avm2::byte_array(owner,args[0]);
    fvm_avm2::ByteArray *other = fvm_avm2::byte_array(owner,args[1]);
    CHECK(receiver && other);
    fvm_avm2::ByteArray *source = reading ? receiver : other;
    fvm_avm2::ByteArray *target = reading ? other : receiver;
    source->data.resize(4);
    fvm_avm2::write_byte_word(source->data.begin(),4,false,0x12345678UL);
    passed = false;
    CHECK(fvm_fre_invoke(owner,&passed,transfer_boundary,reading ? &reading : 0,2,args,&out) == FVM_OK && passed);
    CHECK(receiver->position == (short_budget ? 0U : 4U) && !other->position);
    CHECK(target->data.size() == (short_budget ? 0U : 4U) && source->data.size() == 4U);
    CHECK(short_budget || !std::memcmp(target->data.begin(),source->data.begin(),4));
    return true;
}
