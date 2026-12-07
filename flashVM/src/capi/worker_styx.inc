/* Copyright (c) 2026 bhgv
 * EN: Read an anonymous worker record through the Inferno Styx codec.
 * RU: Прочитать безымянную запись рабочего потока через кодек Styx Inferno.
 */

static const unsigned int worker_styx_msize = 8192; /* Local endpoint's fixed maximum message size. */
static const unsigned int worker_styx_fid = 1;      /* The only already-open fid of this private endpoint. */


/* EN: Serve one encoded Tread on the private fid, returning one encoded Rread.
 * The record is immutable. No lookup, mount, VM callback or socket is needed.
 * RU: Обслужить кодированный Tread на частном fid и выдать кодированный Rread.
 * Запись неизменяема. Поиск пути, монтирование, вызов ВМ и сокет не нужны. */
static unsigned int serve_worker_read(const FVM_WorkerRecord &record, unsigned char *request,
    unsigned int request_size, unsigned char *reply, unsigned int reply_capacity)
{
    Fcall call = {};
    if (!request_size || convM2S(request, request_size, &call) != request_size || call.type != Tread ||
        call.fid != worker_styx_fid || call.offset < 0 ||
        static_cast<uvlong>(call.offset) > record.size || call.count > worker_styx_msize - IOHDRSZ)
    {
        return 0;
    }
    const size_t offset = static_cast<size_t>(call.offset);
    const size_t remaining = record.size - offset;
    call.type = Rread;
    if (call.count > remaining)
    {
        call.count = static_cast<u32int>(remaining);
    }
    call.data = reinterpret_cast<char *>(record.wire + offset);
    return convS2M(&call, reply, reply_capacity);
}


/* EN: Pull a complete UniBus frame through bounded Styx reads from the private endpoint.
 * Return a newly allocated buffer that owns no VM references.
 * RU: Прочитать кадр UniBus ограниченными запросами Styx с частного конца.
 * Вернуть отдельный буфер без ссылок на объекты ВМ. */
static FVM_Result receive_worker_styx(const FVM_WorkerRecord &record, unsigned char **out)
{
    unsigned char request[IOHDRSZ], reply[worker_styx_msize];
    unsigned char *bytes = static_cast<unsigned char *>(std::malloc(record.size));
    if (!bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    size_t offset = 0;
    while (offset < record.size)
    {
        const size_t remaining = record.size - offset;
        const u32int count = static_cast<u32int>(remaining < worker_styx_msize - IOHDRSZ
            ? remaining : worker_styx_msize - IOHDRSZ);
        Fcall read = {}, result = {};
        read.type = Tread;
        read.tag = 1; /* One request at a time on the private endpoint. */
        read.fid = worker_styx_fid;
        read.offset = static_cast<vlong>(offset);
        read.count = count;
        const unsigned int request_size = convS2M(&read, request, sizeof(request));
        const unsigned int reply_size = serve_worker_read(record, request, request_size, reply, sizeof(reply));
        if (!reply_size || convM2S(reply, reply_size, &result) != reply_size ||
            result.type != Rread || result.tag != read.tag || result.count != count)
        {
            std::free(bytes);
            return FVM_ERROR;
        }
        std::memcpy(bytes + offset, result.data, result.count);
        offset += result.count;
    }
    *out = bytes;
    return FVM_OK;
}
