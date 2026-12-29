/* Copyright (c) 2026 bhgv
 * [GC:] EN: SWF27 Standard Constrained execution and admission limits.
 * RU: Исполнение и границы допуска Standard Constrained для SWF27.
 */


/* [GC:] EN: Use identical valid Standard shader pairs on both devices.
 * A failed replacement leaves a bound executable and its budget intact.
 * RU: Одни и те же корректные пары Standard на обоих устройствах.
 * При отказе сохраняются привязанная программа и бюджет. */
bool profile_pairs(FVM_Object *clip,FVM_Object *handle,bool limited)
{
    FVM_Context *context=handle->owner;
    FVM_GraphicsDevice *device=context3d_live(*handle);
    FVM_Value args[3],out,program,vertex,fragment;
    args[0]=object(handle);
    CHECK(call(clip,Create,1,args,program)==FVM_OK);
    FVM_ObjectRootScope retained(context,program.object);
    CHECK(new_byte_array(context,0,vertex)==FVM_OK);
    FVM_ObjectRootScope vs(context,vertex.object);
    CHECK(new_byte_array(context,0,fragment)==FVM_OK);
    FVM_ObjectRootScope fs(context,fragment.object);
    const Operand va={AGAL_ATTRIBUTE,0,IDENTITY},fc={AGAL_CONSTANT,0,IDENTITY},unused={0,0,0};
    const Operand scalar={AGAL_CONSTANT,1,0},vx={AGAL_ATTRIBUTE,0,0};
    const Operand uv={AGAL_VARYING,7,IDENTITY};
    for(unsigned int mode=0;mode<6;++mode)
    {
        Movie v,f;
        begin(&v,0);
        begin(&f,1);
        v.data[1]=f.data[1]=2;
        emit(&v,AGAL_MOV,AGAL_OUTPUT,0,15,va,unused);
        emit(&v,AGAL_MOV,AGAL_VARYING,7,15,va,unused);
        emit(&f,AGAL_MOV,AGAL_OUTPUT,0,15,fc,unused);
        if(mode==1)
        {
            emit(&v,AGAL_MOV,AGAL_VARYING,8,15,va,unused);
        }
        if(mode==2)
        {
            emit_tex(&f,AGAL_TEMP,25,15,uv,8,0,0,0,0,0);
        }
        if(mode==3)
        {
            emit(&f,AGAL_MOV,AGAL_OUTPUT,1,15,fc,unused);
        }
        if(mode==4)
        {
            emit(&f,AGAL_MOV,AGAL_DEPTH,0,1,scalar,unused);
        }
        if(mode==5)
        {
            emit(&v,AGAL_IFE,0,0,0,vx,vx);
            emit(&v,AGAL_MOV,AGAL_VARYING,9,15,va,unused);
            emit(&v,AGAL_EIF,0,0,0,unused,unused);
        }
        CHECK(set_wire(context,vertex,v) && set_wire(context,fragment,f));
        args[0]=program;
        args[1]=vertex;
        args[2]=fragment;
        const unsigned long bytes=device->info.used_bytes;
        const unsigned long token=device->bound_program;
        const FVM_Result result=call(clip,Upload,3,args,out);
        if(limited && mode)
        {
            CHECK(fault(context,result) && bytes==device->info.used_bytes && token==device->bound_program);
        }
        else
        {
            CHECK(result==FVM_OK);
        }
        args[0]=object(handle);
        args[1]=program;
        CHECK(call(clip,Bind,2,args,out)==FVM_OK);
    }
    return true;
}


/* [GC:] EN: Probe the last 2D size, the first over-limit side and
 * the narrower half-float path under the same runtime budget.
 * RU: Проверить последний размер 2D, превышение на один и более узкий
 * путь half-float при одном бюджете VM. */
