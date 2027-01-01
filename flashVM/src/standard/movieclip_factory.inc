/* Copyright (c) 2027 bhgv
 * EN: Initialize imported symbols, numeric helpers and native storage.
 * RU: Подготовить импортированные символы, числа и нативное хранилище.
 */


/* [GC:] EN: Run pending library initializers with the source root as the receiver.
 * RU: Выполнить ожидающие инициализаторы библиотеки с исходным корнем. */
FVM_Result run_initializers(FVM_Context *c, FVM_Object *data, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Select an imported symbol's source library and initialize its
 * classes before constructing an instance. origin borrows its retained source URL.
 * RU: Выбрать исходную библиотеку импортированного символа и инициализировать
 * её классы перед созданием экземпляра. origin заимствует сохранённый URL. */
FVM_Result prepare_symbol_library(FVM_Context *context, FVM_Object *symbol, FVM_Object *&library, FVM_Value &origin)
{
    fvm_value_undefined(&origin);
    if (symbol->properties.find("import_library") == symbol->properties.end())
    {
        return FVM_OK;
    }
    FVM_Object *data = 0, *root = 0;
    FVM_Result result = private_object(symbol, "import_library", library);
    if (result != FVM_OK || !library || library->owner != context ||
        private_object(library, "root", root) != FVM_OK || state(root, data) != FVM_OK ||
        !root || root->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionWorkScope work(context);
    result = run_initializers(context, data, work);
    if (result == FVM_OK)
    {
        result = fvm_movieclip_get_source(context, root, &origin);
    }
    return result == FVM_NOT_FOUND ? FVM_OK : result;
}


/* Release a temporary native vector path on every return or allocation exception. */
struct OwnedPath
{
    FVM_Path *path; /* Native geometry owned by this scope, independent of managed scene edges. */


    /* Adopt an already constructed path without allocating memory. */
    explicit OwnedPath(FVM_Path *value) : path(value)
    {
    }


    /* Release native geometry when this render/bounds/hit scope exits. */
    ~OwnedPath()
    {
        fvm_path_destroy(path);
    }

  private:

    /* Prevent accidental duplicate ownership of the same native path. */
    OwnedPath(const OwnedPath &);
    /* Prevent assignment from transferring ownership implicitly. */
    OwnedPath &operator=(const OwnedPath &);
};


/* Distinguish internal static display nodes from script-visible MovieClip instances. */
bool static_art(FVM_Object *o)
{
    FVM_Object *data = 0;
    FVM_Value value;
    return state(o, data) == FVM_OK && field(data, "static_art", value) == FVM_OK && value.type == FVM_VALUE_NUMBER &&
           value.number == 1;
}


/* Identify a solid-shape definition without interpreting an absent legacy kind marker. */
bool shape_symbol(FVM_Object *o)
{
    FVM_Value value;
    return o && field(o, "kind", value) == FVM_OK && value.type == FVM_VALUE_NUMBER && value.number == 2;
}


/* EN: Read a plain display number directly. Preserve the full property
 * bridge for user values, accessors, inherited and hidden properties.
 * RU: Прочитать обычное число напрямую. Для пользовательских, унаследованных
 * и скрытых полей, а также геттеров оставить полный путь. */
FVM_Result numeric(FVM_Context *c, FVM_Object *o, const char *name, double &out)
{

    if (o && o->owner == c && (o->resource_kind == FVM_RESOURCE_MOVIECLIP ||
        o->resource_kind == FVM_RESOURCE_PLAIN_OBJECT) && fvm_movieclip_numbers::scalar(*o, name, out))
    {
        return FVM_OK;
    }
    FVM_Value v;
    FVM_Result r = fvm_object_get(c, o, name, &v);
    if (r != FVM_OK)
    {
        return r;
    }
    r = fvm_value_to_number(c, &v, &out);
    return r != FVM_OK ? r : out == out && std::fabs(out) <= DBL_MAX ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* Compute and return args. */
FVM_Result args(FVM_Context *c, unsigned int n, const FVM_Value *a, unsigned int i, double fallback, double &out)
{
    if (i >= n)
    {
        out = fallback;
        return FVM_OK;
    }
    FVM_Result r = fvm_value_to_number(c, a + i, &out);
    return r != FVM_OK ? r : out == out && std::fabs(out) <= DBL_MAX ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* Convert finite RGB numbers to the unsigned 24-bit paint domain before narrowing casts. */
unsigned long packed_rgb(double value)
{
    double reduced = std::fmod(value < 0 ? std::ceil(value) : std::floor(value), 16777216.0);
    if (reduced < 0)
    {
        reduced += 16777216.0;
    }
    return (unsigned long)reduced;
}


/* [GC:] Upgrade a legacy child table atomically, preserving all existing object edges. */
FVM_Result ensure_slot_bias(FVM_Object *data, FVM_Object *children)
{
    unsigned long bias = 0;
    FVM_Result r = slot_bias(data, bias);
    if (r != FVM_OK || bias)
    {
        return r;
    }
    Slots next;
    for (Slots::iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
    {
        if (i->first > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH)
        {
            return FVM_INVALID_ARGUMENT;
        }
        /* [GC:] Copy the same children; migration must not clone or detach live instances. */
        next[i->first + FVM_MOVIECLIP_CHILD_SLOT_BIAS] = i->second;
    }
    data->properties.set("slot_bias", number(FVM_MOVIECLIP_CHILD_SLOT_BIAS));
    children->indexed.swap(next);
    fvm_pointer::structure(*children);
    return FVM_OK;
}


/* Compute and return make. */


/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
FVM_Result make(FVM_Context *c,
                const char *name,
                unsigned int frames,
                FVM_Object *proto,
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                FVM_Object **out)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{ /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (!frames || frames > FVM_MOVIECLIP_MAX_FRAMES)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_INVALID_ARGUMENT;
    }


    /* Initialization / Инициализация локального состояния. */
    /* Custom prototype setters must not collect a partially constructed tree. */


    /* [GC:] Защищаем время выполнения нативного обработчика от повторного входа в сборщик. */
    FVM_NativeCallGuard construction(c);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Object *o = 0, *data = 0, *children = 0, *paths = 0, *timeline = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Result r = fvm_object_create(c, &o);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    r = fvm_object_create(c, &data);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    r = fvm_object_create(c, &children);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    r = fvm_object_create(c, &paths);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    r = fvm_object_create(c, &timeline);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    o->resource_kind = CLIP;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    o->prototype = proto;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    o->resource_result_valid = true;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    o->resource_result = object(data);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("parent", object(0));
    /* A new native root/instance has never been detached, even without a parent. */
    data->properties.set("detached", number(FVM_MOVIECLIP_ATTACHED_STATE));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("children", object(children));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("paths", object(paths));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("frames", object(timeline));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("frame", number(1));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("total", number(frames));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("playing", number(1));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("entered", number(0));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("depth", number(0));
    /* Biased slots place authored SWF depths below dynamic ActionScript depths. */
    data->properties.set("slot_bias", number(FVM_MOVIECLIP_CHILD_SLOT_BIAS));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("cx", number(0));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("cy", number(0));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("fill", number(0));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("rgb", number(0));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("alpha", number(100));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("stroke", number(0));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("width", number(0));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("lineRgb", number(0));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("lineAlpha", number(100));
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties.set("active", object(0));

    /* Initialization / Инициализация локального состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    const char *keys[] = {"_x",
                          "_y",
                          "_xscale",
                          "_yscale",
                          "_rotation",
                          /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                          "_alpha",
                          "_visible",
                          "enabled",
                          "useHandCursor"};
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    const double defaults[] = {0, 0, 100, 100, 0, 100, 1, 1, 1};
    /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
    for (unsigned int i = 0; i < 9; ++i)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        o->properties[keys[i]] = number(defaults[i]);
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        o->attributes[keys[i]] = 1;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }

    /* Initialization / Инициализация локального состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Value text;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_value_string(&text, name);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    r = fvm_object_set(c, o, "_name", &text);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    o->attributes["_name"] = 1;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    *out = o;
    /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
    return FVM_OK;
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
}
