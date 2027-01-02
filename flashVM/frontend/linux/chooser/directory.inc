/* Copyright (c) 2026 bhgv
 * EN: Local file model for FileWindow. RU: Локальная модель файлов для FileWindow.
 */

/* EN: Reject line breaks and malformed or truncated input before displaying it.
 * RU: Отказаться от переводов строк, повреждённых и усечённых имён до показа. */
static int printable(const char *text, size_t size)
{
    size_t i;
    for (i = 0; i < size; ++i)
    {
        if ((unsigned char)text[i] < ' ' || text[i] == 127)
        {
            return 0;
        }
    }
    return fvm_utf8_validate(text, size, 0) == FVM_UTF8_OK;
}


/* EN: Return the final basename of a relative path, excluding folder suffix.
 * RU: Вернуть имя последнего компонента относительного пути. */
static const char *row_type(const FileRow *row)
{
    const char *leaf = strrchr(row->name, '/');
    const char *extension;
    if (row->folder)
    {
        return "";
    }
    leaf = leaf ? leaf + 1 : row->name;
    extension = strrchr(leaf, '.');
    return extension && extension != leaf ? extension + 1 : "";
}


/* EN: Compare directory group, selected field and a deterministic name tie.
 * RU: Сравнить группу каталога, поле и однозначный порядок при равенстве. */
static int compare_field(const FileRow *a, const FileRow *b, unsigned int field, int reverse)
{
    int order = 0;
    if (a->folder != b->folder)
    {
        return b->folder - a->folder;
    }
    if (field == 1)
    {
        order = strcmp(row_type(a), row_type(b));
    }
    else if (field == 2)
    {
        order = a->size < b->size ? -1 : a->size > b->size;
    }
    else if (field == 3)
    {
        order = a->modified < b->modified ? -1 : a->modified > b->modified;
    }
    if (!order)
    {
        order = strcmp(a->name, b->name);
    }
    return reverse ? (order < 0 ? 1 : order > 0 ? -1 : 0) : order;
}


/* EN: Use fixed comparators, avoiding mutable process-global sort state.
 * RU: Использовать отдельные компараторы без глобального состояния сортировки. */
#define ROW_CMP(name, field, reverse) \
static int name(const void *a, const void *b) \
{ \
    return compare_field((const FileRow *)a, (const FileRow *)b, field, reverse); \
}
ROW_CMP(by_name, 0, 0)
ROW_CMP(by_name_reverse, 0, 1)
ROW_CMP(by_type, 1, 0)
ROW_CMP(by_type_reverse, 1, 1)
ROW_CMP(by_size, 2, 0)
ROW_CMP(by_size_reverse, 2, 1)
ROW_CMP(by_date, 3, 0)
ROW_CMP(by_date_reverse, 3, 1)
#undef ROW_CMP


/* EN: Reorder owned entries without changing their marked identity.
 * RU: Переставить записи с сохранением их собственных отметок. */
static void sort_rows(FVM_FileWindow *panel)
{
    static int (*const comparators[8])(const void *, const void *) = {
        by_name, by_name_reverse, by_type, by_type_reverse,
        by_size, by_size_reverse, by_date, by_date_reverse
    };
    qsort(panel->rows, panel->count, sizeof(FileRow), comparators[2U * panel->sort + panel->descending]);
    panel->first = 0;
    panel->cursor = -1;
}


/* EN: Application filters affect display only; user mask is independent.
 * RU: Фильтры приложения только для выдачи; пользовательская маска независима. */
static int matches(const FVM_FileWindow *panel, const char *name, int *partial)
{
    unsigned int i;
    for (i = 0; i < panel->filter_count; ++i)
    {
        char patterns[FVM_FILE_CHOOSER_PATTERNS];
        char *state = 0, *part;
        strcpy(patterns, panel->filters[i].patterns);
        for (part = strtok_r(patterns, ";", &state); part; part = strtok_r(0, ";", &state))
        {
            if (glob_matches_checked(part, name, 0, partial))
            {
                return 1;
            }
        }
    }
    return !panel->filter_count;
}


/* EN: The address glob only descends into directory prefixes that match its
 * first depth+1 components. Brace alternatives are within a component.
 * RU: Адресный шаблон спускается по совпавшим компонентам пути; варианты
 * в фигурных скобках относятся к одному компоненту. */
