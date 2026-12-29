/* Copyright (c) 2026 bhgv
 * [GC:] EN: SWF25 multiple-output selection, raster and teardown.
 * RU: Выбор нескольких выходов SWF25, отрисовка и освобождение.
 */


/* EN: Read all pixels of a selected base face from the CPU provider after
 * guest clear or draw. Check independent expected packed colors per slot.
 * RU: Сверить все пиксели грани после очистки или отрисовки по независимым
 * ожидаемым значениям для каждого слота. */
bool read_color(FVM_GraphicsDevice *device,FVM_GraphicsHandle token,unsigned int slot,bool drawn)
{
    const unsigned char red[]={255,0,0,255};
    const unsigned char red_half[]={0,60,0,0,0,0,0,60};
    const unsigned char sampled[]={0,128,255,255};
    const unsigned char zero[]={0,0,0,0};
    const unsigned char sampled_half[]={0,192,0,56,0,64,0,60};
    const bool wide=slot==0 || slot==3;
    const unsigned char *expected=wide?(drawn?sampled_half:red_half):(drawn?(slot==2?zero:sampled):red);
    const size_t stride=wide?8:4;
    unsigned char data[32];
    CHECK((wide?fvm_graphics_texture_read_half(device,token,slot==3?5:0,0,data,32):
        fvm_graphics_texture_read(device,token,0,0,data,16))==FVM_OK);
    for(size_t i=0;i<4;++i)
    {
        CHECK(!std::memcmp(data+i*stride,expected,stride));
    }
    return true;
}


/* [GC:] EN: Run a four-output transaction for samples=1/2/4/8 and then
 * a sparse pair. Reject the old caller and mismatched or duplicate slots.
 * RU: Выполнить транзакцию четырёх выходов с 1/2/4/8 пробами и разреженную
 * пару. Отклонить старый API, несовместимые цели и дубликаты. */
bool multiple_targets(FVM_Object *modern,FVM_Object *old,FVM_Object *handle,unsigned int samples)
{
    FVM_Context *context=handle->owner;
    FVM_GraphicsDevice *device=context3d_live(*handle);
    fvm_detail::vector<FVM_Value> colors(5);
    FVM_ValueVectorRootScope retained(context,colors);
    FVM_GraphicsHandle tokens[5];
    FVM_Value args[6],out;
    args[0]=object(handle);
    for(unsigned int i=0;i<5;++i)
    {
        const unsigned int format=i==3?2:3;
        args[1]=number(i==4?1:2);
        args[2]=args[1];
        fvm_value_string(&args[format],i==0 || i==3?"rgbaHalfFloat":"bgra");
        fvm_value_boolean(&args[format+1],true);
        CHECK(call(modern,i==3?Cube:Texture,format+2,args,colors[i])==FVM_OK);
        args[1]=number(0);
        args[2]=colors[i];
        CHECK(call(modern,Attach,3,args,out)==FVM_OK &&
            fvm_graphics_texture_get_bound2(device,0,&tokens[i])==FVM_OK);
        args[2]=object(0);
        CHECK(call(modern,Attach,3,args,out)==FVM_OK);
    }
    const unsigned long retained_before=device->info.used_bytes;
    args[1]=colors[0];
    fvm_value_boolean(&args[2],true);
    args[3]=number(samples==1?0:samples);
    args[4]=number(0);
    args[5]=number(1);
    CHECK(fault(context,call(modern,Output,6,args,out)));
    args[5]=number(0);
    CHECK(fault(context,call(old,Output,6,args,out)) && call(modern,Output,6,args,out)==FVM_OK);
    args[5]=number(1);
    CHECK(fault(context,call(modern,Output,6,args,out)));
    args[1]=colors[4];
    CHECK(fault(context,call(modern,Output,6,args,out)));
    args[1]=colors[1];
    args[5]=number(4);
    CHECK(fault(context,call(modern,Output,6,args,out)));
    args[5]=number(1);
    fvm_value_boolean(&args[2],false);
    CHECK(fault(context,call(modern,Output,6,args,out)));
    fvm_value_boolean(&args[2],true);
    args[3]=number(samples==2?4:2);
    CHECK(fault(context,call(modern,Output,6,args,out)));
    args[3]=number(samples==1?0:samples);
    for(unsigned int slot=1;slot<4;++slot)
    {
        args[1]=colors[slot];
        args[4]=number(slot==3?5:0);
        args[5]=number(slot);
        CHECK(call(modern,Output,6,args,out)==FVM_OK &&
            load_object(handle,ContextRenderTarget+slot)==colors[slot].object);
    }
    const unsigned long added=4UL*samples*(4UL+(samples>1?24UL:0UL));
    CHECK(device->info.used_bytes==retained_before+added && device->target.aux_mask==14);
    args[1]=colors[1];
    args[4]=number(0);
    CHECK(fault(context,call(modern,Output,6,args,out)) && device->info.used_bytes==retained_before+added);
    CHECK(triangle(modern,old,handle,true));
    args[1]=number(1);
    args[2]=number(0);
    args[3]=number(0);
    args[4]=number(1);
    CHECK(call(modern,Clear,5,args,out)==FVM_OK);
    CHECK(triangle(modern,old,handle,true));
    for(unsigned int i=0;i<4;++i)
    {
        CHECK(read_color(device,tokens[i],i,false));
    }
    CHECK(sample_half(modern,old,handle,15));
    for(unsigned int i=0;i<4;++i)
    {
        CHECK(read_color(device,tokens[i],i,true));
    }
    CHECK(!device->target.colors_dirty && !device->target.aux[2].dirty);
    const unsigned char replacement[16]={0};
    CHECK(fvm_graphics_texture_upload(device,tokens[1],0,0,replacement,16)==FVM_OK &&
        !!device->target.aux[0].dirty==(samples>1) && !device->target.aux[2].dirty);
    CHECK(sample_half(modern,old,handle,15) && read_color(device,tokens[1],1,true));
    const unsigned long before_back=device->info.used_bytes;
    CHECK(call(modern,Back,1,args,out)==FVM_OK && device->info.used_bytes==before_back-added);
    for(unsigned int i=0;i<4;++i)
    {
        CHECK(!load_object(handle,ContextRenderTarget+i));
    }
    args[1]=colors[0];
    fvm_value_boolean(&args[2],false);
    args[3]=number(samples==1?0:samples);
    args[4]=number(0);
    args[5]=number(0);
    CHECK(call(modern,Output,6,args,out)==FVM_OK);
    args[1]=colors[3];
    args[4]=number(5);
    args[5]=number(3);
    CHECK(call(modern,Output,6,args,out)==FVM_OK && device->target.aux_mask==8);
    args[1]=number(1);
    args[2]=number(0);
    args[3]=number(0);
    args[4]=number(1);
    CHECK(call(modern,Clear,5,args,out)==FVM_OK && sample_half(modern,old,handle,9) &&
        read_color(device,tokens[0],0,true) && read_color(device,tokens[3],3,true));
    CHECK(call(modern,Dispose,1,&colors[3],out)==FVM_OK && !device->target.texture.token &&
        !load_object(handle,ContextRenderTarget) && !load_object(handle,ContextRenderTarget+3));
    return true;
}
