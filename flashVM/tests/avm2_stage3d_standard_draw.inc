/* Copyright (c) 2026 bhgv
 * [GC:] EN: SWF25 draw from a guest RGBA16F sampler to a multisample target.
 * RU: Отрисовка SWF25 из RGBA16F гостя в мультисэмплированную цель.
 */


/* [GC:] EN: Submit geometry through modern ABC to the loaded context. A
 * legacy caller must not submit the same indices to a Standard device.
 * RU: Подать геометрию через новый ABC. Старый вызывающий не должен
 * исполнять те же индексы на устройстве Standard. */
bool triangle(FVM_Object *modern,FVM_Object *old,FVM_Object *handle,bool reject=false)
{
    FVM_Context *context=handle->owner;
    FVM_Value args[5],out,vertex,index,points,indices;
    args[0]=object(handle);
    args[1]=number(3);
    args[2]=number(4);
    CHECK(call(modern,Vertex,3,args,vertex)==FVM_OK);
    FVM_ObjectRootScope va(context,vertex.object);
    CHECK(call(modern,Index,2,args,index)==FVM_OK);
    FVM_ObjectRootScope ib(context,index.object);
    CHECK(new_vector(context,VectorNumberType,12,false,points)==FVM_OK);
    FVM_ObjectRootScope pv(context,points.object);
    CHECK(new_vector(context,VectorUIntType,3,false,indices)==FVM_OK);
    FVM_ObjectRootScope iv(context,indices.object);
    const double position[]={-1,-1,0,1, 3,-1,0,1, -1,3,0,1};
    for(size_t i=0;i<12;++i)
    {
        vector_value(context,points)->elements.set(i, number(position[i]));
    }
    for(size_t i=0;i<3;++i)
    {
        vector_value(context,indices)->elements.set(i, number(i));
    }
    args[0]=vertex;
    args[1]=points;
    args[2]=number(0);
    args[3]=number(3);
    CHECK(call(modern,Fill,4,args,out)==FVM_OK);
    args[0]=index;
    args[1]=indices;
    CHECK(call(modern,Fill,4,args,out)==FVM_OK);
    args[0]=object(handle);
    args[1]=number(0);
    args[2]=vertex;
    args[3]=number(0);
    fvm_value_string(&args[4],"float4");
    CHECK(call(modern,Attribute,5,args,out)==FVM_OK);
    args[1]=index;
    CHECK(fault(context,call(old,Draw,2,args,out)));
    if(reject)
    {
        return fault(context,call(modern,Draw,2,args,out));
    }
    CHECK(call(modern,Draw,2,args,out)==FVM_OK);
    return true;
}


/* [GC:] EN: Select fs7/v7 on Standard Constrained or fs15/v9 on Standard.
 * Render a 1x1 half texture into the current target.
 * All resource creation and calls use the two movies' guest closures.
 * RU: Выбрать fs7/v7 в Standard Constrained либо fs15/v9 в Standard.
 * Вывести half-текстуру 1x1. Ресурсы и вызовы проходят через замыкания фильмов. */
bool sample_half(FVM_Object *modern,FVM_Object *old,FVM_Object *handle,unsigned int mask=1)
{
    FVM_Context *context=handle->owner;
    FVM_Value args[5],out,texture,bytes,program,vertex,fragment;
    args[0]=object(handle);
    args[1]=number(1);
    args[2]=number(1);
    fvm_value_string(&args[3],"rgbaHalfFloat");
    fvm_value_boolean(&args[4],false);
    CHECK(call(modern,Texture,5,args,texture)==FVM_OK);
    FVM_ObjectRootScope sample(context,texture.object);
    CHECK(new_byte_array(context,0,bytes)==FVM_OK);
    FVM_ObjectRootScope source(context,bytes.object);
    const unsigned char color[]={0,0,0,192,0,0,0,63,0,0,0,64,0,0,128,63};
    ByteArray *pixels=byte_array(context,bytes);
    pixels->data.resize(sizeof(color));
    for(size_t i=0;i<sizeof(color);++i)
    {
        pixels->data[i]=color[i];
    }
    pixels->little=true;
    args[0]=texture;
    args[1]=bytes;
    args[2]=number(0);
    args[3]=number(0);
    CHECK(call(modern,Bytes2D,4,args,out)==FVM_OK);
    args[0]=object(handle);
    const bool limited=context3d_live(*handle)->standard_constrained!=0;
    const unsigned int sampler=limited?7:15;
    args[1]=number(sampler);
    args[2]=texture;
    CHECK(call(modern,Attach,3,args,out)==FVM_OK && call(modern,Create,1,args,program)==FVM_OK);
    FVM_ObjectRootScope shader(context,program.object);
    CHECK(new_byte_array(context,0,vertex)==FVM_OK);
    FVM_ObjectRootScope vs(context,vertex.object);
    CHECK(new_byte_array(context,0,fragment)==FVM_OK);
    FVM_ObjectRootScope fs(context,fragment.object);
    const Operand va0={AGAL_ATTRIBUTE,0,IDENTITY},vc0={AGAL_CONSTANT,0,IDENTITY};
    const Operand uv={AGAL_VARYING,static_cast<unsigned char>(limited?7:9),IDENTITY},unused={0,0,0};
    Movie v,f;
    begin(&v,0);
    begin(&f,1);
    v.data[1]=2;
    f.data[1]=2;
    emit(&v,AGAL_MOV,AGAL_OUTPUT,0,15,va0,unused);
    emit(&v,AGAL_MOV,AGAL_VARYING,uv.reg,15,vc0,unused);
    const Operand sample_color={AGAL_TEMP,0,IDENTITY},zero={AGAL_CONSTANT,0,IDENTITY};
    emit_tex(&f,AGAL_TEMP,0,15,uv,sampler,0,0,0,0,0);
    if(limited)
    {
        const Operand scalar={AGAL_VARYING,7,0};
        emit(&f,AGAL_DDX,AGAL_TEMP,25,15,uv,unused);
        emit(&f,AGAL_IFE,0,0,0,scalar,scalar);
        emit(&f,AGAL_MOV,AGAL_TEMP,24,15,sample_color,unused);
        emit(&f,AGAL_EIF,0,0,0,unused,unused);
    }
    for(unsigned int i=0;i<4;++i)
    {
        if(mask & (1U<<i))
        {
            emit(&f,AGAL_MOV,AGAL_OUTPUT,i,15,i==2?zero:sample_color,unused);
        }
    }
    CHECK(set_wire(context,vertex,v) && set_wire(context,fragment,f));
    args[0]=program;
    args[1]=vertex;
    args[2]=fragment;
    CHECK(call(modern,Upload,3,args,out)==FVM_OK);
    args[0]=object(handle);
    args[1]=program;
    CHECK(call(modern,Bind,2,args,out)==FVM_OK && fvm_gc_collect(context,0)==FVM_OK);
    CHECK(triangle(modern,old,handle));
    return call(modern,Dispose,1,&texture,out)==FVM_OK;
}
