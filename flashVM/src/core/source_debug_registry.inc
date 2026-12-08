/* Copyright (c) 2026 bhgv
 * EN: Publish complete native catalogs and share their source maps with workers.
 * RU: Публиковать нативные каталоги и разделять карты исходников с потоками.
 */

namespace
{
const Module *module(const FVM_DebugSourceData &, unsigned long id);
}


/* EN: Identify one immutable catalog entry. / RU: Указать запись каталога. */
struct SourceUnit
{
    FVM_DebugSourceData *data; /* Source bundle containing module. */
    const Module *script;     /* Parsed module with its public selector. */
    bool basename_unique;     /* Whether this last component resolves within the entire catalog. */
};

typedef fvm_detail::map<fvm_detail::string, size_t> SourceNames; /* Paths or basename occurrence counts. */
typedef fvm_detail::map<unsigned long, SourceUnit> SourceUnits; /* Resolve the session's public selectors. */


/* EN: Own a complete catalog used by a timeline and its workers.
 * RU: Владеть полным каталогом для шкалы и её рабочих потоков. */
struct FVM_DebugSourceSet
{
    fvm_detail::vector<FVM_DebugSourceData *> images; /* Retained immutable images in attachment order. */
    SourceUnits units;                               /* Resolve the public selector without raw ID collisions. */
    SourceNames basenames;                           /* Count last components across all images. */
    size_t owners;                                   /* Protected by the port registry lock. */


    /* EN: Prepare an unpublished catalog. / RU: Подготовить непубликованный каталог. */
    FVM_DebugSourceSet() : owners(1) {}
};


/* EN: Keep source stepping and imported image aliases local to the VM owner.
 * RU: Хранить шаг и идентификаторы импорта в контексте владельца. */
struct FVM_DebugSymbols
{
    FVM_DebugSourceSet &set;                  /* One owned reference. */
    unsigned long imports[FVM_SWD_MAX_IMAGES]; /* Matching context-local import ID per image, or zero. */
    LineStep step;                           /* Never shared with another owner. */


    /* EN: Bind existing imported SWFs to the supplied catalog on context's thread.
     * RU: Связать импортированные SWF с каталогом в потоке context. */
    FVM_DebugSymbols(FVM_Context *context, FVM_DebugSourceSet &sources) : set(sources)
    {
        for (size_t i = 0; i < set.images.size(); ++i)
        {
            imports[i] = fvm_debug_find_import(context, set.images[i]->swf);
        }
    }
};


/* EN: Borrow the script's debugger label. / RU: Заимствовать метку исходника для отладки. */
static const fvm_detail::string &source_label(const Module &script)
{
    return script.qualified.empty() ? script.name : script.qualified;
}


/* EN: Borrow the last path component. / RU: Заимствовать последний компонент пути. */
static const char *source_basename(const fvm_detail::string &name)
{
    size_t at = name.size();
    while (at && name[at - 1] != '/' && name[at - 1] != '\\')
    {
        --at;
    }
    return name.c_str() + at;
}


/* EN: Treat both supported path separators and an optional root slash alike
 * for aliases served to the IDE.
 * RU: Считать оба разделителя и необязательный начальный слеш эквивалентными
 * при сопоставлении путей для IDE. */
static fvm_detail::string source_key(const fvm_detail::string &name)
{
    fvm_detail::vector<char> normalized(name.size());
    size_t start = 0;
    while (start < name.size() && (name[start] == '/' || name[start] == '\\'))
    {
        ++start;
    }
    for (size_t i = start; i < name.size(); ++i)
    {
        normalized[i - start] = name[i] == '\\' ? '/' : name[i];
    }
    return fvm_detail::string(normalized.begin(), name.size() - start);
}


/* EN: Find an already attached bundle by its complete canonical SWF.
 * RU: Найти подключённую карту по полному каноническому SWF. */
static FVM_DebugSourceData *same_image(const FVM_DebugSymbols *symbols,
    const fvm_detail::vector<unsigned char> &bytes)
{
    if (symbols)
    {
        const FVM_DebugSourceSet &set = symbols->set;
        for (size_t i = 0; i < set.images.size(); ++i)
        {
            if (fvm_debug_same_movie(set.images[i]->swf, bytes))
            {
                return set.images[i];
            }
        }
    }
    return 0;
}


/* EN/RU: See source_origin.hpp. / См. source_origin.hpp. */
void fvm_debug_movie_replaced(FVM_Context *context)
{
    const FVM_DebugSourceData *data = same_image(context->crash.symbols, context->swf_bytes);
    context->crash.swf_image = data ? data->image : 0;
}


/* EN/RU: See source_origin.hpp. / См. source_origin.hpp. */
unsigned long fvm_debug_loaded_image(FVM_Context *context)
{
    if (!context->crash.swf_image)
    {
        context->crash.swf_image = fvm_debug_next_image();
    }
    return context->crash.swf_image;
}


