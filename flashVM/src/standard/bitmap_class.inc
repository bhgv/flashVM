/* Copyright (c) 2027 bhgv
 * [GC:] EN: Ownership, registration and checked snapshots of the BitmapData resource.
 * RU: Владение ресурсом BitmapData, регистрация и проверка снимков.
 */


/* [GC:] Borrow the native pixel allocation only when its internal ownership callback matches. */
FVM_BitmapState *fvm_bitmap_pixels(FVM_Object *object)
{
    return state(object);
}


/* [GC:] EN/RU: See bitmap_state.hpp. / См. bitmap_state.hpp. */
bool fvm_bitmap_leaf_release(const FVM_Object &object)
{
    return object.resource_kind == bitmap_kind && object.release_resource == release;
}


/* EN: Borrow pixels or native snapshot commands for rendering or serialization.
 * RU: Заимствовать пиксели или команды растера для отрисовки и сериализации. */
FVM_BitmapState *fvm_bitmap_paint_source(FVM_Object *object)
{
    FVM_BitmapState *bitmap = storage(object);
    return bitmap && bitmap->locked_picture ? bitmap->locked_picture : bitmap;
}


/* EN: Adopt native snapshot commands into a private bitmap with no script pixel methods.
 * RU: Передать нативную запись частному изображению без скриптовых методов пикселей. */
FVM_Result fvm_bitmap_create_deferred(FVM_Context *c, unsigned width, unsigned height,
    FVM_MovieRaster *commands, FVM_Value *out)
{
    FVM_Object *object = 0;
    FVM_Result result = fvm_object_create(c, &object);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_BitmapState *storage = new (std::nothrow) FVM_BitmapState;
    if (!storage)
    {
        return FVM_OUT_OF_MEMORY;
    }
    storage->deferred = fvm_deferred_raster_create(commands, width, height);
    if (!storage->deferred)
    {
        delete storage;
        return FVM_OUT_OF_MEMORY;
    }
    storage->width = width;
    storage->height = height;
    storage->disposed = false;
    object->resource_kind = bitmap_kind;
    object->resource = storage;
    object->release_resource = release;
    fvm_value_undefined(out);
    out->type = FVM_VALUE_OBJECT;
    out->object = object;
    return FVM_OK;
}

/* [GC:] Build a resource bitmap with independent pixels and optional installed class identity. */
FVM_Result fvm_bitmap_create_pixels(FVM_Context *c,
                                    unsigned width,
                                    unsigned height,
                                    bool transparent,
                                    const fvm_detail::vector<unsigned char> &pixels,
                                    FVM_Value *out)
{
    if (!c || !out || !width || !height || width > FVM_BITMAP_MAX_EXTENT || height > FVM_BITMAP_MAX_EXTENT ||
        pixels.size() != (size_t)width * height * 4)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_undefined(out);


    /* [GC:] Protect the unpublished bitmap and any borrowed class/prototype factory. */
    FVM_NativeCallGuard guard(c);
    FVM_Object *klass = 0;
    fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator registered =
        c->constructors.find("flash.display.BitmapData");
    if (registered != c->constructors.end() && registered->second.callback == constructor)
    { /* [GC:] The trusted constructor capture retains the original native bitmap class. */
        klass = registered->second.root;
    }
    FVM_BitmapState *storage = new FVM_BitmapState;
    try
    {
        storage->width = width;
        storage->height = height;
        storage->transparent = transparent;
        storage->disposed = false;
        storage->pixels = pixels;
    }
    catch (...)
    {
        delete storage;
        throw;
    }
    if (klass)
    {
        return attach(c, klass, storage, out);
    }
    /* [GC:] Basic contexts can render a private bitmap even without installed script classes. */
    return publish_native_pixels(c, storage, 0, out);
}


/* [GC:] EN: Use the trusted prototype for a new solid or an owned RGBA image.
 * RU: Использовать проверенный прототип для заливки или готового растра RGBA. */
