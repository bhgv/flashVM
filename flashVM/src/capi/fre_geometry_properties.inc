/* Copyright (c) 2027 bhgv
 * [GC:] EN: Derived local geometry without running guest property code.
 * RU: Вычисляемые свойства геометрии без вызовов кода гостя.
 */


/* EN: Stable accessor order, matching the native Rectangle getter table.
 * RU: Порядок свойств совпадает с таблицей встроенных геттеров Rectangle. */
enum DerivedField
{
    LeadingX = 1, LeadingY, TrailingX, TrailingY, /* left, top, right, bottom */
    FirstCorner, LastCorner, Extents, /* topLeft, bottomRight, size */
    Magnitude /* Point.length */
};


/* [GC:] EN: Validate native accessors without resolving inherited script slots.
 * RU: Проверить встроенные аксессоры без поиска унаследованных свойств скрипта. */
FREResult derived_property(Frame &frame, FVM_Object &object, bool rect, bool write, Property &out)
{
    static const char *const names[] = {"left","top","right","bottom","topLeft","bottomRight","size","length"};
    unsigned i = rect ? LeadingX : Magnitude;
    const unsigned last = rect ? Extents : Magnitude;
    while (i <= last && out.key != names[i-1])
    {
        ++i;
    }
    const FVM_Object *base = object.prototype;
    if (i > last || !base || object.properties.get(out.key) || object.watchers.get_entry(out.key) ||
        object.accessors.get_entry(out.key) || object.methods.find(out.key) != object.methods.end() ||
        base->properties.get(out.key) || base->watchers.get_entry(out.key) ||
        base->methods.find(out.key) != base->methods.end() || !base->accessors.get_entry(out.key))
    {
        return FRE_NO_SUCH_NAME;
    }
    const FVM_Object *klass = fvm_fre::geometry_class(frame,rect ? "flash.geom.Rectangle" : "flash.geom.Point",
        rect ? FVM_RESOURCE_RECTANGLE_CLASS : FVM_RESOURCE_POINT_CLASS,rect ? 1200U : 1100U);
    if (!klass || klass->properties.get("prototype")->object != base)
    {
        return FRE_NO_SUCH_NAME;
    }
    const FVM_AccessorEntry &entry = base->accessors.get_entry(out.key)->second;
    if (rect)
    {
        const FVM_Value *link = entry.root ? entry.root->properties.get("Rectangle") : 0;
        if (!link || link->type != FVM_VALUE_OBJECT || link->object != klass || entry.root->owner != frame.owner ||
            entry.userdata != entry.root || entry.getter != fvm_geometry_callback_from_id(1230U+i-LeadingX) ||
            entry.setter != fvm_geometry_callback_from_id(1240U+i-LeadingX))
        {
            return FRE_NO_SUCH_NAME;
        }
    }
    else if (entry.root || entry.userdata || entry.setter || entry.getter != fvm_geometry_callback_from_id(1102U))
    {
        return FRE_NO_SUCH_NAME;
    }
    if (write && (!rect || (object.attributes.get_entry(out.key) &&
        (object.attributes.get_entry(out.key)->second & FVM_PROPERTY_READ_ONLY)) ||
        (base->attributes.get_entry(out.key) && (base->attributes.get_entry(out.key)->second & FVM_PROPERTY_READ_ONLY))))
    {
        return FRE_READ_ONLY;
    }
    out.derived = i;
    out.object = &object;
    return FRE_OK;
}


/* [GC:] EN: Snapshot both operands. Leading edges keep the opposite edge
 * fixed. A failed component never publishes the other axis.
 * RU: Скопировать оба операнда. При сдвиге начала сохранять дальний край.
 * При ошибке компонента не публиковать другую ось. */
FREResult access_derived(Frame &frame, Property &property, const FVM_Value *input, FREObject *out)
{
    const unsigned field = property.derived;
    const unsigned fields = field == Magnitude ? 2U : 4U;
    const bool point = field >= FirstCorner && field <= Extents;
    const unsigned axis = field == LeadingY || field == TrailingY ? 1U : 0U;
    const bool leading = field <= LeadingY || field == FirstCorner;
    const unsigned axes = point ? 3U : 1U << axis;
    const unsigned writes = input ? (axes << 2) | (leading ? axes : 0U) : 0;
    FVM_Object &object = *property.object;
    double values[4] = {0}, pair[2] = {0};
    FREResult status = fvm_fre::coordinates(object,fields,writes,values);
    if (status != FRE_OK)
    {
        return status;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    if (work.step(fields+(input && point ? 2U : 0U)) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (!input)
    {
        if (point)
        {
            for (unsigned i = 0; i < 2; ++i)
            {
                pair[i] = field == Extents ? values[i+2] :
                    field == FirstCorner ? values[i] : values[i]+values[i+2];
            }
            return fvm_fre::finish_geometry(frame,work,object,2,0,pair,out);
        }
        const double number = field == Magnitude ? std::sqrt(values[0]*values[0]+values[1]*values[1]) :
            leading ? values[axis] : values[axis]+values[axis+2];
        FVM_Value scalar;
        fvm_value_number(&scalar,number);
        return fvm_fre::coordinate_value(scalar) ? frame.store(scalar,out) : FRE_INVALID_ARGUMENT;
    }
    if (point)
    {
        if (fvm_fre::geometry_fields(frame.owner,*input) != 2)
        {
            return FRE_TYPE_MISMATCH;
        }
        status = fvm_fre::coordinates(*input->object,2,0,pair);
        if (status != FRE_OK)
        {
            return status;
        }
    }
    else if (input->metatable || !fvm_fre::coordinate_value(*input))
    {
        return FRE_TYPE_MISMATCH;
    }
    else
    {
        pair[axis] = input->number;
    }
    for (unsigned i = 0; i < 2; ++i)
    {
        if (!(axes & (1U << i)))
        {
            continue;
        }
        if (leading)
        {
            values[i+2] += values[i]-pair[i];
            values[i] = pair[i];
        }
        else
        {
            values[i+2] = field == Extents ? pair[i] : pair[i]-values[i];
        }
    }
    return fvm_fre::finish_geometry(frame,work,object,4,writes,values,0);
}