/* EN/RU: See source_origin.hpp. / См. source_origin.hpp. */
void fvm_debug_match_import(FVM_Context *context, unsigned long image, const fvm_detail::vector<unsigned char> &bytes)
{
    FVM_DebugSymbols *symbols = context->crash.symbols;
    if (symbols)
    {
        for (size_t i = 0; i < symbols->set.images.size(); ++i)
        {
            if (symbols->imports[i] == image || fvm_debug_same_movie(symbols->set.images[i]->swf, bytes))
            {
                symbols->imports[i] = image;
                break;
            }
        }
    }
}


/* [GC:] EN/RU: See source_origin.hpp. / См. source_origin.hpp. */
FVM_DebugOrigin fvm_debug_block_origin(const FVM_Context *context, const FVM_Value &code)
{
    FVM_DebugOrigin origin = {};
    if (!context->crash.blocks.empty() && code.type == FVM_VALUE_STRING)
    {
        const fvm_detail::map<size_t, FVM_DebugOrigin>::const_iterator found =
            context->crash.blocks.find(reinterpret_cast<size_t>(code.string));
        if (found != context->crash.blocks.end())
        {
            origin = found->second;
        }
    }
    return origin;
}


/* EN: Increase the image's process-wide native reference count.
 * RU: Увеличить нативный счётчик ссылок на образ. */
static void retain_image(FVM_DebugSourceData *data)
{
    fvm_port_registry_lock();
    ++data->owners;
    fvm_port_registry_unlock();
}


/* EN: Release one native image reference, including its point set at zero.
 * RU: Освободить ссылку на нативный образ, а при нуле и его таблицу точек. */
static void release_image(FVM_DebugSourceData *data)
{
    fvm_port_registry_lock();
    const bool last = --data->owners == 0;
    fvm_port_registry_unlock();
    if (last)
    {
        delete data;
    }
}


/* EN/RU: See source_debug_view.h. / См. source_debug_view.h. */
extern "C" FVM_DebugSourceSet *fvm_debug_retain_sources(const FVM_Context *context)
{
    FVM_DebugSourceSet *set = context && context->crash.symbols ? &context->crash.symbols->set : 0;
    if (set)
    {
        fvm_port_registry_lock();
        ++set->owners;
        fvm_port_registry_unlock();
    }
    return set;
}


/* EN/RU: See source_debug_view.h. / См. source_debug_view.h. */
extern "C" void fvm_debug_release_sources(FVM_DebugSourceSet *set)
{
    if (set)
    {
        fvm_port_registry_lock();
        const bool last = --set->owners == 0;
        fvm_port_registry_unlock();
        if (last)
        {
            for (size_t i = 0; i < set->images.size(); ++i)
            {
                release_image(set->images[i]);
            }
            delete set;
        }
    }
}


/* EN: Release the owner's binder and its native catalog reference.
 * RU: Освободить привязку владельца и её ссылку на нативный каталог. */
void fvm_debug_symbols_destroy(FVM_DebugSymbols *symbols)
{
    if (symbols)
    {
        fvm_debug_release_sources(&symbols->set);
        delete symbols;
    }
}


/* EN/RU: See source_debug_view.h. / См. source_debug_view.h. */
extern "C" FVM_Result fvm_debug_install_sources(FVM_Context *context, FVM_DebugSourceSet *set)
{
    if (!set)
    {
        return FVM_OK;
    }
    FVM_DebugSymbols *symbols = new (std::nothrow) FVM_DebugSymbols(context, *set);
    if (!symbols)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_port_registry_lock();
    ++set->owners;
    fvm_port_registry_unlock();
    fvm_debug_symbols_destroy(context->crash.symbols);
    context->crash.symbols = symbols;
    if (!context->crash.swf_image && !context->swf_bytes.empty())
    {
        fvm_debug_movie_replaced(context);
    }
    return FVM_OK;
}


/* EN: Borrow the exact bundle owning a loaded or independently imported ID.
 * RU: Найти карту по идентификатору загруженного или отдельно импортированного SWF. */
static const FVM_DebugSourceData *bound_image(const FVM_DebugSymbols &symbols, unsigned long id)
{
    for (size_t i = 0; i < symbols.set.images.size(); ++i)
    {
        const FVM_DebugSourceData *data = symbols.set.images[i];
        if (data->image == id || symbols.imports[i] == id)
        {
            return data;
        }
    }
    return 0;
}


/* EN: Index an image's selectors and presentation names. Borrow its modules
 * until the enclosing catalog drops its reference.
 * RU: Проиндексировать номера и имена для показа. Модули принадлежат образу,
 * пока каталог удерживает ссылку на него. */
static void index_image(FVM_DebugSourceSet &set, FVM_DebugSourceData &data, SourceNames &paths)
{
    for (size_t i = 0; i < data.modules.size(); ++i)
    {
        const Module &script = data.modules[i];
        const SourceUnit unit = {&data, &script, false};
        set.units[script.unit] = unit;
        const fvm_detail::string &label = source_label(script);
        ++set.basenames[fvm_detail::string(source_basename(label))];
        paths[source_key(label)] = 1;
    }
}