static int address_descends(const char *pattern, const char *relative, unsigned int depth, int *partial)
{
    const char *end = pattern;
    unsigned int i;
    char prefix[PATH_CAP];
    size_t count;
    if (!pattern[0])
    {
        return 0;
    }
    for (i = 0; i <= depth; ++i)
    {
        end = strchr(end, '/');
        if (!end)
        {
            return 0;
        }
        if (i < depth)
        {
            ++end;
        }
    }
    count = (size_t)(end - pattern);
    memcpy(prefix, pattern, count);
    prefix[count] = 0;
    return glob_matches_checked(prefix, relative, 1, partial);
}


/* EN: Traverse a borrowed directory stream with one shared visit budget.
 * Do not follow listed symlinks, including if replaced between stat and open.
 * RU: Обход заимствованного каталога с общим бюджетом; не следовать ссылкам
 * даже при подмене между stat и open. */
static void scan_rows(FVM_FileWindow *panel, DIR *stream, const char *prefix,
    unsigned int depth, unsigned int *scanned, int *partial)
{
    struct dirent *entry;
    while (*scanned < MAX_SCANNED && panel->count < MAX_ENTRIES && (entry = readdir(stream)) != 0)
    {
        struct stat st;
        char relative[PATH_CAP];
        size_t length = strlen(prefix), size = strlen(entry->d_name);
        int folder, found;
        ++*scanned;
        if (entry->d_name[0] == '.' || size > FVM_FILE_NAME_BYTES ||
            !printable(entry->d_name, size) || strpbrk(entry->d_name, "\\:") ||
            strlen(panel->directory) + length + size + 2U > PATH_CAP ||
            fstatat(dirfd(stream), entry->d_name, &st, AT_SYMLINK_NOFOLLOW))
        {
            continue;
        }
        folder = S_ISDIR(st.st_mode);
        if (!folder && !S_ISREG(st.st_mode))
        {
            continue;
        }
        strcpy(relative, prefix);
        strcat(relative, entry->d_name);
        found = (!panel->address_mask[0] || glob_matches_checked(panel->address_mask, relative, 1, partial)) &&
            (folder && !panel->recursive ? 1 : (!panel->mask[0] || glob_matches_checked(panel->mask, entry->d_name, 0, partial))) &&
            (folder || matches(panel, entry->d_name, partial));
        if (found)
        {
            FileRow *row = panel->rows + panel->count++;
            row->folder = folder;
            row->marked = 0;
            row->size = !folder && st.st_size >= 0 ? (uint64_t)st.st_size : 0;
            row->modified = st.st_mtime;
            strcpy(row->name, relative);
            if (folder)
            {
                strcat(row->name, "/");
            }
        }
        if (folder && (panel->recursive || address_descends(panel->address_mask, relative, depth, partial)))
        {
            int fd;
            DIR *sub;
            if (depth >= MAX_DEPTH)
            {
                *partial = 1;
                continue;
            }
            fd = openat(dirfd(stream), entry->d_name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
            if (fd < 0)
            {
                *partial = 1;
                continue;
            }
            sub = fdopendir(fd);
            if (!sub)
            {
                close(fd);
                *partial = 1;
                continue;
            }
            strcat(relative, "/");
            scan_rows(panel, sub, relative, depth + 1, scanned, partial);
            closedir(sub);
        }
    }
    if (panel->count >= MAX_ENTRIES || *scanned >= MAX_SCANNED)
    {
        *partial = 1;
    }
}


/* EN: Read a new bounded snapshot, preserving the old one if opening fails.
 * RU: Прочитать ограниченный снимок; при отказе открытия оставить прежний. */
static int browse(FVM_FileWindow *panel, const char *directory)
{
    DIR *stream;
    unsigned int scanned = 0;
    int partial = 0;
    char base[PATH_CAP];
    size_t length = strlen(directory);
    if (!length || length + 2U >= sizeof(base) || directory[0] != '/' ||
        !printable(directory, length) || !(stream = opendir(directory)))
    {
        strcpy(panel->note, panel->russian ? "Каталог недоступен" : "Cannot open directory");
        return 0;
    }
    strcpy(base, directory);
    if (base[length - 1] != '/')
    {
        strcpy(base + length, "/");
    }
    strcpy(panel->directory, base);
    strcpy(panel->path, base);
    if (panel->suggestion && strlen(base) + strlen(panel->suggestion) < PATH_CAP)
    {
        strcat(panel->path, panel->suggestion);
    }
    panel->count = panel->marked = panel->first = 0;
    scan_rows(panel, stream, "", 0, &scanned, &partial);
    closedir(stream);
    sort_rows(panel);
    snprintf(panel->note, sizeof(panel->note), partial ?
        (panel->russian ? "Неполная выдача: %u" : "Partial results: %u") :
        (panel->russian ? "Найдено: %u" : "Entries: %u"), panel->count);
    return 1;
}


/* EN: Enter a literal folder, or search a glob relative to its longest literal
 * directory prefix. Never approve a pattern as a filename.
 * RU: Войти в каталог либо искать шаблон от длиннейшего буквального префикса.
 * Никогда не выдавать шаблон как имя файла. */
static int navigate(FVM_FileWindow *panel)
{
    char input[PATH_CAP], old[PATH_CAP], *wild, *slash;
    int result;
    struct stat status;
    strcpy(input, panel->path);
    strcpy(old, panel->address_mask);
    if (input[0] != '/')
    {
        strcpy(panel->note, panel->russian ? "Нужен абсолютный путь" : "Enter an absolute path");
        return 0;
    }
    wild = !lstat(input, &status) && S_ISDIR(status.st_mode) ? 0 : strpbrk(input, "*?[{");
    panel->address_mask[0] = 0;
    if (wild)
    {
        slash = wild;
        while (slash > input && slash[-1] != '/')
        {
            --slash;
        }
        strcpy(panel->address_mask, slash);
        *slash = 0;
    }
    result = browse(panel, input);
    if (!result)
    {
        strcpy(panel->address_mask, old);
    }
    else if (wild)
    {
        snprintf(panel->path, sizeof(panel->path), "%s%s", panel->directory, panel->address_mask);
    }
    return result;
}


/* EN: Drop native paths without entering either VM. RU: Удалить пути без входа в VM. */
void fvm_file_window_free(FVM_FilePaths *paths)
{
    while (paths)
    {
        FVM_FilePaths *next = paths->next;
        free(paths->file);
        free(paths);
        paths = next;
    }
}


/* EN: Transfer ownership once. RU: Однократно передать владение. */
FVM_FilePaths *fvm_file_window_take(FVM_FileWindow *panel)
{
    FVM_FilePaths *paths = panel->paths;
    panel->paths = 0;
    return paths;
}


/* EN: Prepare an owned path, never a partial grant.
 * RU: Подготовить копию пути без частичного разрешения. */
static int add_path(FVM_FilePaths **slot, const char *path)
{
    *slot = (FVM_FilePaths *)calloc(1, sizeof(**slot));
    return *slot && ((*slot)->file = strdup(path)) != 0;
}


/* EN: Confirm one path or the marked set. A directory only changes the page.
 * RU: Принять один путь или набор отметок. Каталог только меняет страницу. */
static void submit(FVM_FileWindow *panel)
{
    struct stat status;
    unsigned int i;
    FVM_FilePaths **tail = &panel->paths;
    if (panel->authority)
    {
        panel->state = APPROVE;
        return;
    }
    if (panel->marked)
    {
        for (i = 0; i < panel->count; ++i)
        {
            if (panel->rows[i].marked)
            {
                char path[PATH_CAP];
                strcpy(path, panel->directory);
                strcat(path, panel->rows[i].name);
                if (!add_path(tail, path))
                {
                    panel->state = DISMISS;
                    return;
                }
                tail = &(*tail)->next;
            }
        }
    }
    else
    {
        int exists;
        if (panel->path[0] != '/')
        {
            strcpy(panel->note, panel->russian ? "Нужен абсолютный путь" : "Enter an absolute path");
            return;
        }
        exists = !lstat(panel->path, &status);
        if ((!exists && strpbrk(panel->path, "*?[{")) || (exists && S_ISDIR(status.st_mode)))
        {
            navigate(panel);
            return;
        }
        if (panel->save ? exists : (!exists || !S_ISREG(status.st_mode)))
        {
            strcpy(panel->note, panel->save ? (panel->russian ? "Имя занято" : "Choose a new name") :
                (panel->russian ? "Выберите обычный файл" : "Choose a regular file"));
            return;
        }
        if (!add_path(tail, panel->path))
        {
            panel->state = DISMISS;
            return;
        }
    }
    panel->state = APPROVE;
}
