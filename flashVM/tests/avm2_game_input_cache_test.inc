/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original ABC cached-sample tests, including ring wrap and output failure.
 * RU: Авторские проверки кэша через ABC, перезаписи кольца и отказа записи.
 */


/* [GC:] EN: Configure cache via the caller's own ABC, with selected control IDs.
 * RU: Настроить кэш из ABC вызывающего, с выбранными ID контролов. */
FVM_Result start_cache(FVM_Object *clip,const FVM_Value &device,int rows,const FVM_Value &ids)
{
    const FVM_Value args[]={device,number(rows),ids};
    FVM_Value out;
    return call(clip,StartCache,3,args,out);
}


/* [GC:] EN: Invoke the default or explicit append form, returning the row count.
 * RU: Вызвать форму с append по умолчанию либо явно, вернуть число строк. */
bool read_cache(FVM_Object *clip,const FVM_Value &device,const FVM_Value &bytes,bool append,unsigned int rows)
{
    FVM_Value args[]={device,bytes,number(1)},out;
    CHECK(call(clip,append?ReadCacheAppend:ReadCache,append?3:2,args,out)==FVM_OK &&
        out.type==FVM_VALUE_NUMBER && out.number==rows);
    return true;
}


/* EN: Decode one binary64 cell in the actual ByteArray endian.
 * RU: Декодировать одну ячейку binary64 в порядке байтов ByteArray. */
double cache_value(const ByteArray &bytes,size_t offset)
{
    const uint64_t word=read_byte_word(bytes.data.begin()+offset,8,bytes.little);
    double value=0;
    std::memcpy(&value,&word,sizeof(value));
    return value;
}


/* [GC:] EN: Attempt a shrinking write into domain memory; neither cursor nor
 * samples may change. Remove the subscription after this negative test.
 * RU: Попытаться уменьшить память домена; курсор и выборки не меняются.
 * Удалить подписку после отрицательной проверки. */
bool cached_domain_failure(FVM_Object *clip,const FVM_Value &device,const FVM_Value &data,ByteArray &bytes)
{
    FVM_Context *context=clip->owner;
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    FVM_Value domain,out,empty;
    CHECK(plan && application_domain(*plan->resource,domain)==FVM_OK);
    FVM_ObjectRootScope root(context,domain.object);
    bytes.data.resize(1024);
    bytes.data[0]=0x9a;
    bytes.position=13;
    CHECK(set_domain_memory(*domain.object,data)==FVM_OK && bytes.domain_subscribed());
    const FVM_Value args[]={device,data};
    CHECK(fault(context,call(clip,ReadCache,2,args,out),NativeRangeError) &&
        bytes.data.size()==1024 && bytes.data[0]==0x9a && bytes.position==13);
    fvm_value_undefined(&empty);
    CHECK(set_domain_memory(*domain.object,empty)==FVM_OK && !bytes.domain_subscribed());
    return true;
}


/* [GC:] EN: Probe FP11.8 admission, exact ordering, ring overflow, NaNs,
 * both endian modes, append, draining, stop and lifecycle boundaries.
 * RU: Проверить допуск FP11.8, порядок, переполнение, NaN, оба порядка
 * байтов, append, извлечение, остановку и границы времени жизни. */
