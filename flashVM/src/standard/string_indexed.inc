/* Copyright (c) 2026 bhgv
 * EN: Apply indexed String reads with the existing versioned coercion rules.
 * RU: Выполнять индексное чтение String с действующими правилами приведения версий.
 */


/* EN: Measure UTF-16 length, reusing an existing owned string view if available.
 * RU: Получить длину UTF-16, используя доступный вид строки владельца. */
FVM_Result indexed_length(FVM_Context *context, const FVM_Value &text, size_t &count)
{
    const Units *units = 0;
    const FVM_Result result = fvm_string_read_view(context, text, units);
    if (result == FVM_OK)
    {
        count = units->size();
    }
    return result == FVM_NOT_FOUND ? fvm_string_unit_count(text, count) : result;
}


/* [GC:] EN: Prepare the string payload of a new String box. Its caller roots
 * the input and measures the UTF-16 length with indexed_length before storing it.
 * The context keeps a full arena buffer or takes a validated copy of foreign bytes.
 * RU: Подготовить строку новой обёртки String. Вызывающий удерживает input и
 * проверяет длину UTF-16 через indexed_length перед сохранением. Контекст
 * сохраняет полный буфер своей арены либо копирует проверенные внешние байты. */
FVM_Result indexed_box_text(FVM_Context *context, const FVM_Value &input, FVM_Value &text)
{
    const size_t size = fvm_string_size(input);
    const size_t address = reinterpret_cast<size_t>(input.string);
    const fvm_detail::map<size_t, size_t>::const_iterator owned = context->string_allocations.find(address);
    if (owned != context->string_allocations.end() && owned->second < context->strings.size())
    {
        const FVM_ContextString &storage = context->strings[owned->second];
        if (storage.data == input.string && storage.length == size)
        {
            fvm_value_undefined(&text);
            text.type = FVM_VALUE_STRING;
            text.string = input.string;
            text.string_size = size;
            return FVM_OK;
        }
    }
    const FVM_Result status = fvm_value_string_bytes(&text, input.string, size);
    return status == FVM_OK ? fvm_native_result(context, status, &text) : status;
}


/* EN: Borrow an owned String's UTF-16 units if its used arguments cannot invoke
 * callbacks. Otherwise take an independent snapshot before any coercion.
 * RU: Заимствовать единицы UTF-16 строки владельца, если используемые аргументы
 * не вызывают скрипт. Иначе снять отдельную копию до приведения аргументов. */
FVM_Result indexed_receiver(FVM_Context *context, FVM_Object *self, unsigned count,
                            const FVM_Value *args, unsigned used, Units &storage, const Units *&view)
{
    if (self->resource_kind == STRING_OBJECT)
    {
        const unsigned limit = count < used ? count : used;
        unsigned index = 0;
        while (index < limit && args[index].type != FVM_VALUE_OBJECT)
        {
            ++index;
        }
        if (index == limit)
        {
            FVM_Value text;
            const FVM_Result stored = value(context, self, 0, 0, &text, 0);
            if (stored != FVM_OK)
            {
                return stored;
            }
            const FVM_Result cached = fvm_string_read_view(context, text, view);
            if (cached != FVM_NOT_FOUND)
            {
                return cached;
            }
            return decode(text, storage);
        }
    }
    return receiver(context, self, storage);
}


/* EN: Report the UTF-16 length of boxed self on c, ignoring the argument list.
 * RU: Вернуть длину UTF-16 строки self в c. Список аргументов не используется. */
FVM_Result length(FVM_Context *c, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Value text;
    FVM_Result result = value(c, self, 0, 0, &text, 0);
    if (result != FVM_OK)
    {
        return result;
    }
    size_t unit_count = 0;
    result = indexed_length(c, text, unit_count);
    if (result == FVM_OK)
    {
        fvm_value_number(out, (double)unit_count);
    }
    return result;
}


