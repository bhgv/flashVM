/* Copyright (c) 2026 bhgv
 * [GC:] EN: Guest SWF25/26 render-to-texture transitions on one device.
 * RU: Смена целей текстур SWF25/26 на одном устройстве через код гостя.
 */


/* [GC:] EN: Select one texture via its caller's ABC. Keep all temporaries rooted
 * in preserve_targets. A rejected selection must not replace managed edges.
 * RU: Выбор текстуры через ABC вызывающего. Корни хранятся в preserve_targets.
 * Отказ не должен заменять управляемые связи. */
bool select_texture(FVM_Object *clip,FVM_Object *handle,const FVM_Value &texture,
    unsigned int samples,bool depth=true,unsigned int face=0)
{
    FVM_Value args[5],out;
    args[0]=object(handle);
    args[1]=texture;
    fvm_value_boolean(&args[2],depth);
    args[3]=number(samples==1?0:samples);
    args[4]=number(face);
    const FVM_Result result=call(clip,Target,5,args,out);
    return face?fault(handle->owner,result):result==FVM_OK;
}


/* [GC:] EN: Clear planes independently with red, depth zero and S8=173.
 * RU: Независимая очистка плоскостей красным, глубиной ноль и S8=173. */
bool planes(FVM_Object *clip,FVM_Object *handle,unsigned int mask)
{
    FVM_Value args[8],out;
    args[0]=object(handle);
    args[1]=number(1);
    args[2]=number(0);
    args[3]=number(0);
    args[4]=number(1);
    args[5]=number(0);
    args[6]=number(173);
    args[7]=number(mask);
    return call(clip,Masked,8,args,out)==FVM_OK;
}


/* EN: Inspect every D24S8 sample, independent of target storage pointers.
 * RU: Проверить каждую пробу D24S8 независимо от адреса вложения. */
bool depth_bytes(FVM_GraphicsDevice *device,unsigned int count,bool zero,unsigned int stencil)
{
    unsigned char data[4*4*8];
    const unsigned int d=zero?0:255;
    CHECK(count<=32 && device->target.depth_bytes==4U*count &&
        fvm_graphics_device_read_reference_depth(device,data,sizeof(data))==FVM_OK);
    for(unsigned int i=0;i<4*count;i+=4)
    {
        CHECK(data[i]==d && data[i+1]==d && data[i+2]==d && data[i+3]==stencil);
    }
    return true;
}


/* [GC:] EN: Check both directions of the caller gate, masked clear, failed
 * replacement, mixed color formats, incompatible transitions and teardown.
 * RU: Обе стороны проверки вызывающего, очистка маской, неудачная замена,
 * разные форматы цвета, несовместимые переходы и завершение. */
bool preserve_targets(FVM_Object *modern,FVM_Object *previous,FVM_Object *old,
    FVM_Object *handle,unsigned int samples,bool relaxed)
{
    FVM_Context *context=handle->owner;
    FVM_GraphicsDevice *device=context3d_live(*handle);
    fvm_detail::vector<FVM_Value> colors(3);
    FVM_ValueVectorRootScope retained(context,colors);
    FVM_Value args[5],out,bitmap;
    args[0]=object(handle);
    for(unsigned int i=0;i<3;++i)
    {
        args[1]=number(i==2?1:2);
        args[2]=args[1];
        fvm_value_string(&args[3],i==0?"rgbaHalfFloat":"bgra");
        fvm_value_boolean(&args[4],true);
        CHECK(call(modern,Texture,5,args,colors[i])==FVM_OK);
    }
    fvm_detail::vector<unsigned char> pixels(16);
    CHECK(fvm_bitmap_create_pixels(context,2,2,true,pixels,&bitmap)==FVM_OK);
    FVM_ObjectRootScope bitmap_root(context,bitmap.object);
    args[1]=bitmap;
    const unsigned int n=4*samples;
    const unsigned long base=device->info.used_bytes;
    CHECK(select_texture(modern,handle,colors[1],samples) && planes(modern,handle,1));
    const FVM_GraphicsHandle token=device->target.texture;
    CHECK(select_texture(modern,handle,colors[0],samples) && planes(modern,handle,6) &&
        depth_bytes(device,n,true,173));
    const unsigned long before=device->info.used_bytes;
    CHECK(select_texture(modern,handle,colors[1],samples,true,5) &&
        load_object(handle,ContextRenderTarget)==colors[0].object &&
        device->info.used_bytes==before && depth_bytes(device,n,true,173));
    CHECK(select_texture(modern,handle,colors[1],samples) &&
        device->info.used_bytes==base+4UL*n*(samples==1?1UL:2UL) &&
        depth_bytes(device,n,relaxed,relaxed?173:0) && read_color(device,token,1,false));
    const unsigned long limit=device->config.byte_limit;
    device->config.byte_limit=device->info.used_bytes;
    args[1]=colors[0];
    fvm_value_boolean(&args[2],true);
    args[3]=number(8);
    args[4]=number(0);
    const FVM_Result failed=call(modern,Target,5,args,out);
    device->config.byte_limit=limit;
    CHECK(failed==FVM_OUT_OF_MEMORY && load_object(handle,ContextRenderTarget)==colors[1].object &&
        depth_bytes(device,n,relaxed,relaxed?173:0) && read_color(device,token,1,false));
    args[1]=bitmap;
    CHECK(fault(context,call(previous,Capture,2,args,out)));
    if(relaxed)
    {
        CHECK(call(modern,Capture,2,args,out)==FVM_OK && fvm_bitmap_pixels(bitmap.object)->pixels[0]==255);
        CHECK(sample_half(modern,previous,handle) && read_color(device,token,1,true));
    }
    else
    {
        CHECK(fault(context,call(modern,Capture,2,args,out)) && triangle(modern,old,handle,true));
    }
    CHECK(planes(modern,handle,1) && depth_bytes(device,n,relaxed,relaxed?173:0) &&
        read_color(device,token,1,false) && call(previous,Capture,2,args,out)==FVM_OK);
    CHECK(planes(modern,handle,2) && depth_bytes(device,n,true,relaxed?173:0));
    CHECK(planes(modern,handle,4) && depth_bytes(device,n,true,173));
    CHECK(select_texture(previous,handle,colors[0],samples) && depth_bytes(device,n,false,0) &&
        fault(context,call(modern,Capture,2,args,out)));
    CHECK(planes(previous,handle,6) && select_texture(modern,handle,colors[1],samples) &&
        depth_bytes(device,n,false,0));
    CHECK(planes(modern,handle,6) && select_texture(modern,handle,colors[2],samples) &&
        depth_bytes(device,samples,false,0));
    const unsigned int other=samples==2?1:2;
    CHECK(planes(modern,handle,6) && select_texture(modern,handle,colors[2],other) &&
        depth_bytes(device,other,false,0));
    CHECK(planes(modern,handle,6) && select_texture(modern,handle,colors[2],other,false) &&
        !fvm_graphics_device_has_reference_depth(device) &&
        select_texture(modern,handle,colors[2],other) && depth_bytes(device,other,false,0));
    CHECK(planes(modern,handle,6) && call(modern,Back,1,args,out)==FVM_OK &&
        !handle->indexed[ContextRelaxedTarget].boolean &&
        select_texture(modern,handle,colors[2],other) && depth_bytes(device,other,false,0));
    if(samples==8)
    {
        /* EN: Leave an active scope across the impending loss.
         * RU: Оставить активную цель до потери контекста. */
        CHECK(planes(modern,handle,6));
    }
    else
    {
        CHECK(call(modern,Back,1,args,out)==FVM_OK);
    }
    return true;
}
