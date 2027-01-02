/* Copyright (c) 2026 bhgv
 * EN: FileWindow's private ExternalInterface protocol.
 * RU: Закрытый протокол ExternalInterface для FileWindow.
 */

/* EN: Clear all marks before switching to manual entry.
 * RU: Перед ручным вводом снять отметки списка. */
static void unmark(FVM_FileWindow *panel)
{
    unsigned int i;
    for (i = 0; i < panel->count; ++i)
    {
        panel->rows[i].marked = 0;
    }
    panel->marked = 0;
}


/* EN: Toggle a visible regular file. Never silently truncate a selection.
 * RU: Переключить видимый обычный файл. Не обрезать выбор молча. */
static void mark(FVM_FileWindow *panel, FileRow *row)
{
    if (row->marked)
    {
        --panel->marked;
    }
    else if (panel->marked == MAX_SELECTION)
    {
        strcpy(panel->note, panel->russian ? "Выбрано 64 файла" : "64 files selected");
        return;
    }
    else
    {
        ++panel->marked;
    }
    row->marked = !row->marked;
    sprintf(panel->note, panel->russian ? "Выбрано файлов: %u" : "Selected files: %u", panel->marked);
}


/* EN: Refresh the current directory and retain the address search expression.
 * RU: Обновить каталог, сохранив выражение адресного поиска. */
static void reload_search(FVM_FileWindow *panel)
{
    if (browse(panel, panel->directory) && panel->address_mask[0])
    {
        snprintf(panel->path, sizeof(panel->path), "%s%s", panel->directory, panel->address_mask);
    }
}


/* EN: Scroll to a clamped first visible index, preserving selection.
 * RU: Прокрутить до допустимого индекса без изменения выбора. */
static void scroll_to(FVM_FileWindow *panel, long requested)
{
    unsigned int last = panel->count > panel->page_rows ? panel->count - panel->page_rows : 0U;
    panel->first = requested < 0 ? 0U : (unsigned long)requested > last ? last : (unsigned int)requested;
}


/* EN: Set the cursor to a checked snapshot index, reveal it and return its row.
 * RU: Установить курсор на допустимую запись, показать и вернуть её. */
static FileRow *select_row(FVM_FileWindow *panel, unsigned int index)
{
    FileRow *row = panel->rows + index;
    panel->cursor = index;
    strcpy(panel->path, panel->directory);
    strcat(panel->path, row->name);
    panel->edit_mask = 0;
    if (index < panel->first)
    {
        scroll_to(panel, index);
    }
    else if (index - panel->first >= panel->page_rows)
    {
        scroll_to(panel, index - panel->page_rows + 1U);
    }
    return row;
}


/* EN: Switch address and mask editing, including UTF-8 scalar deletion.
 * RU: Редактировать адрес или маску, удаляя целый символ UTF-8. */
static void edit_text(FVM_FileWindow *panel, const char *key, const char *value)
{
    char *text = panel->edit_mask ? panel->mask : panel->path;
    size_t capacity = panel->edit_mask ? sizeof(panel->mask) : sizeof(panel->path);
    size_t length = strlen(text);
    if (!strcmp(key, "clear"))
    {
        text[0] = 0;
    }
    else if (!strcmp(key, "back") && length)
    {
        while (--length && ((unsigned char)text[length] & 0xc0U) == 0x80U)
        {
        }
        text[length] = 0;
    }
    else if (!strcmp(key, "text"))
    {
        size_t bytes = strlen(value);
        if (bytes >= capacity - length || !printable(value, bytes))
        {
            strcpy(panel->note, panel->russian ? "Недопустимый ввод" : "Invalid or oversized input");
            return;
        }
        strcat(text, value);
    }
    else
    {
        return;
    }
    unmark(panel);
    panel->cursor = -1;
    if (panel->edit_mask)
    {
        reload_search(panel);
    }
}


/* EN: Return one when the same visible rows can keep their thumbnails.
 * RU: Вернуть единицу, если видимые строки сохраняют свои миниатюры. */