static FVM_Result create_direct_bitmap(FVM_Context *c, unsigned int width, unsigned int height,
    bool alpha, unsigned long argb, fvm_detail::vector<unsigned char> *pixels, FVM_Value *out)
{
    if (!c || !out || !width || !height || width > FVM_BITMAP_MAX_EXTENT || height > FVM_BITMAP_MAX_EXTENT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* [GC:] Borrow only the registered native class and its direct data
     * prototype. Never call a getter, watcher, guest constructor or global.
     * RU: Заимствовать зарегистрированный встроенный класс и его прямой
     * прототип без геттера, watcher, конструктора гостя или глобального имени. */
    FVM_NativeCallGuard guard(c);
    fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator registered =
        c->constructors.find("flash.display.BitmapData");
    if (registered == c->constructors.end() || registered->second.callback != constructor ||
        !registered->second.root || registered->second.root->owner != c)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *klass = registered->second.root;
    const FVM_Value *prototype = klass->properties.get("prototype");
    if (klass->accessors.get_entry("prototype") || klass->watchers.get_entry("prototype") ||
        !prototype || prototype->type != FVM_VALUE_OBJECT || !prototype->object || prototype->object->owner != c)
    {
        return FVM_UNSUPPORTED;
    }
    std::auto_ptr<FVM_BitmapState> storage(new FVM_BitmapState);
    if (pixels)
    {
        if (pixels->size() != static_cast<size_t>(width) * height * FVM_BITMAP_RGBA_BYTES)
        {
            return FVM_INVALID_ARGUMENT;
        }
        storage->width = width;
        storage->height = height;
        storage->transparent = true;
        storage->disposed = false;
        storage->pixels.swap(*pixels);
    }
    else
    {
        fill_storage(*storage, width, height, alpha, argb);
    }
    return publish_native_pixels(c, storage.release(), prototype->object, out);
}


/* [GC:] EN/RU: See bitmap_state.hpp. / См. bitmap_state.hpp. */
FVM_Result fvm_bitmap_create_solid(FVM_Context *c, unsigned int width, unsigned int height,
    bool alpha, unsigned long argb, FVM_Value *out)
{
    return create_direct_bitmap(c, width, height, alpha, argb, 0, out);
}


/* [GC:] EN/RU: See bitmap_state.hpp. / См. bitmap_state.hpp. */
FVM_Result fvm_bitmap_take_rgba(FVM_Context *c, unsigned int width, unsigned int height,
    fvm_detail::vector<unsigned char> &pixels, FVM_Value *out)
{
    return create_direct_bitmap(c, width, height, true, 0, &pixels, out);
}


/* [GC:] Install an unpublished display namespace and bitmap class with retained rectangle/clone
 * factories. */
FVM_Result fvm_bitmap_stage(FVM_Context *c,
                            FVM_Object *flash,
                            FVM_Object *bindings,
                            FVM_Object *object_proto,
                            FVM_Object *function_proto,
                            fvm_detail::map<fvm_detail::string, FVM_NativeEntry> &constructors)
{


    /* [GC:] Protect every staged namespace/class edge until the installer publishes globals. */
    FVM_NativeCallGuard guard(c);
    FVM_Object *display = 0, *klass = 0, *prototype = 0;
    /* [GC:] Allocate the display namespace. */
    FVM_Result r = fvm_object_create(c, &display);
    if (r == FVM_OK)
    {
        r = fvm_object_create(c, &klass);
    }
    if (r == FVM_OK)
    {
        r = fvm_object_create(c, &prototype);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    klass->resource_kind = bitmap_class_kind;
    /* [GC:] Preserve namespace/Object/Function inheritance and constructor cycles. */
    display->prototype = object_proto;
    /* [GC:] Retain Function inheritance for constructors. */
    klass->prototype = function_proto;
    /* [GC:] Retain Object inheritance for instances. */
    prototype->prototype = object_proto;
    /* [GC:] Class and prototype retain each other for transported identity. */
    klass->properties["prototype"] = managed(prototype);
    /* [GC:] Instances retain constructor identity through their prototype. */
    prototype->properties["constructor"] = managed(klass);
    prototype->attributes["constructor"] = 3;
    FVM_NativeEntry entry;
    entry.callback = constructor;
    /* [GC:] Constructor userdata aliases its traced class root. */
    entry.userdata = klass;
    /* [GC:] Keep constructor class/prototype alive through native entries. */
    entry.root = klass;
    klass->constructable = klass->invocable = entry;
    entry.callback = load_bitmap;
    /* [GC:] Static loads retain this class/prototype, including after graph transport. */
    klass->methods["loadBitmap"] = entry;
    klass->attributes["loadBitmap"] = 3;
    entry.callback = fvm_bitmap_decode;
    klass->methods["decodeImage"] = entry;
    klass->attributes["decodeImage"] = 3;
    entry.callback = constructor;
    constructors["flash.display.BitmapData"] = entry;
    /* [GC:] Namespace and factory captures retain the bitmap class. */
    display->properties["BitmapData"] = managed(klass);
    /* [GC:] Factories resolve BitmapData through the same retained geometry binding graph. */
    bindings->properties["BitmapData"] = managed(klass);
    /* [GC:] The staged flash namespace owns the display namespace. */
    flash->properties["display"] = managed(display);
    for (unsigned i = 0; i < sizeof(callbacks) / sizeof(callbacks[0]); ++i)
    {
        entry.callback = callbacks[i];
        /* [GC:] Method userdata aliases retained class factories. */
        entry.userdata = bindings;
        /* [GC:] Clone callbacks preserve their factory classes across transport. */
        entry.root = bindings;
        prototype->methods[methods[i]] = entry;
        prototype->attributes[methods[i]] = 3;
    }
    for (unsigned i = 0; i < 4; ++i)
    {
        FVM_AccessorEntry a;
        a.getter = getters[i];
        /* [GC:] Rectangle getter userdata aliases its retained factory graph. */
        a.userdata = bindings;
        /* [GC:] Preserve Rectangle/BitmapData identity through accessor captures. */
        a.root = bindings;
        prototype->accessors[properties[i]] = a;
        prototype->attributes[properties[i]] = 7;
    }
    return FVM_OK;
}


/* Validate the display namespace and bitmap native constructor without invoking user code. */
bool fvm_bitmap_validate(FVM_Context *c, FVM_Object *flash)
{
    Properties::iterator d = flash->properties.find("display");
    if (d == flash->properties.end() || d->second.type != FVM_VALUE_OBJECT || !d->second.object ||
        d->second.object->owner != c)
    {
        return false;
    }
    Properties::iterator k = d->second.object->properties.find("BitmapData");
    return k != d->second.object->properties.end() && k->second.type == FVM_VALUE_OBJECT && k->second.object &&
           k->second.object->owner == c && k->second.object->resource_kind == bitmap_class_kind &&
           k->second.object->constructable.callback == constructor;
}


/* Identify bitmap constructor/method/accessor implementations with stable IDs. */
unsigned long fvm_bitmap_callback_id(FVM_NativeFunction fn)
{
    if (fn == constructor)
    {
        return 1500;
    }
    if (fn == load_bitmap)
    {
        return 1501;
    }
    if (fn == fvm_bitmap_decode)
    {
        return FVM_BITMAP_DECODE_CALLBACK_ID;
    }
    for (unsigned i = 0; i < sizeof(callbacks) / sizeof(callbacks[0]); ++i)
    {
        if (fn == callbacks[i])
        {
            return i < 11 ? 1510 + i : 1540 + i - 11;
        }
    }
    for (unsigned i = 0; i < 4; ++i)
    {
        if (fn == getters[i])
        {
            return 1530 + i;
        }
    }
    return 0;
}


/* Restore only known bitmap native implementation IDs. */
FVM_NativeFunction fvm_bitmap_callback_from_id(unsigned long id)
{
    if (id == 1500)
    {
        return constructor;
    }
    if (id == 1501)
    {
        return load_bitmap;
    }
    if (id == FVM_BITMAP_DECODE_CALLBACK_ID)
    {
        return fvm_bitmap_decode;
    }
    if (id >= 1510 && id < 1521)
    {
        return callbacks[id - 1510];
    }
    if (id >= 1540 && id < 1540 + sizeof(callbacks) / sizeof(callbacks[0]) - 11)
    {
        return callbacks[id - 1540 + 11];
    }
    if (id >= 1530 && id < 1534)
    {
        return getters[id - 1530];
    }
    return 0;
}


/* Snapshot dimensions/flags and arbitrary pixel bytes without encoding them as script text. */
FVM_Result fvm_bitmap_snapshot(FVM_Object *o, fvm_detail::string &out)
{
    FVM_BitmapState *s = storage(o);
    if (!s)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_RasterSurface deferred;
    size_t size = s->pixels.size();
    const unsigned char *pixels = s->pixels.begin();
    if (s->deferred)
    {
        FVM_Result result = fvm_deferred_raster_surface(s->deferred, &deferred);
        if (result != FVM_OK)
        {
            return result;
        }
        pixels = deferred.pixels;
        size = deferred.stride * deferred.height;
    }
    fvm_detail::vector<char> bytes(12 + size);
    std::memcpy(bytes.begin(), "FBM1", 4);
    bytes[4] = (char)s->width;
    bytes[5] = (char)(s->width >> 8);
    bytes[6] = (char)s->height;
    bytes[7] = (char)(s->height >> 8);
    bytes[8] = s->transparent ? 1 : 0;
    bytes[9] = s->disposed ? 1 : 0;
    bytes[10] = bytes[11] = 0;
    if (size)
    {
        std::memcpy(bytes.begin() + 12, pixels, size);
    }
    out = fvm_detail::string(bytes.begin(), bytes.size());
    return FVM_OK;
}


/* Validate exact dimensions, flags and canonical pixel length before restoring allocations. */
bool fvm_bitmap_snapshot_valid(const fvm_detail::string &bytes)
{
    if (bytes.size() < 12 || std::memcmp(bytes.c_str(), "FBM1", 4) || (unsigned char)bytes[8] > 1 ||
        (unsigned char)bytes[9] > 1 || bytes[10] || bytes[11])
    {
        return false;
    }
    unsigned w = (unsigned char)bytes[4] | ((unsigned)(unsigned char)bytes[5] << 8),
             h = (unsigned char)bytes[6] | ((unsigned)(unsigned char)bytes[7] << 8);
    if (bytes[9])
    {
        return !w && !h && bytes.size() == 12;
    }
    if (!(w >= 1 && w <= FVM_BITMAP_MAX_EXTENT && h >= 1 && h <= FVM_BITMAP_MAX_EXTENT &&
          bytes.size() == 12 + (size_t)w * h * 4))
    {
        return false;
    }
    if (!bytes[8])
    {
        for (size_t i = 15; i < bytes.size(); i += 4)
        {
            if ((unsigned char)bytes[i] != 255)
            {
                return false;
            }
        }
    }
    return true;
}


/* [GC:] Restore independent pixel storage and attach its internal destructor only after allocation
 * succeeds. */
FVM_Result fvm_bitmap_restore(FVM_Object *o, const fvm_detail::string &bytes)
{
    if (!o || !fvm_bitmap_snapshot_valid(bytes))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_BitmapState *s = new FVM_BitmapState;
    try
    {
        s->width = (unsigned char)bytes[4] | ((unsigned)(unsigned char)bytes[5] << 8);
        s->height = (unsigned char)bytes[6] | ((unsigned)(unsigned char)bytes[7] << 8);
        s->transparent = bytes[8] != 0;
        s->disposed = bytes[9] != 0;
        s->pixels.resize(bytes.size() - 12);
        if (s->pixels.size())
        {
            std::memcpy(s->pixels.begin(), bytes.c_str() + 12, s->pixels.size());
        }
    }
    catch (...)
    {
        delete s;
        throw;
    }
    /* [GC:] Transfer the completed native allocation to this restored managed instance. */
    o->resource = s;
    /* [GC:] Internal cleanup stays independent of user finalizers. */
    o->release_resource = release;
    return FVM_OK;
}