/* EN: Read args[0] from self on c, writing a code unit or one-unit string to out.
 * code selects numeric output. A missing index defaults to zero.
 * RU: Прочитать args[0] строки self в c в виде кода или одноединичной строки.
 * code выбирает число. Отсутствующий индекс считается нулём. */
FVM_Result
character(FVM_Context *c, FVM_Object *self, unsigned int count, const FVM_Value *args, FVM_Value *out, bool code)
{


    /* Initialization / Инициализация локального состояния. */
    FVM_ExecutionWorkScope work(c, c->swf_loaded);
    Units storage;
    const Units *view = &storage;
    FVM_Result result = indexed_receiver(c, self, count, args, 1, storage, view);
    if (result != FVM_OK)
    {
        return result;
    }
    const Units &units = *view;
    double index = 0;
    result = argument(c, count, args, 0, 0, index);
    if (result != FVM_OK)
    {
        return result;
    }
    if (index < 0 || index >= (double)units.size())
    {
        if (code)
        {
            fvm_value_number(out,
                             c->swf_loaded && c->swf_info.version == FVM_SWF_VERSION_5 && index >= 0
                                 ? 0
                                 : std::numeric_limits<double>::quiet_NaN());
        }
        else
        {
            fvm_value_string(out, "");
        }
        return FVM_OK;
    }
    size_t i = (size_t)index;
    if (code)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_value_number(out, units[i]);
        return FVM_OK;
    }
    return encode(c, units, i, i + 1, out, &work);
}


/* EN/RU: String.charAt forwards the native receiver and argument range to character.
 * String.charAt передаёт объект и аргументы в character для строкового результата. */
FVM_Result char_at(FVM_Context *c, FVM_Object *s, unsigned int n, const FVM_Value *a, FVM_Value *o, void *)
{
    return character(c, s, n, a, o, false);
}


/* EN/RU: String.charCodeAt selects the numeric result of character.
 * String.charCodeAt выбирает числовой результат character. */
FVM_Result char_code(FVM_Context *c, FVM_Object *s, unsigned int n, const FVM_Value *a, FVM_Value *o, void *)
{
    return character(c, s, n, a, o, true);
}


/* EN: Copy a UTF-16 range of self for args and range mode in c. The index
 * rules select substring, slice or substr. Return a context-owned string via out.
 * RU: Скопировать диапазон UTF-16 строки self по args и mode в c. Правила
 * индексов соответствуют substring, slice или substr. Строкой out владеет c. */
FVM_Result
portion(FVM_Context *c, FVM_Object *self, unsigned int count, const FVM_Value *args, FVM_Value *out, int mode)
{ /* Loaded slice/substr/substring reject missing arguments before receiver coercion. */
    if (c->swf_loaded && !count)
    {
        fvm_value_undefined(out);
        return FVM_OK;
    }


    /* Keep receiver and argument callbacks inside the same loaded execution budget. */
    FVM_ExecutionWorkScope work(c, c->swf_loaded);
    Units storage;
    const Units *view = &storage;
    FVM_Result result = indexed_receiver(c, self, count, args, 2, storage, view);
    if (result != FVM_OK)
    {
        return result;
    }
    const Units &units = *view;
    double first = 0, last = 0;
    result = argument(c, count, args, 0, 0, first);
    if (result != FVM_OK)
    {
        return result;
    }
    result =
        argument(c, count > 1 && args[1].type == FVM_VALUE_UNDEFINED ? 1 : count, args, 1, (double)units.size(), last);
    if (result != FVM_OK)
    {
        return result;
    }
    size_t start = clamp(first, units.size(), mode != 0), end;
    if (mode == 2) /* substr's second argument is a count. */
    {
        end = c->swf_loaded ? clamp(loaded_index((double)start + last), units.size(), true)
                            : start + clamp(last, units.size() - start, false);
    }
    else
    {
        end = clamp(last, units.size(), mode == 1);
    }
    if (mode == 0 && start > end)
    {
        size_t swap = start;
        start = end;
        end = swap;
    }
    if (end < start)
    {
        end = start;
    }
    return encode(c, units, start, end, out, &work);
}


