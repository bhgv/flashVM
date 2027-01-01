/* Copyright (c) 2027 bhgv */


/* EN: Check decoded payload, simultaneous storage and failure rollback.
 * RU: Проверить данные, общий бюджет одновременных буферов и отказ без изменений. */
bool embedded_json()
{
    const char json[] = "{\"buffers\":[{\"byteLength\":3,\"uri\":\"data:application/octet-stream;base64,AQID\"}]}";
    FVM_PreviewDocument first;
#ifdef FVM_MODEL_PREVIEW_MODELIO
    CHECK(first.load(json,sizeof(json)-1,1024));
    modelio_glb_info info;
    CHECK(modelio_glb_probe(first.bytes,first.size,&info) == MODELIO_GLB_OK);
    CHECK(info.has_bin && info.bin_size == 4 && !std::memcmp(
        static_cast<unsigned char *>(first.bytes)+info.bin_offset,"\1\2\3\0",4));
    const size_t exact = first.size+std::strlen("{\"buffers\":[{\"byteLength\":3}]}")+3;
    FVM_PreviewDocument second;
    CHECK(!second.load(json,sizeof(json)-1,exact-1) && !second.bytes && !second.size);
    std::string bad(json);
    bad[bad.find("AQID")] = '!';
    CHECK(!second.load(bad.data(),bad.size(),exact));
    bad = json;
    bad[bad.find('3')] = '4';
    CHECK(!second.load(bad.data(),bad.size(),exact));
    CHECK(second.load(json,sizeof(json)-1,exact));
    CHECK(!second.load(json,sizeof(json)-1,exact) && second.size == first.size);
#else
    CHECK(!first.load(json,sizeof(json)-1,1024) && !first.bytes);
#endif
    return true;
}
