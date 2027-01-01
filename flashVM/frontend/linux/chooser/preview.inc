/* Copyright (c) 2027 bhgv
 * EN: Feed visible images exclusively to the private chooser.
 * RU: Передавать видимые изображения только изолированному диалогу.
 */
#ifdef FVM_HAS_IMAGE_CODECS
#include <errno.h>


/* EN: Reopen a snapshot row component by component. A link substituted
 * during browsing must never redirect the read, even in a subdirectory.
 * RU: Открыть путь из снимка по компонентам. Не следовать по ссылке,
 * подставленной после обхода даже в промежуточный каталог. */
static int preview_open(const FVM_FileWindow *panel, const FileRow *row)
{
    char path[ENTRY_CAP];
    char *part = path;
    int fd = open(panel->directory, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    struct stat status;
    strcpy(path, row->name);
    while (fd >= 0)
    {
        char *slash = strchr(part, '/');
        int flags = O_RDONLY | O_CLOEXEC | O_NOFOLLOW | (slash ? O_DIRECTORY : O_NONBLOCK);
        int next;
        if (slash)
        {
            *slash = 0;
        }
        next = *part && strcmp(part, ".") && strcmp(part, "..") ? openat(fd, part, flags) : -1;
        close(fd);
        fd = next;
        if (!slash)
        {
            break;
        }
        part = slash + 1;
    }
    if (fd >= 0 && (fstat(fd, &status) || !S_ISREG(status.st_mode) ||
        (uint64_t)status.st_size != row->size || status.st_mtime != row->modified))
    {
        close(fd);
        return -1;
    }
    return fd;
}


/* [GC:] EN: The trusted callback borrows the text synchronously. A failed
 * read or decode leaves the generic file icon and selection intact.
 * RU: Текст заимствуется на время доверенного вызова. Ошибка чтения
 * или декодирования оставляет значок файла и выделение на месте. */
static void preview_send(FVM_FileWindow *panel, const FileRow *row, unsigned int slot)
{
    int fd = preview_open(panel, row);
    size_t size = (size_t)row->size;
    size_t capacity = (size + 2U) / 3U * 4U;
    size_t used = 0, written = 0;
    char *bytes;
    char *text;
    FVM_Value args[2], out;
    if (fd < 0)
    {
        return;
    }
    bytes = (char *)malloc(size + capacity + 1U);
    if (!bytes)
    {
        close(fd);
        return;
    }
    while (used < size)
    {
        ssize_t got = read(fd, bytes + used, size - used);
        if (got < 0 && errno == EINTR)
        {
            continue;
        }
        if (got <= 0)
        {
            break;
        }
        used += (size_t)got;
    }
    close(fd);
    text = bytes + size;
    if (used == size && fvm_binary_text_encode(FVM_BINARY_TEXT_BASE64, bytes, size,
        text, capacity, &written) == FVM_OK)
    {
        text[written] = 0;
        fvm_value_number(args, (double)slot);
        if (fvm_value_string_bytes(args + 1, text, written) == FVM_OK &&
            fvm_avm1_external_invoke(panel->context, "preview", 2, args, &out) == FVM_OK)
        {
            panel->dirty = 1;
        }
    }
    free(bytes);
}


/* EN: Attempt one bounded file per idle turn, only on the current icon page.
 * RU: За свободный такт пробовать один небольшой файл текущей страницы значков. */
static void preview_turn(FVM_FileWindow *panel)
{
    while (panel->next_preview < panel->page_rows && panel->first + panel->next_preview < panel->count)
    {
        unsigned int slot = panel->next_preview++;
        const FileRow *row = panel->rows + panel->first + slot;
        const char *type = row_type(row);
        if (!row->folder && row->size && row->size <= 196608U &&
            (!strcasecmp(type, "png") || !strcasecmp(type, "gif") ||
            !strcasecmp(type, "jpg") || !strcasecmp(type, "jpeg")))
        {
            preview_send(panel, row, slot);
            return;
        }
    }
}
#endif
