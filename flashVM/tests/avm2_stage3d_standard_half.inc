/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original SWF25 half texture checks for avm2_stage3d_standard.
 * RU: Авторские проверки half-текстур SWF25 для avm2_stage3d_standard.
 */


/* EN: Check read, reflection and immutable format on clip's own API.
 * RU: Проверить чтение, отражение и неизменность по API фильма clip. */
bool format_gate(FVM_Object *clip,bool admitted)
{
    FVM_Value out;
    CHECK(call(clip,Has,0,0,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && !!out.boolean==admitted);
    CHECK(call(clip,In,0,0,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && !!out.boolean==admitted);
    CHECK(fault(clip->owner,call(clip,Write,0,0,out)));
    const FVM_Result read=call(clip,Format,0,0,out);
    return admitted ? read==FVM_OK && load_name(out,"rgbaHalfFloat") : fault(clip->owner,read);
}


/* EN: Check that clip cannot bypass the gate with a literal factory argument.
 * RU: Проверить запрет обхода допуска строковым аргументом фабрики. */
bool no_half(FVM_Object *clip,FVM_Object *handle)
{
    FVM_Value args[5],out;
    args[0]=object(handle);
    args[1]=number(2);
    args[2]=number(2);
    fvm_value_string(&args[3],"rgbaHalfFloat");
    fvm_value_boolean(&args[4],true);
    return fault(clip->owner,call(clip,Texture,5,args,out));
}


/* [GC:] EN: Test the last face and smallest mip of a guest half texture.
 * Upload via modern ABC, try older ABC on the same handle, compare the
 * packed provider bytes after success and failure, then exercise MSAA.
 * RU: Проверить последнюю грань и минимальный mip гостевой half-текстуры.
 * Загрузить через новый ABC, проверить старый ABC с тем же объектом,
 * сравнить байты после успеха и отказа, затем проверить MSAA. */
bool half_texture(FVM_Object *modern,FVM_Object *old,FVM_Object *handle,bool cube)
{
    FVM_Context *context=handle->owner;
    FVM_Value args[5],out,texture,source,bitmap;
    const unsigned int face=cube?5:0;
    const unsigned int format=cube?2:3;
    args[0]=object(handle);
    args[1]=number(2);
    args[2]=number(2);
    fvm_value_string(&args[format],"rgbaHalfFloat");
    fvm_value_boolean(&args[format+1],true);
    CHECK(call(modern,cube?Cube:Texture,format+2,args,texture)==FVM_OK && texture.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope retained(context,texture.object);
    args[1]=number(0);
    args[2]=texture;
    CHECK(fault(context,call(old,Attach,3,args,out)) && call(modern,Attach,3,args,out)==FVM_OK);
    FVM_GraphicsDevice *device=context3d_live(*handle);
    FVM_GraphicsHandle token;
    CHECK(fvm_graphics_texture_get_bound2(device,0,&token)==FVM_OK && token.token);
    args[2]=object(0);
    CHECK(call(modern,Attach,3,args,out)==FVM_OK);
    CHECK(new_byte_array(context,0,source)==FVM_OK);
    FVM_ObjectRootScope source_root(context,source.object);
    ByteArray *bytes=byte_array(context,source);
    /* EN: Offset 1, -2, minimum positive half, -0, maximum finite half.
     * RU: Смещение 1, -2, минимум положительного half, -0, максимум half. */
    const unsigned char raw[]={99,0,0,0,192,0,0,128,51,0,0,0,128,0,224,127,71};
    const unsigned char expected[]={0,192,1,0,0,128,255,123};
    unsigned char actual[8],base[32];
    bytes->data.resize(sizeof(raw));
    for(size_t i=0;i<sizeof(raw);++i)
    {
        bytes->data[i]=raw[i];
    }
    bytes->little=true;
    bytes->position=7;
    args[0]=texture;
    args[1]=source;
    args[2]=number(1);
    args[3]=number(cube?face:1);
    args[4]=number(1);
    const Method method=cube?BytesCube:Bytes2D;
    const size_t count=cube?5:4;
    CHECK(fault(context,call(old,method,count,args,out)) && call(modern,method,count,args,out)==FVM_OK &&
        bytes->position==7 && bytes->little &&
        fvm_graphics_texture_read_half(device,token,face,1,actual,sizeof(actual))==FVM_OK &&
        !std::memcmp(expected,actual,sizeof(actual)));
    bytes->read_end=sizeof(raw)-1;
    CHECK(fault(context,call(modern,method,count,args,out)));
    bytes->read_end=sizeof(raw);
    bytes->data[4]=64;
    const unsigned char bad[]={72,127,255};
    for(size_t i=0;i<sizeof(bad);++i)
    {
        bytes->data[16]=bad[i];
        CHECK(fault(context,call(modern,method,count,args,out)) &&
            fvm_graphics_texture_read_half(device,token,face,1,actual,sizeof(actual))==FVM_OK &&
            !std::memcmp(expected,actual,sizeof(actual)) && bytes->position==7);
    }
    if(!cube)
    {
        fvm_detail::vector<unsigned char> pixels(4);
        pixels[0]=255;
        pixels[1]=0;
        pixels[2]=255;
        pixels[3]=0;
        CHECK(fvm_bitmap_create_pixels(context,1,1,true,pixels,&bitmap)==FVM_OK);
        FVM_ObjectRootScope bitmap_root(context,bitmap.object);
        args[1]=bitmap;
        args[2]=number(1);
        const unsigned char magenta[]={0,60,0,0,0,60,0,0};
        CHECK(call(modern,Bitmap,3,args,out)==FVM_OK &&
            fvm_graphics_texture_read_half(device,token,face,1,actual,sizeof(actual))==FVM_OK &&
            !std::memcmp(magenta,actual,sizeof(actual)));
    }
    args[0]=object(handle);
    args[1]=number(2);
    args[2]=number(2);
    args[3]=number(0);
    fvm_value_boolean(&args[4],false);
    CHECK(call(modern,Configure,5,args,out)==FVM_OK);
    args[1]=texture;
    fvm_value_boolean(&args[2],true);
    args[3]=number(4);
    args[4]=number(face);
    CHECK(fault(context,call(old,Target,5,args,out)));
    CHECK(call(modern,Target,5,args,out)==FVM_OK);
    args[1]=number(1);
    args[2]=number(0);
    args[3]=number(0);
    args[4]=number(1);
    CHECK(fault(context,call(old,Clear,5,args,out)) && call(modern,Clear,5,args,out)==FVM_OK &&
        fvm_graphics_texture_read_half(device,token,face,0,base,sizeof(base))==FVM_OK);
    const unsigned char red[]={0,60,0,0,0,0,0,60};
    for(size_t i=0;i<sizeof(base);i+=sizeof(red))
    {
        CHECK(!std::memcmp(red,base+i,sizeof(red)));
    }
    CHECK(sample_half(modern,old,handle) && call(modern,Back,1,args,out)==FVM_OK &&
        fvm_graphics_texture_read_half(device,token,face,0,base,sizeof(base))==FVM_OK);
    const unsigned char sampled[]={0,192,0,56,0,64,0,60};
    for(size_t i=0;i<sizeof(base);i+=sizeof(sampled))
    {
        CHECK(!std::memcmp(sampled,base+i,sizeof(sampled)));
    }
    return call(modern,Dispose,1,&texture,out)==FVM_OK;
}