bool cached_samples(FVM_Object *clip,FVM_Object *old,const FVM_Value &klass)
{
    FVM_Context *context=clip->owner;
    FVM_Value device_class,device,ids,data,out;
    CHECK(resolve(clip,"flash.ui::GameInputDevice",device_class)==FVM_OK);
    FVM_ObjectRootScope class_root(context,device_class.object);
    CHECK(numeric(clip,ReadBufferMax,device_class,32000) &&
        present(clip,Has,device_class,"MAX_BUFFER_SIZE",true) &&
        present(old,In,device_class,"MAX_BUFFER_SIZE",false) &&
        fault(context,call(old,ReadBufferMax,1,&device_class,out)));
    FVM_GameInputControlInfo axes[2];
    std::memset(axes,0,sizeof(axes));
    for(unsigned int i=0;i<2;++i)
    {
        axes[i].struct_size=sizeof(axes[i]);
        axes[i].minimum=-1;
        axes[i].maximum=1;
        std::strcpy(axes[i].id,i?"AXIS_1":"AXIS_0");
    }
    FVM_GameInputHandle handle=0;
    CHECK(fvm_game_input_set_available(context,1)==FVM_OK &&
        fvm_game_input_attach(context,"pad-cache","Cache pad",2,axes,&handle)==FVM_OK &&
        at(clip,DeviceAt,klass,0,device)==FVM_OK);
    FVM_ObjectRootScope root(context,device.object);
    CHECK(present(clip,Has,device,"startCachingSamples",true) &&
        present(clip,In,device,"getCachedSamples",true) &&
        present(old,Has,device,"stopCachingSamples",false) &&
        present(old,In,device,"getCachedSamples",false));
    FVM_Value bound;
    CHECK(call(clip,BindCache,1,&device,bound)==FVM_OK);
    FVM_ObjectRootScope bound_root(context,bound.object);
    CHECK(numeric(clip,Length,bound,2) && fault(context,call(old,BindCache,1,&device,out)) &&
        new_vector(context,VectorStringType,2,false,ids)==FVM_OK);
    FVM_ObjectRootScope ids_root(context,ids.object);
    VectorValue *selected=vector_value(context,ids);
    CHECK(selected && fvm_value_string(&selected->elements[0],"AXIS_1")==FVM_OK &&
        fvm_value_string(&selected->elements[1],"AXIS_0")==FVM_OK);
    CHECK(new_byte_array(context,3,data)==FVM_OK);
    FVM_ObjectRootScope data_root(context,data.object);
    ByteArray *bytes=byte_array(context,data);
    CHECK(bytes && fault(context,start_cache(clip,device,3,ids),NativeIOError) &&
        enable(clip,device,true)==FVM_OK && interval(clip,device,10)==FVM_OK &&
        fault(context,start_cache(old,device,3,ids)) &&
        fault(context,start_cache(clip,device,0,ids),NativeRangeError) &&
        start_cache(clip,device,3,ids)==FVM_OK);
    double row[]={0.1,0.2};
    CHECK(fvm_game_input_offer(context,handle,0,2,row)==FVM_OK);
    row[0]=0.9;
    CHECK(fvm_game_input_offer(context,handle,5,2,row)==FVM_OK);
    row[0]=0.3;
    CHECK(fvm_game_input_offer(context,handle,10,2,row)==FVM_OK);
    row[1]=0.4;
    CHECK(fvm_game_input_offer(context,handle,20,2,row)==FVM_OK);
    row[0]=0.5;
    CHECK(fvm_game_input_offer(context,handle,30,2,row)==FVM_OK);
    CHECK(fault(context,start_cache(clip,device,2001,ids),NativeMemoryError));
    CHECK(fvm_value_string(&selected->elements[1],"NO_SUCH_CONTROL")==FVM_OK &&
        fault(context,start_cache(clip,device,3,ids),NativeArgumentError) &&
        fvm_value_string(&selected->elements[1],"AXIS_0")==FVM_OK);
    FVM_Value bad[]={device,number(8)};
    CHECK(fault(context,call(clip,ReadCache,2,bad,out),NativeTypeError));
    fvm_value_undefined(&bad[1]);
    CHECK(fault(context,call(clip,ReadCache,2,bad,out),NativeArgumentError));
    CHECK(cached_domain_failure(clip,device,data,*bytes));
    CHECK(read_cache(clip,device,data,false,3) && bytes->data.size()==48 && bytes->position==48);
    CHECK(cache_value(*bytes,0)==0.2 && cache_value(*bytes,8)==0.3 &&
        cache_value(*bytes,16)==0.4 && cache_value(*bytes,24)!=cache_value(*bytes,24) &&
        cache_value(*bytes,32)!=cache_value(*bytes,32) && cache_value(*bytes,40)==0.5);
    bytes->position=1;
    CHECK(read_cache(clip,device,data,true,0) && bytes->data.size()==48 && bytes->position==48);
    CHECK(read_cache(clip,device,data,false,0) && bytes->data.empty() && bytes->position==0);
    /* EN: New first row must be absolute even if identical to the last drain.
     * RU: Новая первая строка абсолютна, даже если равна последней извлечённой. */
    CHECK(fvm_game_input_offer(context,handle,40,2,row)==FVM_OK &&
        call(clip,StopCache,1,&device,out)==FVM_OK);
    row[0]=0.8;
    CHECK(fvm_game_input_offer(context,handle,50,2,row)==FVM_OK);
    bytes->little=true;
    bytes->data.resize(3);
    bytes->data[0]=0xab;
    bytes->data[1]=0xcd;
    bytes->data[2]=0xef;
    bytes->position=1;
    CHECK(read_cache(clip,device,data,true,1) && bytes->data.size()==19 && bytes->position==19 &&
        bytes->data[0]==0xab && bytes->data[1]==0xcd && bytes->data[2]==0xef &&
        cache_value(*bytes,3)==0.4 && cache_value(*bytes,11)==0.5);
    CHECK(read_cache(clip,device,data,false,0) && bytes->data.empty());
    CHECK(start_cache(clip,device,2000,ids)==FVM_OK && interval(clip,device,0)==FVM_OK &&
        fvm_game_input_offer(context,handle,60,2,row)==FVM_OK);
    row[0]=-0.5;
    CHECK(fvm_game_input_offer(context,handle,61,2,row)==FVM_OK &&
        read_cache(clip,device,data,false,0) && fvm_movieclip_advance(context,clip,1)==FVM_OK);
    CHECK(enable(clip,device,false)==FVM_OK && fault(context,call(clip,StopCache,1,&device,out),NativeError) &&
        fvm_game_input_publish(context,handle,2,row)==FVM_OK && enable(clip,device,true)==FVM_OK);
    CHECK(fvm_game_input_set_usable(context,handle,0)==FVM_OK &&
        fvm_game_input_publish(context,handle,2,row)==FVM_UNSUPPORTED &&
        fvm_game_input_set_usable(context,handle,1)==FVM_OK);
    CHECK(read_cache(clip,device,data,false,1) && bytes->data.size()==16 &&
        cache_value(*bytes,0)==0.4 && cache_value(*bytes,8)==-0.5);
    CHECK(fvm_game_input_detach(context,handle)==FVM_OK &&
        fault(context,call(clip,StopCache,1,&device,out),NativeError) &&
        fvm_game_input_set_available(context,0)==FVM_OK);
    return true;
}