bool standard_size(FVM_Object *clip,FVM_Object *handle)
{
    FVM_Value args[5],texture,out;
    args[0]=object(handle);
    args[1]=number(4096);
    args[2]=number(2);
    fvm_value_string(&args[3],"bgra");
    fvm_value_boolean(&args[4],false);
    CHECK(call(clip,Texture,5,args,texture)==FVM_OK);
    FVM_ObjectRootScope root(handle->owner,texture.object);
    CHECK(call(clip,Dispose,1,&texture,out)==FVM_OK);
    args[2]=number(3);
    FVM_Value rectangle;
    CHECK(call(clip,Rectangle,5,args,rectangle)==FVM_OK);
    FVM_ObjectRootScope rectangle_root(handle->owner,rectangle.object);
    CHECK(call(clip,Dispose,1,&rectangle,out)==FVM_OK);
    args[1]=number(4097);
    CHECK(fault(handle->owner,call(clip,Rectangle,5,args,out)));
    args[2]=number(2);
    CHECK(fault(handle->owner,call(clip,Texture,5,args,out)));
    args[1]=number(4096);
    fvm_value_string(&args[3],"rgbaHalfFloat");
    return fault(handle->owner,call(clip,Texture,5,args,out));
}


/* [GC:] EN: Switch profiles without changing the configured budget. Verify
 * AGAL2, sampler state, texture bindings, draws, MRT rejection and loss.
 * RU: Переключить профиль с тем же бюджетом. Проверить AGAL2, сэмплеры,
 * привязки текстур, рисование, отказ MRT и потерю устройства. */
bool constrained_guest(FVM_Object *clip,FVM_Object *previous,FVM_Object *plane,FVM_Object *full)
{
    FVM_Context *context=clip->owner;
    FVM_ObjectRootScope original(context,full);
    CHECK(profile_pairs(clip,full,false) && standard_size(clip,full));
    FVM_Value args[6],out,texture;
    args[0]=object(plane);
    fvm_value_string(&args[1],"software");
    fvm_value_string(&args[2],"standardConstrained");
    CHECK(fault(context,call(previous,Request,3,args,out)) &&
        call(clip,Request,3,args,out)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK &&
        !context3d_live(*full));
    FVM_Object *handle=load_object(plane,PlaneContext);
    FVM_ObjectRootScope retained(context,handle);
    FVM_GraphicsDevice *device=context3d_live(*handle);
    CHECK(device && device->standard_constrained && programs(clip,previous,handle,true) &&
        profile_pairs(clip,handle,true) && standard_size(clip,handle));
    CHECK(half_texture(clip,previous,handle,false) && half_texture(clip,previous,handle,true));
    args[0]=object(handle);
    args[1]=number(7);
    fvm_value_string(&args[2],"repeat");
    fvm_value_string(&args[3],"nearest");
    fvm_value_string(&args[4],"mipnone");
    CHECK(call(clip,Sampler,5,args,out)==FVM_OK);
    args[1]=number(8);
    CHECK(fault(context,call(clip,Sampler,5,args,out)));
    args[1]=number(2);
    args[2]=number(2);
    fvm_value_string(&args[3],"bgra");
    fvm_value_boolean(&args[4],true);
    CHECK(call(clip,Texture,5,args,texture)==FVM_OK);
    FVM_ObjectRootScope color(context,texture.object);
    args[1]=number(8);
    args[2]=texture;
    CHECK(fault(context,call(clip,Attach,3,args,out)) && !load_object(handle,ContextTextureFirst+8));
    CHECK(select_texture(clip,handle,texture,1));
    args[1]=number(2);
    args[2]=number(2);
    FVM_Value second;
    CHECK(call(clip,Texture,5,args,second)==FVM_OK);
    FVM_ObjectRootScope extra(context,second.object);
    args[1]=second;
    fvm_value_boolean(&args[2],true);
    args[3]=number(0);
    args[4]=number(0);
    args[5]=number(1);
    CHECK(fault(context,call(clip,Output,6,args,out)) && !device->target.aux_mask);
    CHECK(sample_half(clip,previous,handle) && read_color(device,device->target.texture,1,true));
    CHECK(fvm_stage3d_lose(context,0)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK &&
        !context3d_live(*handle));
    handle=load_object(plane,PlaneContext);
    return handle && context3d_live(*handle) && context3d_live(*handle)->standard_constrained &&
        profile_pairs(clip,handle,true);
}
