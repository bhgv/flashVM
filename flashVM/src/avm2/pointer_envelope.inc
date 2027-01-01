/* Copyright (c) 2027 bhgv
 * [GC:] EN: Maintain owner-published local pointer bounds.
 * RU: Хранить локальные границы указателя, заданные владельцем.
 */


/* [GC:] EN/RU: See pointer_bounds.h. / См. pointer_bounds.h. */
extern "C" FVM_Result fvm_avm2_set_pointer_bounds(FVM_Context *context, FVM_Object *clip, const FVM_Value *edges)
try
{
    using namespace fvm_movieclip_storage;
    FVM_Object *data = 0;
    if (!context || !clip || clip->owner != context || state(clip, data) != FVM_OK ||
        clip->resource_kind != FVM_RESOURCE_MOVIECLIP)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!edges)
    {
        if (data->properties.erase(fvm_avm2::PointerBounds))
        {
            fvm_pointer::geometry(*clip);
        }
        return FVM_OK;
    }
    const double finite = std::numeric_limits<double>::max();
    for (unsigned i = 0; i < 4; ++i)
    {
        if (edges[i].type != FVM_VALUE_NUMBER || !(edges[i].number >= -finite && edges[i].number <= finite))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (edges[0].number > edges[2].number || edges[1].number > edges[3].number)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Properties::iterator current = data->properties.find(fvm_avm2::PointerBounds);
    if (current != data->properties.end())
    {
        Slots &stored = current->second.object->indexed;
        for (unsigned i = 0; i < 4; ++i)
        {
            FVM_Value &edge = stored.find(i)->second;
            if (edge.number != edges[i].number)
            {
                edge = edges[i];
                fvm_pointer::geometry(*clip);
            }
        }
        return FVM_OK;
    }
    FVM_Object *record = 0;
    FVM_Result result = fvm_object_create(context, &record);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, record);
    for (unsigned i = 0; i < 4; ++i)
    {
        record->indexed[i] = edges[i];
    }
    data->properties[fvm_avm2::PointerBounds] = object(record);
    fvm_pointer::geometry(*clip);
    return FVM_OK;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
