/* Copyright (c) 2027 bhgv
 * [GC:] EN: Fixed local Point and Rectangle calls without guest dispatch.
 * RU: Локальные методы Point и Rectangle без вызова кода гостя.
 */
namespace gm = fvm_avm2::geometry_math;


/* EN: Native table order follows the transport callback IDs.
 * RU: Порядок методов соответствует ID функций транспорта. */
struct GeometryMethod
{
    const char *name;   /* Guest method key / Имя метода гостя. */
    unsigned id;        /* Stable native identity / ID встроенной функции. */
    unsigned scalars;   /* Number arguments / Числовые аргументы. */
    unsigned operand;   /* Fields on one operand / Поля объекта-операнда. */
    unsigned writes;    /* Mutable prefix of receiver / Изменяемые поля получателя. */
    gm::Query query;    /* Typed rectangle predicate or extent / Запрос границ. */
};


const GeometryMethod geometry_methods[] = {
    {"add",1110,0,2,0,gm::NoQuery}, {"clone",1111,0,0,0,gm::NoQuery},
    {"equals",1112,0,2,0,gm::NoQuery}, {"normalize",1113,1,0,2,gm::NoQuery},
    {"offset",1114,2,0,2,gm::NoQuery}, {"subtract",1115,0,2,0,gm::NoQuery},
    {"clone",1210,0,0,0,gm::NoQuery}, {"setEmpty",1211,0,0,4,gm::NoQuery},
    {"isEmpty",1212,0,0,0,gm::Empty}, {"inflate",1213,2,0,4,gm::NoQuery},
    {"inflatePoint",1214,0,2,4,gm::NoQuery}, {"offset",1215,2,0,2,gm::NoQuery},
    {"offsetPoint",1216,0,2,2,gm::NoQuery}, {"contains",1217,2,0,0,gm::Contains},
    {"containsPoint",1218,0,2,0,gm::ContainsPoint},
    {"containsRect",1219,0,4,0,gm::ContainsRect},
    {"intersection",1220,0,4,0,gm::Intersection}, {"intersects",1221,0,4,0,gm::Intersects},
    {"union",1222,0,4,0,gm::Union}, {"equals",1223,0,4,0,gm::NoQuery}
};


/* [GC:] EN: Require original captured bindings and reject either shadow of
 * the AS3 containsRect alias. No method is selected by a script value.
 * RU: Сверить исходные связи и обе формы имени containsRect.
 * Скриптовое значение не может выбрать обработчик. */
bool geometry_descriptor(Frame &frame, FVM_Object &object, bool rect, const GeometryMethod &method)
{
    FVM_Object *klass = fvm_fre::geometry_class(frame,rect ? "flash.geom.Rectangle" : "flash.geom.Point",
        rect ? FVM_RESOURCE_RECTANGLE_CLASS : FVM_RESOURCE_POINT_CLASS,rect ? 1200U : 1100U);
    const FVM_Object *base = object.prototype;
    if (!klass || !base || klass->properties.get("prototype")->object != base)
    {
        return false;
    }
    const char *key = method.query == gm::ContainsRect ? "containsRectangle" : method.name;
    for (unsigned i = 0; i < (method.query == gm::ContainsRect ? 2U : 1U); ++i)
    {
        const char *n = i ? method.name : key;
        if (object.properties.get(n) || object.watchers.get_entry(n) || object.accessors.get_entry(n) ||
            object.methods.find(n) != object.methods.end() || base->watchers.get_entry(n) ||
            base->properties.get(n) || base->accessors.get_entry(n) || (i && base->methods.find(n) != base->methods.end()))
        {
            return false;
        }
    }
    if (base->methods.find(key) == base->methods.end())
    {
        return false;
    }
    const FVM_NativeEntry &entry = base->methods.find(key)->second;
    if (entry.callback != fvm_geometry_callback_from_id(method.id) || !entry.root ||
        entry.root->owner != frame.owner || entry.userdata != entry.root || entry.collector_entry)
    {
        return false;
    }
    const FVM_Value *link = entry.root->properties.get(rect ? "Rectangle" : "Point");
    return link && link->type == FVM_VALUE_OBJECT && link->object == klass;
}


/* [GC:] EN: Snapshot every scalar and preflight all writable fields before
 * computing any changes. Do not execute accessors or inherited methods.
 * RU: Скопировать все числа и проверить возможность записи до вычисления
 * изменений. Не вызывать аксессоры и унаследованные методы. */
FREResult coordinates(const FVM_Object &object, unsigned fields, unsigned writes, double *out)
{
    for (unsigned i = 0; i < fields; ++i)
    {
        const char *key = fvm_fre::coordinate_name(i);
        const FVM_Value *value = object.properties.get(key);
        const unsigned flags = object.attributes.get_entry(key) ? object.attributes.get_entry(key)->second : 0U;
        if (object.watchers.get_entry(key) || object.accessors.get_entry(key) ||
            object.methods.find(key) != object.methods.end() || (flags & ~FVM_PROPERTY_VALID_FLAGS))
        {
            return FRE_ILLEGAL_STATE;
        }
        if (!value || value->metatable || !fvm_fre::coordinate_value(*value))
        {
            return FRE_TYPE_MISMATCH;
        }
        if (i < writes && (flags & FVM_PROPERTY_READ_ONLY))
        {
            return FRE_READ_ONLY;
        }
        out[i] = value->number;
    }
    return FRE_OK;
}


