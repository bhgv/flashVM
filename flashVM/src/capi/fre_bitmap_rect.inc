/* Copyright (c) 2027 bhgv
 * [GC:] EN/RU: Contract/Договор — fre_bitmap_members.hpp.
 */
FREResult bitmap_rect(Frame &frame, const FVM_Value &value, FREObject *out)
{
    const FVM_BitmapState *pixels = live(value);
    if (!pixels)
    {
        return FRE_ILLEGAL_STATE;
    }
    const FVM_Object *base = bitmap_prototype(*value.object,"rect");
    if (!base || bitmap_prototype(*value.object,"rectangle") != base ||
        base->accessors.get_entry("rect") || !base->accessors.get_entry("rectangle") ||
        base->methods.find("rect") != base->methods.end() || base->methods.find("rectangle") != base->methods.end())
    {
        return FRE_NO_SUCH_NAME;
    }
    const FVM_AccessorEntry &entry = base->accessors.get_entry("rectangle")->second;
    if (entry.setter || !entry.getter || fvm_bitmap_callback_id(entry.getter) != 1533U ||
        !entry.root || entry.root->owner != frame.owner || entry.userdata != entry.root)
    {
        return FRE_NO_SUCH_NAME;
    }
    if (!out)
    {
        return FRE_READ_ONLY;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    FVM_Value fields[4];
    fvm_value_number(fields,0);
    fvm_value_number(fields+1,0);
    fvm_value_number(fields+2,pixels->width);
    fvm_value_number(fields+3,pixels->height);
    return store_geometry(frame,work,true,fields,out);
}