/* EN: Generate a bounded debugger path absent from both catalogs.
 * RU: Составить короткий путь исходника, свободный в обоих каталогах. */
static fvm_detail::string qualified_name(const Module &script, const SourceNames &used, const SourceNames &raw)
{
    for (unsigned long attempt = 0; ; ++attempt)
    {
        char path[FVM_DEBUG_SOURCE_MAX + 1];
        const int prefix = std::sprintf(path, FVM_SWD_QUALIFIED_PREFIX "%lu-%lu/", script.unit, attempt);
        const char *base = source_basename(script.name);
        const size_t remaining = FVM_DEBUG_SOURCE_MAX - (size_t)prefix;
        const size_t count = std::strlen(base);
        size_t length = count < remaining ? count : remaining;
        while (length < count && length && ((unsigned char)base[length] & 0xc0U) == 0x80U)
        {
            --length;
        }
        std::memcpy(path + prefix, base, length);
        const fvm_detail::string name(path, (size_t)prefix + length);
        const fvm_detail::string key = source_key(name);
        if (used.find(key) == used.end() && raw.find(key) == raw.end())
        {
            return name;
        }
    }
}


/* EN: Assign distinct selectors and preserve the names of untouched sources.
 * RU: Назначить уникальные номера и сохранить имена уже подключённых исходников. */
static void assign_units(FVM_DebugSourceSet &set, FVM_DebugSourceData &data, const FVM_DebugSourceData *previous,
    SourceNames &paths)
{
    fvm_detail::map<unsigned long, bool> reserved;
    SourceNames raw;
    for (size_t i = 0; i < data.modules.size(); ++i)
    {
        Module &script = data.modules[i];
        const Module *prior = previous ? module(*previous, script.id) : 0;
        script.unit = prior ? prior->unit : script.id;
        reserved[script.unit] = true;
        raw[source_key(script.name)] = 1;
    }
    unsigned long free_unit = FVM_SWD_COORDINATE_MAX;
    for (size_t i = 0; i < data.modules.size(); ++i)
    {
        Module &script = data.modules[i];
        if (set.units.find(script.unit) != set.units.end())
        {
            while (set.units.find(free_unit) != set.units.end() || reserved.find(free_unit) != reserved.end())
            {
                --free_unit;
            }
            script.unit = free_unit--;
        }
        const SourceUnit unit = {&data, &script, false};
        set.units[script.unit] = unit;
        const Module *prior = previous ? module(*previous, script.id) : 0;
        const fvm_detail::string basename(source_basename(script.name));
        if (prior && prior->name == script.name && paths.find(source_key(source_label(*prior))) == paths.end())
        {
            script.qualified = prior->qualified;
        }
        else if (paths.find(source_key(script.name)) != paths.end() ||
                 set.basenames.find(basename) != set.basenames.end())
        {
            script.qualified = qualified_name(script, paths, raw);
        }
        const fvm_detail::string &label = source_label(script);
        paths[source_key(label)] = 1;
        ++set.basenames[fvm_detail::string(source_basename(label))];
    }
}


/* EN: Publish a complete catalog, replacing only the same canonical SWF.
 * RU: Опубликовать полный каталог, заменив карту только того же SWF. */
static FVM_Result attach_image(FVM_Context *context, FVM_DebugSourceData *data, FVM_DebugSourceData *previous)
{
    FVM_DebugSourceSet *next = new FVM_DebugSourceSet;
    FVM_Result result = FVM_OK;
    try
    {
        const FVM_DebugSymbols *installed = context->crash.symbols;
        SourceNames paths;
        size_t bytes = data->bytes;
        if (installed)
        {
            const FVM_DebugSourceSet &old = installed->set;
            for (size_t i = 0; i < old.images.size(); ++i)
            {
                FVM_DebugSourceData *old_data = old.images[i];
                if (old_data == previous)
                {
                    old_data = data;
                }
                else
                {
                    bytes += old_data->bytes;
                    index_image(*next, *old_data, paths);
                }
                next->images.push_back(old_data);
                retain_image(old_data);
            }
        }
        if (!previous)
        {
            next->images.push_back(data);
            retain_image(data);
        }
        if (next->images.size() > FVM_SWD_MAX_IMAGES || bytes > FVM_SWD_TOTAL_BYTES ||
            data->modules.size() > FVM_SWD_MAX_RECORDS - next->units.size())
        {
            result = FVM_UNSUPPORTED;
        }
        else
        {
            assign_units(*next, *data, previous, paths);
            for (SourceUnits::iterator unit = next->units.begin(); unit != next->units.end(); ++unit)
            {
                const fvm_detail::string &name = source_label(*unit->second.script);
                const fvm_detail::string base(source_basename(name));
                unit->second.basename_unique = next->basenames.find(base)->second == 1;
            }
            result = fvm_debug_install_sources(context, next);
        }
    }
    catch (...)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    fvm_debug_release_sources(next);
    return result;
}
