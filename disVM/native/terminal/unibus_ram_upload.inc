/* Copyright (c) 2026 bhgv
 * EN: Accept named file uploads on private Styx fids and expose completed RAM files.
 * RU: Принимать именованные файлы по отдельным fid Styx и показывать полные файлы в памяти.
 */

typedef struct RamUploadFid
{
    DVM_Provider *root;                   /* Borrowed session provider through fid destruction. */
    DvmRamFile *entry;                    /* Owned unpublished reservation, NULL after commit. */
    UploadBuffer buffer;                 /* Owned growing byte prefix, no host file. */
    char name[STYX_RAM_NAME_LIMIT + 1];   /* Copied complete destination component. */
} RamUploadFid;


/* EN: Drop an interrupted upload and its reserved basename.
 * RU: Освободить прерванную загрузку и зарезервированное имя. */
static void close_ram_upload(void *state)
{
    RamUploadFid *fid = state;
    dvm_ram_cancel(fid->root, fid->entry);
    free(fid->buffer.bytes);
    free(fid);
}


/* EN: Admit an independent write-only cursor for one file upload.
 * RU: Открыть отдельный курсор только для записи одного файла. */
static char *open_ram_upload(int mode)
{
    if (mode != OWRITE || !current->ram_files)
    {
        return Eperm;
    }
    RamUploadFid *fid = calloc(1, sizeof(*fid));
    if (!fid)
    {
        return Enomem;
    }
    fid->root = current->ram_files;
    if (styxsetauxowned(&current->server, fid, close_ram_upload) < 0)
    {
        close_ram_upload(fid);
        return Eperm;
    }
    return nil;
}


/* EN: Admit one complete header at offset zero and reserve its exact UTF-8 name.
 * RU: Принять полный заголовок с нулевого смещения и зарезервировать точное имя UTF-8. */
static char *ram_upload_header(RamUploadFid *fid, const unsigned char *bytes, size_t count, vlong offset)
{
    if (offset || count <= STYX_RAM_HEADER || count > STYX_RAM_HEADER + STYX_RAM_NAME_LIMIT)
    {
        return Ebadarg;
    }
    size_t length = (size_t)bytes[8] * 256 + bytes[9];
    if (length != count - STYX_RAM_HEADER || memchr(bytes + STYX_RAM_HEADER, 0, length) ||
        fvm_utf8_validate((const char *)bytes + STYX_RAM_HEADER, length, NULL) != FVM_UTF8_OK)
    {
        return Ebadarg;
    }
    memcpy(fid->name, bytes + STYX_RAM_HEADER, length);
    fid->name[length] = 0;
    if (!styxfileuploadname(fid->name) || !upload_size(&fid->buffer, bytes, 8, count, 1))
    {
        return Ebadarg;
    }
    fid->entry = dvm_ram_reserve(fid->root, fid->name);
    return fid->entry ? nil : Eperm;
}


/* EN: Make both namespace views visible before acknowledging the final write.
 * RU: Сделать файл видимым в обоих пространствах до подтверждения завершающей записи. */
static char *publish_ram_upload(RamUploadFid *fid)
{
    Path qid = current->next_ram_file;
    Styxfile *node = qid != (Path)-1 ? styxaddfile(&current->server, RAM_DIRECTORY, qid,
        fid->name, dvm_ram_file_mode(fid->name), "unibus") : NULL;
    if (!node)
    {
        return Eperm;
    }
    node->d.length = fid->buffer.size;
    current->next_ram_file++;
    dvm_ram_publish(fid->root, fid->entry, fid->buffer.bytes, fid->buffer.size);
    fid->entry = NULL;
    fid->buffer.bytes = NULL;
    return nil;
}


/* EN: Stage the acknowledged byte prefix. Empty files commit on their header.
 * RU: Принимать подтверждённый префикс байтов. Пустой файл публикуется по заголовку. */
static char *write_ram_upload(const char *bytes, size_t count, vlong offset)
{
    RamUploadFid *fid = styxgetaux(&current->server);
    if (!fid || offset < 0)
    {
        return Ebadarg;
    }
    UploadBuffer *buffer = &fid->buffer;
    if (!buffer->header)
    {
        char *error = ram_upload_header(fid, (const unsigned char *)bytes, count, offset);
        if (error || buffer->size)
        {
            return error;
        }
        return publish_ram_upload(fid);
    }
    if (!fid->entry)
    {
        return Eperm;
    }
    char *error = upload_copy(buffer, bytes, count, offset);
    if (error)
    {
        return error;
    }
    if (count == buffer->size - buffer->used)
    {
        return publish_ram_upload(fid);
    }
    buffer->used += count;
    return nil;
}


/* EN: Borrow the static Styx metadata for a published RAM basename.
 * RU: Заимствовать метаданные Styx опубликованного имени из каталога RAM. */
static Styxfile *ram_node(Path qid)
{
    return qid >= FIRST_RAM_FILE && qid < current->next_ram_file ?
        styxfindfile(&current->server, qid) : NULL;
}


/* EN: Open the same file the receiving VM reads from its local RAM mount.
 * RU: Открыть тот же файл, который принимающая VM читает из своего маунта RAM. */
static char *open_ram_file(Styxfile *node, int mode)
{
    StyxBacking *backing = mode == OREAD ? styxwalknode(current->ram_tree, node->d.name) : NULL;
    StyxOpen *reader = backing ? styxfileopen(backing, mode) : NULL;
    styxbackingfree(backing);
    if (!reader || styxsetauxowned(&current->server, reader, styxfileclose) < 0)
    {
        styxfileclose(reader);
        return Eperm;
    }
    return nil;
}


/* EN: Acknowledge one read or return a Styx error. The fid owns its cursor.
 * RU: Подтвердить одно чтение либо вернуть ошибку Styx. Fid владеет курсором. */
static char *read_ram_file(char *bytes, ulong *count, vlong offset)
{
    if (offset < 0)
    {
        return Ebadarg;
    }
    StyxTransfer result;
    styxfileread(styxgetaux(&current->server), offset, bytes, *count, &result);
    if (!result.success || !result.confirmed || result.uncertain || result.count > *count)
    {
        return Ebadarg;
    }
    *count = result.count;
    return nil;
}


/* EN: Retain the host's exact provider and publish the directory and its upload node.
 * RU: Удержать точный провайдер хоста и опубликовать каталог и точку загрузки. */
static int export_ram_files(StyxUnibusServer *server, DVM_Provider *root)
{
    if (!root)
    {
        return 1;
    }
    if (!dvm_provider_retain(root))
    {
        return 0;
    }
    server->ram_files = root;
    server->ram_tree = styxtree(root);
    server->next_ram_file = FIRST_RAM_FILE;
    return server->ram_tree &&
        styxadddir(&server->server, Qroot, RAM_DIRECTORY, STYX_RAM_FILES, 0555, "unibus") &&
        styxaddfile(&server->server, RAM_DIRECTORY, RAM_UPLOAD, STYX_RAM_UPLOAD, 0222, "unibus");
}


/* EN: Drop the session's RAM provider pins after all fids have closed.
 * RU: Снять ссылки сессии на провайдер RAM после закрытия всех fid. */
static void free_ram_files(StyxUnibusServer *server)
{
    styxbackingfree(server->ram_tree);
    dvm_provider_release(server->ram_files);
}
