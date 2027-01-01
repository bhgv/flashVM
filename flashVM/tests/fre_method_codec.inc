/* Copyright (c) 2027 bhgv
 * [GC:] EN: ByteArray codecs through real AIR and native FRE callbacks.
 * RU: Кодеки ByteArray через настоящие вызовы AIR и нативные обработчики FRE.
 */

const uint8_t compressed_abcd[] = {120,156,115,116,114,118,1,0,2,152,1,11}; /* zlib ABCD / Поток zlib. */


/* EN: Round-trip one algorithm inside the current AIR callback. Use no
 * argument for a null selector, and the raw aliases when direct is true.
 * RU: Проверить распаковку после сжатия в текущем вызове AIR. При нулевом
 * selector не передавать аргумент, для direct вызывать deflate и inflate. */
bool round_trip(const char *selector, bool direct)
{
    FREObject bytes = 0, algorithm = 0, out = sentinel(), exception = sentinel();
    CHECK(FRENewObject(name("ByteArray"),0,0,&bytes,0) == FRE_OK);
    CHECK(put(bytes,"writeInt",0x41424344) && seek(bytes,1));
    if (selector)
    {
        CHECK(FRENewObjectFromUTF8(static_cast<uint32_t>(std::strlen(selector)+1),
            name(selector),&algorithm) == FRE_OK);
    }
    const uint32_t argc = selector ? 1 : 0;
    CHECK(FRECallObjectMethod(bytes,name(direct ? "deflate" : "compress"),argc,&algorithm,
        &out,&exception) == FRE_OK && !out && exception == sentinel());
    FREByteArray view = {0,0};
    CHECK(FREAcquireByteArray(bytes,&view) == FRE_OK);
    const uint32_t length = view.length;
    CHECK(length > 0 && FRECallObjectMethod(bytes,name("compress"),0,0,0,0) == FRE_ILLEGAL_STATE);
    CHECK(FREReleaseByteArray(bytes) == FRE_OK && at(bytes,length));
    if (!direct && !selector)
    {
        CHECK(matches_bytes(bytes,compressed_abcd,sizeof(compressed_abcd)));
    }
    CHECK(seek(bytes,2));
    CHECK(FRECallObjectMethod(bytes,name(direct ? "inflate" : "uncompress"),argc,&algorithm,
        0,&exception) == FRE_OK && exception == sentinel());
    CHECK(at(bytes,0) && matches_bytes(bytes,name("ABCD"),4));
    return true;
}


/* EN: Reject malformed streams, invalid arguments and embedded NUL selectors
 * without exposing output or losing original bytes. Also check empty input.
 * RU: Отклонить неверные потоки, аргументы и имена с вложенным нулём без
 * записи результата и без потери данных. Проверить и пустой вход. */
bool codec_fields()
{
    CHECK(round_trip(0,false) && round_trip("zlib",false));
    CHECK(round_trip("deflate",false) && round_trip(0,true) && round_trip("lzma",false));
    FREObject bytes = 0, bad = sentinel(), out = sentinel(), exception = sentinel();
    CHECK(FRENewObject(name("ByteArray"),0,0,&bytes,0) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("compress"),0,0,&out,0) == FRE_OK && !out && at(bytes,0));
    CHECK(put(bytes,"writeInt",0x41424344) && seek(bytes,1));
    out = sentinel();
    CHECK(FRECallObjectMethod(bytes,name("uncompress"),0,0,&out,&exception) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(bytes,name("inflate"),0,0,&out,&exception) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(bytes,name("deflate"),1,&bytes,&out,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(bytes,name("compress"),1,&bytes,&out,0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(bytes,name("compress"),1,&bad,&out,0) == FRE_INVALID_OBJECT);
    CHECK(FRENewObjectFromUTF8(7,name("zlib\0x"),&bad) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("compress"),1,&bad,&out,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObjectFromUTF8(5,name("lzma"),&bad) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("uncompress"),1,&bad,&out,0) == FRE_INVALID_ARGUMENT);
    CHECK(out == sentinel() && exception == sentinel() && at(bytes,1) && matches_bytes(bytes,name("ABCD"),4));
    return true;
}


/* EN: Use the only argv token and no result allocation. The requested
 * output exactly fits the frame or exceeds its budget by one byte.
 * RU: Использовать единственный токен argv без выделения результата.
 * Выход точно помещается в кадр либо превышает бюджет на один байт. */
FREObject decompress_budget(FREContext, void *, uint32_t argc, FREObject argv[])
{
    FREObject out = sentinel(), exception = sentinel();
    passed = argc == 1 && FRECallObjectMethod(argv[0],name("uncompress"),0,0,&out,&exception) ==
        (short_budget ? FRE_INSUFFICIENT_MEMORY : FRE_OK) &&
        out == (short_budget ? sentinel() : 0) && exception == sentinel();
    return 0;
}


/* [GC:] EN: Inspect owner bytes and cursor after the callback releases
 * its tokens. RU: Проверить байты и курсор владельца после выхода из FRE. */
bool codec_budget(FVM_Context *owner)
{
    FVM_Value arg, out;
    CHECK(fvm_avm2::new_byte_array(owner,3,arg) == FVM_OK);
    FVM_ObjectRootScope root(owner,arg.object);
    fvm_avm2::ByteArray *data = fvm_avm2::byte_array(owner,arg);
    CHECK(data);
    data->data.resize(sizeof(compressed_abcd));
    std::memcpy(data->data.begin(),compressed_abcd,sizeof(compressed_abcd));
    data->position = 3;
    passed = false;
    CHECK(fvm_fre_invoke(owner,&passed,decompress_budget,0,1,&arg,&out) == FVM_OK && passed);
    CHECK(data->position == (short_budget ? 3U : 0U));
    CHECK(data->data.size() == (short_budget ? sizeof(compressed_abcd) : 4U));
    CHECK(!std::memcmp(data->data.begin(),short_budget ? compressed_abcd : name("ABCD"),data->data.size()));
    return true;
}