static int edit(FVM_FileWindow *panel, const char *key, const char *value)
{
    unsigned int i;
    char *end;
    long number = strtol(value, &end, 10);
    int valid_number = value[0] && !*end;
    if (!strcmp(key, "cancel"))
    {
        panel->state = DISMISS;
    }
    else if (!strcmp(key, "accept"))
    {
        submit(panel);
    }
    else if (panel->authority)
    {
        return 1;
    }
    else if (!strcmp(key, "focus"))
    {
        panel->edit_mask = !strcmp(value, "mask");
        return 1;
    }
    else if (!strcmp(key, "unfilter"))
    {
        /* EN: Clear both typed patterns, preserving the caller's file filters.
         * RU: Снять обе введённые маски, сохранив фильтры вызывающего приложения. */
        panel->mask[0] = 0;
        panel->address_mask[0] = 0;
        panel->recursive = panel->edit_mask = 0;
        reload_search(panel);
    }
    else if (!strcmp(key, "history"))
    {
        /* EN: Reopen a confirmed literal folder. Its name can contain globs.
         * RU: Снова открыть буквальный путь. В имени возможны символы маски. */
        char previous[PATH_CAP];
        strcpy(previous, panel->address_mask);
        panel->address_mask[0] = 0;
        if (!browse(panel, value))
        {
            strcpy(panel->address_mask, previous);
            return 1;
        }
        panel->edit_mask = 0;
    }
    else if (!strcmp(key, "go"))
    {
        navigate(panel);
    }
    else if (!strcmp(key, "recursive"))
    {
        panel->recursive = !panel->recursive;
        reload_search(panel);
    }
    else if (!strcmp(key, "sort") && valid_number && number >= 0 && number <= 3)
    {
        panel->descending = panel->sort == (unsigned int)number ? !panel->descending : 0;
        panel->sort = (unsigned int)number;
        sort_rows(panel);
    }
    else if (!strcmp(key, "layout") && valid_number && number >= 0 && number <= 2)
    {
        panel->page_rows = number == 0 ? PAGE_ROWS : number == 1 ? MAX_PAGE_ROWS : 24U;
        scroll_to(panel, panel->first);
    }
    else if (!strcmp(key, "cursor") && panel->count)
    {
        unsigned int prior = panel->first;
        long index = panel->cursor < 0 ? (long)prior : panel->cursor;
        if (!strcmp(value, "first"))
        {
            index = 0;
        }
        else if (!strcmp(value, "last"))
        {
            index = panel->count - 1U;
        }
        else if (valid_number && number >= -(long)MAX_ENTRIES && number <= MAX_ENTRIES && panel->cursor >= 0)
        {
            index += number;
        }
        select_row(panel, index < 0 ? 0U : index >= (long)panel->count ? panel->count - 1U : (unsigned int)index);
        return prior == panel->first;
    }
    else if ((!strcmp(key, "row") || !strcmp(key, "openRow")) && valid_number &&
        number >= 0 && number < (long)panel->page_rows)
    {
        i = panel->first + (unsigned int)number;
        if (i < panel->count)
        {
            int current = panel->cursor == (long)i;
            FileRow *row = select_row(panel, i);
            if (!strcmp(key, "openRow"))
            {
                if (!current)
                {
                    return 1;
                }
                if (row->folder)
                {
                    navigate(panel);
                }
                else
                {
                    if (panel->multiple && !row->marked)
                    {
                        mark(panel, row);
                    }
                    submit(panel);
                }
                return 0;
            }
            if (panel->multiple && !row->folder)
            {
                mark(panel, row);
                if (!panel->marked)
                {
                    strcpy(panel->path, panel->directory);
                }
            }
        }
        return 1;
    }
    else if (!strcmp(key, "root"))
    {
        strcpy(panel->path, "/");
        navigate(panel);
    }
    else if (!strcmp(key, "parent") && strlen(panel->directory) > 1)
    {
        strcpy(panel->path, panel->directory);
        panel->path[strlen(panel->path) - 1] = 0;
        strrchr(panel->path, '/')[1] = 0;
        navigate(panel);
    }
    else if (!strcmp(key, "next"))
    {
        scroll_to(panel, (long)panel->first + panel->page_rows);
    }
    else if (!strcmp(key, "previous"))
    {
        scroll_to(panel, (long)panel->first - panel->page_rows);
    }
    else if (!strcmp(key, "scroll") && valid_number && number >= -(long)MAX_ENTRIES && number <= MAX_ENTRIES)
    {
        scroll_to(panel, (long)panel->first + number);
    }
    else if (!strcmp(key, "position") && valid_number && number >= 0 && number <= MAX_ENTRIES)
    {
        scroll_to(panel, number);
    }
    else if (!strcmp(key, "all") && panel->multiple && !panel->edit_mask)
    {
        unmark(panel);
        for (i = panel->first; i < panel->count && i < panel->first + panel->page_rows; ++i)
        {
            if (!panel->rows[i].folder)
            {
                mark(panel, &panel->rows[i]);
            }
        }
        return 1;
    }
    else
    {
        edit_text(panel, key, value);
        return !panel->edit_mask;
    }
    return 0;
}


/* EN: Return a formatted metadata cell, with exact uint64 byte count.
 * RU: Вернуть строку метаданных с точным 64-битным числом байтов. */
