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


/* EN: The trusted movie routes keyboard and button commands here.
 * RU: Доверенный фильм передаёт сюда команды клавиатуры и кнопок. */
static void edit(FVM_FileWindow *panel, const char *key, const char *value)
{
    size_t length = strlen(panel->path);
    unsigned int i;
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
        return;
    }
    else if (!strcmp(key, "row") && value[0] >= '0' && value[0] <= '9' && !value[1])
    {
        i = panel->first + (unsigned int)(value[0] - '0');
        if (i < panel->count)
        {
            FileRow *row = panel->rows + i;
            strcpy(panel->path, panel->directory);
            strcat(panel->path, row->name);
            if (row->folder)
            {
                browse(panel, panel->path);
            }
            else if (panel->multiple)
            {
                mark(panel, row);
                if (!panel->marked)
                {
                    strcpy(panel->path, panel->directory);
                }
            }
        }
    }
    else if (!strcmp(key, "parent") && strlen(panel->directory) > 1)
    {
        char base[PATH_CAP];
        strcpy(base, panel->directory);
        base[strlen(base) - 1] = 0;
        strrchr(base, '/')[1] = 0;
        browse(panel, base);
    }
    else if (!strcmp(key, "next") && panel->first + PAGE_ROWS < panel->count)
    {
        panel->first += PAGE_ROWS;
    }
    else if (!strcmp(key, "previous") && panel->first >= PAGE_ROWS)
    {
        panel->first -= PAGE_ROWS;
    }
    else if (!strcmp(key, "all") && panel->multiple)
    {
        unmark(panel);
        for (i = panel->first; i < panel->count && i < panel->first + PAGE_ROWS; ++i)
        {
            if (!panel->rows[i].folder)
            {
                mark(panel, &panel->rows[i]);
            }
        }
    }
    else if (!strcmp(key, "clear"))
    {
        unmark(panel);
        panel->path[0] = 0;
    }
    else if (!strcmp(key, "back") && length)
    {
        unmark(panel);
        /* EN: Delete one whole UTF-8 scalar. RU: Удалить один символ UTF-8 целиком. */
        while (--length && ((unsigned char)panel->path[length] & 0xc0U) == 0x80U)
        {
        }
        panel->path[length] = 0;
    }
    else if (!strcmp(key, "text"))
    {
        size_t bytes = strlen(value);
        unmark(panel);
        if (bytes < sizeof(panel->path) - length && printable(value, bytes))
        {
            strcat(panel->path, value);
        }
        else
        {
            strcpy(panel->note, panel->russian ? "Недопустимый путь" : "Invalid or oversized path");
        }
    }
}


/* [GC:] EN: Only this private VM can register command. Borrow arguments only
 * during the callback. Never forward a script method to the application VM.
 * RU: Только отдельная VM регистрирует command. Аргументы действуют в пределах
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
        return !strcmp(name, "command") ? FVM_OK : FVM_NOT_FOUND;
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
        edit(panel, key, value);
        fvm_value_undefined(out);
        return FVM_OK;
    }
    if (count == 1 && args->type == FVM_VALUE_NUMBER && args->number >= 0 && args->number < PAGE_ROWS)
    {
        unsigned int index = panel->first + (unsigned int)args->number;
        if (!strcmp(name, "row"))
        {
            return fvm_value_string(out, index < panel->count ? panel->rows[index].name : "");
        }
        if (!strcmp(name, "marked"))
        {
            fvm_value_boolean(out, index < panel->count && panel->rows[index].marked);
            return FVM_OK;
        }
    }
    if (!count)
    {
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