/* EN/RU: String.substring uses absolute, swappable indices in portion.
 * String.substring передаёт portion абсолютные, переставляемые индексы. */
FVM_Result substring(FVM_Context *c, FVM_Object *s, unsigned int n, const FVM_Value *a, FVM_Value *o, void *)
{
    return portion(c, s, n, a, o, 0);
}


/* EN/RU: String.slice uses relative negative bounds in portion.
 * String.slice передаёт portion относительные отрицательные границы. */
FVM_Result slice(FVM_Context *c, FVM_Object *s, unsigned int n, const FVM_Value *a, FVM_Value *o, void *)
{
    return portion(c, s, n, a, o, 1);
}


/* EN/RU: String.substr uses a start and a count in portion.
 * String.substr передаёт portion начало и число единиц. */
FVM_Result substr(FVM_Context *c, FVM_Object *s, unsigned int n, const FVM_Value *a, FVM_Value *o, void *)
{
    return portion(c, s, n, a, o, 2);
}


/* EN: Find args[0] in self from optional args[1] on c, searching in the
 * backwards direction if requested. Write the UTF-16 offset or -1 via out.
 * RU: Найти args[0] в self от args[1], если он задан. backwards задаёт
 * поиск назад. Через out вернуть смещение UTF-16 или -1. */
FVM_Result
search(FVM_Context *c, FVM_Object *self, unsigned int count, const FVM_Value *args, FVM_Value *out, bool backwards)
{


    /* Initialization / Инициализация локального состояния. */
    FVM_ExecutionWorkScope work(c, c->swf_loaded);
    Units storage, needle;
    const Units *view = &storage;
    FVM_Result result = indexed_receiver(c, self, count, args, 2, storage, view);
    if (result != FVM_OK)
    {
        return result;
    }
    const Units &haystack = *view;
    /* Unlike portions, missing search arguments are checked after receiver coercion. */
    if (c->swf_loaded && !count)
    {
        fvm_value_undefined(out);
        return FVM_OK;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Value absent, text;
    fvm_value_undefined(&absent);
    result = c->swf_loaded ? fvm_avm1_string(c, args[0], &text) : fvm_value_to_string(c, count ? args : &absent, &text);
    if (result != FVM_OK)
    {
        return result;
    }
    result = decode(text, needle);
    if (result != FVM_OK)
    {
        return result;
    }
    double position = backwards ? (double)haystack.size() : 0;
    if (count > 1 && (!c->swf_loaded || args[1].type != FVM_VALUE_UNDEFINED))
    {
        result = c->swf_loaded ? fvm_avm1_number(c, args + 1, &position) : fvm_value_to_number(c, args + 1, &position);
        if (result != FVM_OK)
        {
            return result;
        }
        if (c->swf_loaded)
        {
            position = loaded_index(position);
        }
        else if (position != position)
        {
            position = backwards ? (double)haystack.size() : 0;
        }
        else
        {
            position = position < 0 ? -std::floor(-position) : std::floor(position);
        }
    }
    /* Preserve the reference's rejected ranges rather than clamping them to an endpoint. */
    if (c->swf_loaded && ((backwards && position < 0) || (!backwards && position > (double)haystack.size())))
    {
        fvm_value_number(out, -1);
        return FVM_OK;
    }
    size_t start = clamp(position, haystack.size(), false);
    if (needle.empty())
    {
        fvm_value_number(out, (double)start);
        return FVM_OK;
    }
    if (needle.size() > haystack.size())
    {
        fvm_value_number(out, -1);
        return FVM_OK;
    }
    size_t max = haystack.size() - needle.size();
    if (backwards && start > max)
    {
        start = max;
    }
    for (size_t i = start; i <= max;)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        bool equal = true;
        for (size_t j = 0; j < needle.size(); ++j)
        {
            result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            if (haystack[i + j] != needle[j])
            {
                equal = false;
                break;
            }
        }
        if (equal)
        {
            fvm_value_number(out, (double)i);
            return FVM_OK;
        }
        if (backwards)
        {
            if (!i)
            {
                break;
            }
            --i;
        }
        else
        {
            ++i;
        }
    }
    fvm_value_number(out, -1);
    return FVM_OK;
}