static FVM_Result row_cell(FVM_FileWindow *panel, unsigned int index, const char *name, FVM_Value *out)
{
    char *text = panel->cell_text;
    const FileRow *row = panel->rows + (index < panel->count ? index : 0);
    if (!strcmp(name, "marked"))
    {
        int selected = index < panel->count && (row->marked || (long)index == panel->cursor);
        fvm_value_boolean(out, selected);
        return FVM_OK;
    }
    if (!strcmp(name, "folder"))
    {
        fvm_value_boolean(out, index < panel->count && row->folder);
        return FVM_OK;
    }
    if (index >= panel->count)
    {
        return fvm_value_string(out, "");
    }
    if (!strcmp(name, "row"))
    {
        return fvm_value_string(out, row->name);
    }
    if (!strcmp(name, "type"))
    {
        return fvm_value_string(out, row->folder ? (panel->russian ? "Каталог" : "Folder") : row_type(row));
    }
    if (!strcmp(name, "size"))
    {
        if (row->folder)
        {
            return fvm_value_string(out, "");
        }
        snprintf(text, sizeof(panel->cell_text), "%" PRIu64, row->size);
        return fvm_value_string(out, text);
    }
    if (!strcmp(name, "date"))
    {
        struct tm local;
        if (localtime_r(&row->modified, &local) &&
            strftime(text, sizeof(panel->cell_text), "%Y-%m-%d %H:%M", &local))
        {
            return fvm_value_string(out, text);
        }
        return fvm_value_string(out, "");
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN: Only the private VM registers command and preview. Borrow arguments only
 * during the callback. Never forward a script method to the application VM.
 * RU: Только отдельная VM регистрирует command и preview. Аргументы действуют в пределах
 * вызова. Методы скрипта не передаются в VM приложения. */
static FVM_Result bridge(FVM_Context *context, unsigned int operation, const char *source,
    const char *name, unsigned int count, const FVM_Value *args, FVM_Value *out, void *owner)
{
    FVM_FileWindow *panel = (FVM_FileWindow *)owner;
    (void)source;
    if (panel->context != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (operation == FVM_AVM1_EXTERNAL_REGISTER)
    {
        return !strcmp(name, "command") || !strcmp(name, "preview") ? FVM_OK : FVM_NOT_FOUND;
    }
    if (operation != FVM_AVM1_EXTERNAL_CALL)
    {
        return FVM_NOT_FOUND;
    }
    if (count == 2 && !strcmp(name, "edit") && args[0].type == FVM_VALUE_STRING &&
        args[1].type == FVM_VALUE_STRING && !panel->state)
    {
        char key[32], value[PATH_CAP];
        size_t n = fvm_value_string_size(args), m = fvm_value_string_size(args + 1);
        if (n >= sizeof(key) || m >= sizeof(value) || !printable(args[0].string, n) ||
            !printable(args[1].string, m))
        {
            return FVM_INVALID_ARGUMENT;
        }
        memcpy(key, args[0].string, n);
        memcpy(value, args[1].string, m);
        key[n] = value[m] = 0;
        if (edit(panel, key, value))
        {
            fvm_value_boolean(out, 1);
        }
        else
        {
            panel->next_preview = 0;
            fvm_value_boolean(out, 0);
        }
        return FVM_OK;
    }
    if (count == 1 && args->type == FVM_VALUE_NUMBER && args->number >= 0 && args->number < panel->page_rows)
    {
        return row_cell(panel, panel->first + (unsigned int)args->number, name, out);
    }
    if (!count)
    {
        if (!strcmp(name, "count") || !strcmp(name, "first") || !strcmp(name, "page") || !strcmp(name, "sortKey"))
        {
            fvm_value_number(out, !strcmp(name, "count") ? panel->count :
                !strcmp(name, "first") ? panel->first : !strcmp(name, "page") ? panel->page_rows : panel->sort);
            return FVM_OK;
        }
        if (!strcmp(name, "descending") || !strcmp(name, "recursive") || !strcmp(name, "maskFocus") || !strcmp(name, "russian"))
        {
            fvm_value_boolean(out, !strcmp(name, "descending") ? panel->descending :
                !strcmp(name, "recursive") ? panel->recursive : !strcmp(name, "maskFocus") ? panel->edit_mask : panel->russian);
            return FVM_OK;
        }
        if (!strcmp(name, "mask"))
        {
            return fvm_value_string(out, panel->mask);
        }
        if (!strcmp(name, "upload"))
        {
            fvm_value_boolean(out, panel->authority != 0);
            return FVM_OK;
        }
        if (!strcmp(name, "heading"))
        {
            return fvm_value_string(out, panel->heading);
        }
        if (!strcmp(name, "action"))
        {
            return fvm_value_string(out, panel->action);
        }
        if (!strcmp(name, "cancelLabel"))
        {
            return fvm_value_string(out, panel->russian ? "Отмена" : "Cancel");
        }
        if (!strcmp(name, "directory"))
        {
            return fvm_value_string(out, panel->directory);
        }
        if (!strcmp(name, "path"))
        {
            return fvm_value_string(out, panel->path);
        }
        if (!strcmp(name, "note"))
        {
            return fvm_value_string(out, panel->note);
        }
    }
    return FVM_NOT_FOUND;
}
