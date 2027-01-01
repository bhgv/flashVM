/* Copyright (c) 2027 bhgv
 * EN: Host data and stream providers for reference movies.
 * RU: Данные и потоки хоста для эталонных фильмов.
 */


/* EN: Provide counted data for the AS3 service fixture, including an empty reply.
 * RU: Предоставить данные заданной длины для проверки AS3, включая пустой ответ. */
FVM_Result service_source(const char *, const char *path, FVM_SWFLibrarySource *source, void *)
{
    static const unsigned char bytes[] = {16, 2, 3, 4};
    static const unsigned char typed[] = {
        1, 0xf9, 0xc8, 0xfe, 0xd4, 0xff, 0xfe, 0x1d, 0xc0, 0xbf, 0xc0, 0, 0,
        0x40, 0x02, 0, 0, 0, 0, 0, 0, 0, 3, 0xc3, 0xa9, '!', 0xc3, 0xb1, 0x90, 0x20,
        2, 0, 4, 'd', 'o', 'n', 'e', 3
    }; /* Big-endian numbers, UTF-8, raw bytes and one value in each AMF encoding. */
    static const char fields[] = "q=one&q=two";
    static const unsigned char legacy[] = {'F', 'W', 'S', 8, 18, 0, 0, 0, 8, 0, 0, 12, 1, 0, 64, 0, 0, 0};
    if (!std::strcmp(path, "payload.bin"))
    {
        source->bytes = bytes;
        source->size = sizeof(bytes);
        source->location = "/payload.bin";
    }
    else if (!std::strcmp(path, "typed.bin"))
    {
        source->bytes = typed;
        source->size = sizeof(typed);
        source->location = "/typed.bin";
    }
    else if (!std::strcmp(path, "fields.txt"))
    {
        source->bytes = fields;
        source->size = sizeof(fields) - 1;
        source->location = "/fields.txt";
    }
    else if (!std::strcmp(path, "legacy.swf"))
    {
        source->bytes = legacy;
        source->size = sizeof(legacy);
        source->location = "/legacy.swf";
    }
    else if (!std::strcmp(path, "empty.txt"))
    {
        source->location = "/empty.txt";
    }
    else
    {
        return FVM_NOT_FOUND;
    }
    return FVM_OK;
}


/* EN: Model a mounted stream that yields a metadata wait and one wait per read.
 * RU: Смоделировать поток VFS с ожиданием метаданных и каждого чтения. */
struct ServiceLease
{
    unsigned *released; /* Counter owned by verify until the context is destroyed. */
    size_t offset;      /* Next valid byte offset. */
    bool waiting;       /* The next query at this position returns PENDING. */
};


/* EN: Confirm the payload length on the second poll. RU: Подтвердить длину вторым опросом. */
FVM_Result service_size(void *opaque, size_t *size)
{
    ServiceLease &lease = *static_cast<ServiceLease *>(opaque);
    if (lease.waiting)
    {
        lease.waiting = false;
        return FVM_SWF_STREAM_PENDING;
    }
    lease.waiting = true;
    *size = 4;
    return FVM_OK;
}


/* EN: Deliver two acknowledged bytes, checking the exact requested extent.
 * RU: Выдать два подтверждённых байта и проверить запрошенный размер. */
FVM_Result service_chunk(void *opaque, size_t offset, void *bytes, size_t capacity, size_t *used)
{
    ServiceLease &lease = *static_cast<ServiceLease *>(opaque);
    static const unsigned char body[] = {16, 2, 3, 4};
    if (offset != lease.offset || offset >= sizeof(body) || capacity != sizeof(body) - offset)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (lease.waiting)
    {
        lease.waiting = false;
        return FVM_SWF_STREAM_PENDING;
    }
    std::memcpy(bytes, body + offset, 2);
    *used = 2;
    lease.offset += 2;
    lease.waiting = true;
    return FVM_OK;
}


/* EN: Count retirement of each issued lease. RU: Посчитать завершение каждого потока. */
void service_release(void *opaque)
{
    ServiceLease *lease = static_cast<ServiceLease *>(opaque);
    ++*lease->released;
    delete lease;
}


/* EN: Stream the payload and fall back to the buffered reader for other references.
 * RU: Открыть поток для payload, для остальных файлов выбрать полный буфер. */
FVM_Result service_stream(const char *, const char *path, FVM_SWFLibraryStream *source, void *opaque)
{
    if (std::strcmp(path, "payload.bin"))
    {
        return FVM_UNSUPPORTED;
    }
    ServiceLease *lease = new (std::nothrow) ServiceLease;
    if (!lease)
    {
        return FVM_OUT_OF_MEMORY;
    }
    lease->released = static_cast<unsigned *>(opaque);
    lease->offset = 0;
    lease->waiting = true;
    source->location = "/payload.bin";
    source->poll_size = service_size;
    source->read = service_chunk;
    source->release = service_release;
    source->state = lease;
    return FVM_OK;
}


/* EN: Capture the fixture's response-free host request, including method and URL.
 * RU: Перехватить запрос проверки к хосту, включая метод и URL. */
FVM_Result service_request(FVM_Context *, FVM_Object *, const FVM_AVM1DataRequestInfo *request,
                           unsigned long serial, void *count)
{
    const char expected[] = "missing.txt";
    if (!serial || request->method != FVM_AVM1_DATA_GET || request->body_size ||
        request->url_size != sizeof(expected) - 1 || std::memcmp(request->url, expected, sizeof(expected) - 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    ++*static_cast<unsigned int *>(count);
    return FVM_OK;
}