/* EN/RU: String.indexOf selects forward search. / String.indexOf ищет вперёд. */
FVM_Result index_of(FVM_Context *c, FVM_Object *s, unsigned int n, const FVM_Value *a, FVM_Value *o, void *)
{
    return search(c, s, n, a, o, false);
}


/* EN/RU: String.lastIndexOf selects backward search. / String.lastIndexOf ищет назад. */
FVM_Result last_index(FVM_Context *c, FVM_Object *s, unsigned int n, const FVM_Value *a, FVM_Value *o, void *)
{
    return search(c, s, n, a, o, true);
}


/* EN: Treat a valid UTF-16 pair as one character within the selected range.
 * RU: Считать допустимую пару UTF-16 одним символом в выбранном диапазоне. */
bool begins_pair(const Units &units, size_t at, size_t end)
{
    return at + 1 < end && units[at] >= FVM_UTF16_HIGH_SURROGATE_BASE &&
        units[at] <= FVM_UTF16_HIGH_SURROGATE_MAX && units[at + 1] >= FVM_UTF16_LOW_SURROGATE_BASE &&
        units[at + 1] <= FVM_UTF16_LOW_SURROGATE_MAX;
}


/* EN: Count characters in the optional half-open UTF-16 range. A lone
 * surrogate counts as one unit. Missing boundaries cover the whole string.
 * RU: Посчитать символы в полуинтервале UTF-16. Одинокий суррогат считается
 * отдельно. По умолчанию границы охватывают всю строку. */
FVM_Result scalar_count(FVM_Context *c, FVM_Object *self, unsigned count,
                        const FVM_Value *args, FVM_Value *out, void *)
{
    FVM_ExecutionWorkScope work(c, c->swf_loaded);
    Units storage;
    const Units *units = &storage;
    FVM_Result result = indexed_receiver(c, self, count, args, 2, storage, units);
    double first = 0, last = 0;
    if (result == FVM_OK)
    {
        result = argument(c, count, args, 0, 0, first);
    }
    if (result == FVM_OK)
    {
        result = argument(c, count, args, 1, (double)units->size(), last);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t end = clamp(last, units->size(), false);
    size_t scalars = 0;
    for (size_t at = clamp(first, units->size(), false); at < end; ++scalars)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        at += begins_pair(*units, at, end) ? 2 : 1;
    }
    fvm_value_number(out, (double)scalars);
    return FVM_OK;
}


/* EN: Convert a character offset from the start to a UTF-16 offset, saturating at the end.
 * RU: Перевести смещение в символах от начала в смещение UTF-16 с ограничением длиной. */
FVM_Result scalar_offset(FVM_Context *c, FVM_Object *self, unsigned count,
                         const FVM_Value *args, FVM_Value *out, void *)
{
    FVM_ExecutionWorkScope work(c, c->swf_loaded);
    Units storage;
    const Units *units = &storage;
    FVM_Result result = indexed_receiver(c, self, count, args, 1, storage, units);
    double number = 0;
    if (result == FVM_OK)
    {
        result = argument(c, count, args, 0, 0, number);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t end = units->size();
    size_t at = 0;
    for (size_t remaining = clamp(number, end, false); remaining && at < end; --remaining)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        at += begins_pair(*units, at, end) ? 2 : 1;
    }
    fvm_value_number(out, (double)at);
    return FVM_OK;
}
