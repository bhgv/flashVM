/* Copyright (c) 2027 bhgv
 * EN: Build the prototype and map callbacks to stable transport identifiers.
 * RU: Создать прототип и сопоставить обработчики постоянным идентификаторам передачи.
 */


/* Build constructor and prototype for movieclip. */
/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
FVM_Result
/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
fvm_movieclip_stage(FVM_Context *c,
                    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                    fvm_detail::map<fvm_detail::string, FVM_Value> &globals,
                    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                    fvm_detail::map<fvm_detail::string, FVM_NativeEntry> &constructors)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{

    /* Initialization / Инициализация локального состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Object *klass = 0, *proto = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Result r = fvm_object_create(c, &klass);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    r = make(c, "", FVM_MOVIECLIP_DEFAULT_FRAMES, 0, &proto);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    /* [GC:] The marker belongs to retained private state and survives graph transport. */
    FVM_Value prototype_marker;
    fvm_value_boolean(&prototype_marker, true);
    proto->resource_result.object->properties[FVM_MOVIECLIP_CLASS_PROTOTYPE_KEY] = prototype_marker;
    klass->resource_kind = CLIP_CLASS;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Value v = object(klass);

    /* Quality accessors share context state, including after graph transport. */
    FVM_AccessorEntry quality, highquality;
    quality.getter = fvm_movieclip_quality_get;
    quality.setter = fvm_movieclip_quality_set;
    highquality.getter = fvm_movieclip_highquality_get;
    highquality.setter = fvm_movieclip_highquality_set;
    proto->accessors["_quality"] = quality;
    proto->accessors["_highquality"] = highquality;
    proto->attributes["_quality"] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;
    proto->attributes["_highquality"] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;
    fvm_movieclip_bind_legacy_options(proto);

    /* Location is a readonly view of private source provenance, never an own URL scalar. */
    FVM_AccessorEntry url;
    url.getter = fvm_movieclip_url_get;
    proto->accessors["_url"] = url;
    proto->attributes["_url"] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;

    /* Named dimensions reuse intrinsic geometry; they do not create stale own scalar fields. */
    FVM_AccessorEntry width, height;
    width.getter = fvm_movieclip_width_get;
    width.setter = fvm_movieclip_width_set;
    height.getter = fvm_movieclip_height_get;
    height.setter = fvm_movieclip_height_set;
    proto->accessors["_width"] = width;
    proto->accessors["_height"] = height;
    proto->attributes["_width"] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;
    proto->attributes["_height"] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;

    FVM_AccessorEntry scale_grid;
    scale_grid.getter = scale_grid_get;
    scale_grid.setter = scale_grid_set;
    proto->accessors["scale9Grid"] = scale_grid;
    proto->attributes["scale9Grid"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_MOVIECLIP_SCALE_GRID_VERSION_ATTRIBUTE;
    fvm_movieclip_bind_blend_mode(proto);

    /* _lockroot is a nonenumerable, nondeletable instance property, independent of _parent. */
    FVM_AccessorEntry lockroot;
    lockroot.getter = fvm_movieclip_lockroot_get;
    lockroot.setter = fvm_movieclip_lockroot_set;
    proto->accessors["_lockroot"] = lockroot;
    proto->attributes["_lockroot"] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;
    FVM_AccessorEntry mouse_x, mouse_y;
    mouse_x.getter = fvm_movieclip_xmouse_get;
    mouse_y.getter = fvm_movieclip_ymouse_get;
    proto->accessors["_xmouse"] = mouse_x;
    proto->accessors["_ymouse"] = mouse_y;
    proto->attributes["_xmouse"] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;
    proto->attributes["_ymouse"] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;

    /* Computation / Вычисление и обновление состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    globals["MovieClip"] = v;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    proto->properties["constructor"] = v;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    klass->properties["prototype"] = object(proto);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_NativeEntry e;
    /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
    for (size_t i = 0; i < sizeof(methods) / sizeof(methods[0]); ++i)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        e.callback = methods[i].callback;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        proto->methods[methods[i].name] = e;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }

    /* Initialization / Инициализация локального состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    /* Keep new query methods nonenumerable and gate availability with stored version attributes.
     * Appending callbacks above preserves every previously serialized method identity. */
    proto->attributes["getBytesLoaded"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_MOVIECLIP_BYTES_VERSION_ATTRIBUTE;
    proto->attributes["getBytesTotal"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_MOVIECLIP_BYTES_VERSION_ATTRIBUTE;
    proto->attributes["getSWFVersion"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_MOVIECLIP_SWF_VERSION_ATTRIBUTE;
    /* The appended method retains every existing callback ID and is visible from SWF8. */
    proto->attributes["lineGradientStyle"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_MOVIECLIP_LINE_GRADIENT_VERSION_ATTRIBUTE;
    proto->attributes["setMask"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_MOVIECLIP_SET_MASK_VERSION_ATTRIBUTE;

    const char *keys[] = {/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                          "_parent",
                          "_root",
                          "_currentframe",
                          /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                          "_totalframes",
                          "_framesloaded",
                          "_target"};
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_NativeFunction getters[] = {parent_get, root_get, frame_get, total_get, total_get, target};
    /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
    for (unsigned int i = 0; i < 6; ++i)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        FVM_AccessorEntry a;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        a.getter = getters[i];
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        proto->accessors[keys[i]] = a;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        proto->attributes[keys[i]] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }

    /* Computation / Вычисление и обновление состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    e.callback = constructor;
    /* [GC:] Сохраняем захваченный объект как трассируемый корень нативного обработчика. */
    e.root = klass;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    e.userdata = klass;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    constructors["MovieClip"] = e;
    /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
    return FVM_OK;
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
}


/* Validate movieclip. */
FVM_Result fvm_movieclip_validate(FVM_Context *c)
{
    FVM_Value v;
    return fvm_get_global(c, "MovieClip", &v) == FVM_OK && v.type == FVM_VALUE_OBJECT &&
                   v.object->resource_kind == CLIP_CLASS
               ? FVM_OK
               : FVM_INVALID_ARGUMENT;
}


/* Loaded reads/writes use intrinsic paths; only unloaded host execution exposes these descriptors. */
bool fvm_movieclip_hidden_path_accessor(FVM_Context *c, const FVM_AccessorEntry &entry)
{
    return c->swf_loaded && (entry.getter == parent_get || entry.getter == root_get);
}


/* Read display provenance directly; parentless clips return the existing null sentinel. */
FVM_Result fvm_movieclip_preload_display(FVM_Context *c, FVM_Object *clip, bool want_parent, FVM_Value *out)
{
    if (!c || !clip || clip->owner != c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return want_parent ? parent_get(c, clip, 0, 0, out, 0) : root_get(c, clip, 0, 0, out, 0);
}


/* Map a native movieclip callback to its stable serialization identifier. */
unsigned long fvm_movieclip_callback_id(FVM_NativeFunction cb)
{
    const unsigned long legacy = fvm_movieclip_legacy_option_callback_id(cb);
    if (legacy)
    {
        return legacy;
    }
    if (cb == constructor)
    {
        return FVM_MOVIECLIP_CALLBACK_CONSTRUCTOR;
    }
    if (cb == parent_get)
    {
        return FVM_MOVIECLIP_CALLBACK_PARENT;
    }
    if (cb == root_get)
    {
        return FVM_MOVIECLIP_CALLBACK_ROOT;
    }
    if (cb == frame_get)
    {
        return FVM_MOVIECLIP_CALLBACK_CURRENT_FRAME;
    }
    if (cb == total_get)
    {
        return FVM_MOVIECLIP_CALLBACK_TOTAL_FRAMES;
    }
    if (cb == target)
    {
        return FVM_MOVIECLIP_CALLBACK_TARGET_PATH;
    }
    if (cb == fvm_movieclip_lockroot_get)
    {
        return FVM_MOVIECLIP_CALLBACK_LOCKROOT_GET;
    }
    if (cb == fvm_movieclip_lockroot_set)
    {
        return FVM_MOVIECLIP_CALLBACK_LOCKROOT_SET;
    }
    if (cb == fvm_movieclip_xmouse_get)
    {
        return FVM_MOVIECLIP_CALLBACK_XMOUSE_GET;
    }
    if (cb == fvm_movieclip_ymouse_get)
    {
        return FVM_MOVIECLIP_CALLBACK_YMOUSE_GET;
    }
    if (cb == fvm_movieclip_quality_get)
    {
        return FVM_MOVIECLIP_CALLBACK_QUALITY_GET;
    }
    if (cb == fvm_movieclip_quality_set)
    {
        return FVM_MOVIECLIP_CALLBACK_QUALITY_SET;
    }
    if (cb == fvm_movieclip_highquality_get)
    {
        return FVM_MOVIECLIP_CALLBACK_HIGHQUALITY_GET;
    }
    if (cb == fvm_movieclip_highquality_set)
    {
        return FVM_MOVIECLIP_CALLBACK_HIGHQUALITY_SET;
    }
    if (cb == fvm_movieclip_url_get)
    {
        return FVM_MOVIECLIP_CALLBACK_URL_GET;
    }
    if (cb == fvm_movieclip_width_get)
    {
        return FVM_MOVIECLIP_CALLBACK_WIDTH_GET;
    }
    if (cb == fvm_movieclip_width_set)
    {
        return FVM_MOVIECLIP_CALLBACK_WIDTH_SET;
    }
    if (cb == fvm_movieclip_height_get)
    {
        return FVM_MOVIECLIP_CALLBACK_HEIGHT_GET;
    }
    if (cb == fvm_movieclip_height_set)
    {
        return FVM_MOVIECLIP_CALLBACK_HEIGHT_SET;
    }
    if (cb == scale_grid_get)
    {
        return FVM_MOVIECLIP_CALLBACK_SCALE_GRID_GET;
    }
    if (cb == scale_grid_set)
    {
        return FVM_MOVIECLIP_CALLBACK_SCALE_GRID_SET;
    }
    for (size_t i = 0; i < sizeof(methods) / sizeof(methods[0]); ++i)
    {
        if (cb == methods[i].callback)
        {
            return FVM_MOVIECLIP_CALLBACK_METHOD_BASE + (unsigned long)i;
        }
    }
    return 0;
}


/* Restore a native movieclip callback from its stable serialization identifier. */
FVM_NativeFunction fvm_movieclip_callback_from_id(unsigned long id)
{
    FVM_NativeFunction legacy = fvm_movieclip_legacy_option_callback_from_id(id);
    if (legacy)
    {
        return legacy;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_CONSTRUCTOR)
    {
        return constructor;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_PARENT)
    {
        return parent_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_ROOT)
    {
        return root_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_CURRENT_FRAME)
    {
        return frame_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_TOTAL_FRAMES)
    {
        return total_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_TARGET_PATH)
    {
        return target;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_LOCKROOT_GET)
    {
        return fvm_movieclip_lockroot_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_LOCKROOT_SET)
    {
        return fvm_movieclip_lockroot_set;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_XMOUSE_GET)
    {
        return fvm_movieclip_xmouse_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_YMOUSE_GET)
    {
        return fvm_movieclip_ymouse_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_QUALITY_GET)
    {
        return fvm_movieclip_quality_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_QUALITY_SET)
    {
        return fvm_movieclip_quality_set;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_HIGHQUALITY_GET)
    {
        return fvm_movieclip_highquality_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_HIGHQUALITY_SET)
    {
        return fvm_movieclip_highquality_set;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_URL_GET)
    {
        return fvm_movieclip_url_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_WIDTH_GET)
    {
        return fvm_movieclip_width_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_WIDTH_SET)
    {
        return fvm_movieclip_width_set;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_HEIGHT_GET)
    {
        return fvm_movieclip_height_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_HEIGHT_SET)
    {
        return fvm_movieclip_height_set;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_SCALE_GRID_GET)
    {
        return scale_grid_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_SCALE_GRID_SET)
    {
        return scale_grid_set;
    }
    return id >= FVM_MOVIECLIP_CALLBACK_METHOD_BASE &&
                   id < FVM_MOVIECLIP_CALLBACK_METHOD_BASE + sizeof(methods) / sizeof(methods[0])
               ? methods[id - FVM_MOVIECLIP_CALLBACK_METHOD_BASE].callback
               : 0;
}
