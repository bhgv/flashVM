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


/* EN: Directories first, then stable byte order. RU: Каталоги первыми, затем порядок байтов. */
static int compare_rows(const void *a, const void *b)
{
    const FileRow *left = (const FileRow *)a;
    const FileRow *right = (const FileRow *)b;
    return left->folder == right->folder ? strcmp(left->name, right->name) : right->folder - left->folder;
}


/* EN: Filters affect the listing only. The grant layer still verifies the selected file.
 * RU: Фильтры меняют список. Выбранный файл проверяется при выдаче разрешения. */
static int matches(const FVM_FileWindow *panel, const char *name)
{
    unsigned int i;
    for (i = 0; i < panel->filter_count; ++i)
    {
        char patterns[FVM_FILE_CHOOSER_PATTERNS];
        char *state = 0, *part;
        strcpy(patterns, panel->filters[i].patterns);
        for (part = strtok_r(patterns, ";", &state); part; part = strtok_r(0, ";", &state))
        {
            if (!fnmatch(part, name, 0))
            {
                return 1;
            }
        }
    }
    return !panel->filter_count;
}


/* EN: Keep the old page on failure. Never follow a listed symlink.
 * RU: При ошибке оставить прежнюю страницу. Не переходить по ссылкам списка. */
static void browse(FVM_FileWindow *panel, const char *directory)
{
    DIR *stream;
    struct dirent *entry;
    unsigned int scanned = 0;
    char base[PATH_CAP];
    size_t length = strlen(directory);
    if (!length || length + 1U + FVM_FILE_NAME_BYTES >= sizeof(base) || directory[0] != '/' ||
        !printable(directory, length) || !(stream = opendir(directory)))
    {
        strcpy(panel->note, panel->russian ? "Каталог недоступен" : "Cannot open directory");
        return;
    }
    strcpy(base, directory);
    if (base[length - 1] != '/')
    {
        strcpy(base + length, "/");
    }
    strcpy(panel->directory, base);
    strcpy(panel->path, base);
    if (panel->suggestion)
    {
        strcat(panel->path, panel->suggestion);
    }
    panel->count = panel->marked = panel->first = 0;
    while (panel->count < MAX_ENTRIES && scanned < MAX_SCANNED && (entry = readdir(stream)) != 0)
    {
        struct stat st;
        FileRow *row = panel->rows + panel->count;
        const size_t size = strlen(entry->d_name);
        ++scanned;
        if (entry->d_name[0] == '.' || size > FVM_FILE_NAME_BYTES ||
            !printable(entry->d_name, size) || strpbrk(entry->d_name, "\\:") ||
            fstatat(dirfd(stream), entry->d_name, &st, AT_SYMLINK_NOFOLLOW))
        {
            continue;
        }
        row->folder = S_ISDIR(st.st_mode);
        if (!row->folder && (!S_ISREG(st.st_mode) || !matches(panel, entry->d_name)))
        {
            continue;
        }
        row->marked = 0;
        strcpy(row->name, entry->d_name);
        if (row->folder)
        {
            strcat(row->name, "/");
        }
        ++panel->count;
    }
    closedir(stream);
    qsort(panel->rows, panel->count, sizeof(FileRow), compare_rows);
    if (panel->count == MAX_ENTRIES || scanned == MAX_SCANNED)
    {
        strcpy(panel->note, panel->russian ? "Часть каталога. Ctrl+L для пути" : "Partial list. Ctrl+L for full path");
    }
    else
    {
        strcpy(panel->note, panel->russian ? "Ctrl+L — новый путь. Enter — выбрать. Esc — отмена." :
            "Ctrl+L for a new path. Enter to select. Esc to cancel.");
    }
}


/* EN: Drop native paths without entering either VM. RU: Удалить пути без входа в VM. */
void fvm_file_window_free(FVM_GtkFilePaths *paths)
{
    while (paths)
    {
        FVM_GtkFilePaths *next = paths->next;
        free(paths->file);
        free(paths);
        paths = next;
    }
}


/* EN: Transfer ownership once. RU: Однократно передать владение. */
FVM_GtkFilePaths *fvm_file_window_take(FVM_FileWindow *panel)
{
    FVM_GtkFilePaths *paths = panel->paths;
    panel->paths = 0;
    return paths;
}


/* EN: Prepare an owned path, never a partial grant.
 * RU: Подготовить копию пути без частичного разрешения. */
static int add_path(FVM_GtkFilePaths **slot, const char *path)
{
    *slot = (FVM_GtkFilePaths *)calloc(1, sizeof(**slot));
    return *slot && ((*slot)->file = strdup(path)) != 0;
}


/* EN: Confirm one path or the marked set. A directory only changes the page.
 * RU: Принять один путь или набор отметок. Каталог только меняет страницу. */
static void submit(FVM_FileWindow *panel)
{
    struct stat status;
    unsigned int i;
    FVM_GtkFilePaths **tail = &panel->paths;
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
        const int exists = !lstat(panel->path, &status);
        if (panel->path[0] != '/')
        {
            strcpy(panel->note, panel->russian ? "Нужен абсолютный путь" : "Enter an absolute path");
            return;
        }
        if (exists && S_ISDIR(status.st_mode))
        {
            browse(panel, panel->path);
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
