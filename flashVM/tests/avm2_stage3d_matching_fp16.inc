/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise FP16 negotiation and replacement while the same
 * plane, profile list and listeners are rooted by the caller.
 * RU: Согласование и замена FP16. Плоскость, список профилей и
 * слушатели удерживаются вызывающей функцией.
 */
bool fp16_profiles(FVM_Object *clip,FVM_Object *plane,FVM_Value vector,
    Events &events,unsigned long budget)
{
    FVM_Context *context=plane->owner;
    FVM_Value args[3],out;
    args[0]=object(plane);
    FVM_Object *current=load_object(plane,PlaneContext);
    FVM_ObjectRootScope retained(context,current);
    const Events before=events;
    CHECK(fvm_stage3d_configure_standard_reference(context,0)==FVM_OK);
    fvm_value_string(&args[1],"software");
    fvm_value_string(&args[2],"standardConstrained");
    CHECK(call(clip,Request,3,args,out)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK &&
        events.failed==before.failed+1 && load_object(plane,PlaneContext)==current);
    CHECK(fvm_stage3d_configure_standard_reference(context,budget+1024UL)==FVM_OK);
    args[1]=vector;
    VectorValue *names=vector_value(context,vector);
    CHECK(names && names->elements.size()==2);
    fvm_value_string(&names->elements[0],"standardConstrained");
    CHECK(call(clip,Match,2,args,out)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK &&
        events.failed==before.failed+2 && load_object(plane,PlaneContext)==current);
    fvm_value_string(&args[1],"auto");
    CHECK(call(clip,Request,3,args,out)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK &&
        events.created==before.created+1 && !context3d_live(*current));
    FVM_Value handle=object(load_object(plane,PlaneContext));
    FVM_ObjectRootScope held(context,handle.object);
    CHECK(call(clip,Profile,1,&handle,out)==FVM_OK && load_name(out,"standardConstrained"));
    CHECK(call(clip,Request,3,args,out)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK &&
        load_object(plane,PlaneContext)==handle.object && events.created==before.created+2);
    CHECK(fvm_stage3d_lose(context,0)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK &&
        !context3d_live(*handle.object) && events.created==before.created+3);
    FVM_Value next=object(load_object(plane,PlaneContext));
    FVM_ObjectRootScope recreated(context,next.object);
    CHECK(call(clip,Profile,1,&next,out)==FVM_OK && load_name(out,"standardConstrained"));
    fvm_value_string(&args[2],"standard");
    CHECK(call(clip,Request,3,args,out)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK &&
        !context3d_live(*next.object) && events.created==before.created+4);
    handle=object(load_object(plane,PlaneContext));
    return call(clip,Profile,1,&handle,out)==FVM_OK && load_name(out,"standard");
}