/* [GC:] EN: Return a rooted result or commit an existing scalar prefix.
 * Prepare every key before the first write. Nonfinite results are refused.
 * RU: Выдать результат с корнем или обновить существующие поля. Подготовить
 * ключи до первой записи. Отклонить неконечные результаты. */
FREResult finish_geometry(Frame &frame, FVM_ExecutionWorkScope &work, FVM_Object &object,
    unsigned fields, unsigned writes, const double *values, FREObject *out)
{
    FVM_Value result[4];
    for (unsigned i = 0; i < fields; ++i)
    {
        fvm_value_number(result+i,values[i]);
        if (!fvm_fre::coordinate_value(result[i]))
        {
            return FRE_INVALID_ARGUMENT;
        }
    }
    if (!writes)
    {
        return out ? fvm_fre::store_geometry(frame,work,fields==4,result,out) : FRE_OK;
    }
    const fvm_detail::string keys[] = {"x","y","width","height"};
    for (unsigned i = 0; i < writes; ++i)
    {
        object.properties.set(keys[i],result[i]);
    }
    if (out)
    {
        *out = 0;
    }
    return FRE_OK;
}


/* [GC:] EN: Resolve one admitted method and exact tokens. Snapshot before
 * any allocation so receiver and operand may be the same object.
 * RU: Разрешить метод и точные токены. Снять копии до выдачи результата,
 * чтобы объект мог быть собственным операндом. */
FREResult geometry_method(Frame &frame, FVM_Object &object, unsigned fields, const char *name,
    uint32_t argc, FREObject argv[], FREObject *out)
{
    const GeometryMethod *method = 0;
    for (size_t i = 0; i < sizeof(geometry_methods)/sizeof(*geometry_methods); ++i)
    {
        const GeometryMethod &candidate = geometry_methods[i];
        if ((candidate.id >= 1210) == (fields == 4) && !std::strcmp(candidate.name,name))
        {
            method = &candidate;
            break;
        }
    }
    if (!method || !geometry_descriptor(frame,object,fields==4,*method))
    {
        return FRE_NO_SUCH_NAME;
    }
    if (argc != (method->operand ? 1U : method->scalars))
    {
        return FRE_INVALID_ARGUMENT;
    }
    double a[4] = {0}, b[4] = {0}, bounds[4];
    FREResult status = coordinates(object,fields,method->writes,a);
    for (unsigned i = 0; status == FRE_OK && i < argc; ++i)
    {
        const FVM_Value *arg = frame.find(argv[i]);
        if (!arg)
        {
            return FRE_INVALID_OBJECT;
        }
        if (method->operand)
        {
            if (fvm_fre::geometry_fields(frame.owner,*arg) != method->operand)
            {
                return FRE_TYPE_MISMATCH;
            }
            status = coordinates(*arg->object,method->operand,0,b);
        }
        else if (arg->metatable || !fvm_fre::coordinate_value(*arg))
        {
            return FRE_TYPE_MISMATCH;
        }
        else
        {
            b[i] = arg->number;
        }
    }
    if (status != FRE_OK)
    {
        return status;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    if (work.step(fields+method->operand+method->scalars) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (method->query != gm::NoQuery || method->id == 1112 || method->id == 1223)
    {
        bool test = true;
        if (method->query != gm::NoQuery)
        {
            test = gm::evaluate(method->query,a,b,bounds);
            if (method->query == gm::Intersection || method->query == gm::Union)
            {
                return finish_geometry(frame,work,object,4,0,bounds,out);
            }
        }
        else
        {
            for (unsigned i = 0; i < fields; ++i)
            {
                test = test && a[i] == b[i];
            }
        }
        FVM_Value value;
        fvm_value_boolean(&value,test);
        return out ? frame.store(value,out) : FRE_OK;
    }
    switch (method->id)
    {
        case 1110: case 1114: case 1215: case 1216:
            a[0] += b[0];
            a[1] += b[1];
            break;
        case 1115:
            a[0] -= b[0];
            a[1] -= b[1];
            break;
        case 1113:
            gm::normalize(a,b[0]);
            break;
        case 1213: case 1214:
            for (unsigned i = 0; i < 2; ++i)
            {
                a[i] -= b[i];
                a[i+2] += 2*b[i];
            }
            break;
        case 1211:
            for (unsigned i = 0; i < fields; ++i)
            {
                a[i] = 0;
            }
            break;
        case 1111: case 1210:
            break;
        default:
            return FRE_NO_SUCH_NAME;
    }
    return finish_geometry(frame,work,object,fields,method->writes,a,out);
}
