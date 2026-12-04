/* Copyright (c) 2026 bhgv
 * EN: Create the Rock Ridge fixture from test-only source files.
 * RU: Создать образ Rock Ridge из тестовых файлов.
 */
#include <archive.h>
#include <archive_entry.h>
#include <locale.h>
#include <stdio.h>
#include <sys/stat.h>


/* EN: Add a local path to writer using the same UTF-8 entry name. Return success.
 * RU: Добавить локальный файл в writer с тем же именем UTF-8. Вернуть успех. */
static int write_file(struct archive *writer, const char *path)
{
    struct stat info;
    FILE *source = fopen(path, "rb");
    if (!source)
    {
        return 0;
    }
    struct archive_entry *entry = archive_entry_new();
    int ok = entry && stat(path, &info) == 0;
    if (ok)
    {
        archive_entry_set_pathname(entry, path);
        archive_entry_set_size(entry, info.st_size);
        archive_entry_set_filetype(entry, AE_IFREG);
        archive_entry_set_perm(entry, 0644);
        ok = archive_write_header(writer, entry) == ARCHIVE_OK;
    }
    char bytes[16384];
    size_t count;
    while (ok && (count = fread(bytes, 1, sizeof(bytes), source)) != 0)
    {
        ok = archive_write_data(writer, bytes, count) == (la_ssize_t)count;
    }
    ok = ok && !ferror(source);
    if (entry)
    {
        archive_entry_free(entry);
    }
    fclose(source);
    return ok;
}


/* EN: Write argv[1] from the paths in argv[2..argc). Return nonzero on error.
 * RU: Записать argv[1] из файлов argv[2..argc). Вернуть ненулевой код при ошибке. */
int main(int argc, char **argv)
{
    if (argc < 3 || (!setlocale(LC_CTYPE, "C.UTF-8") && !setlocale(LC_CTYPE, "en_US.UTF-8")))
    {
        return 1;
    }
    struct archive *writer = archive_write_new();
    if (!writer)
    {
        return 1;
    }
    int ok = archive_write_set_format_iso9660(writer) == ARCHIVE_OK &&
        archive_write_open_filename(writer, argv[1]) == ARCHIVE_OK;
    for (int i = 2; ok && i < argc; i++)
    {
        ok = write_file(writer, argv[i]);
    }
    if (!ok)
    {
        const char *error = archive_error_string(writer);
        fprintf(stderr, "Cannot write ISO fixture: %s\n", error ? error : "input error");
    }
    int status = archive_write_free(writer);
    return !ok || status != ARCHIVE_OK;
}
