/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original SWF18 guest fixtures for shared ByteArray codecs and conditional publication.
 * RU: Собственные гостевые фикстуры SWF18 кодеков общей ByteArray и условной публикации.
 */
#include "avm2_fixture.hpp"
#include "avm2_shared_audio_fixture.hpp"
#include "../src/avm2/abc_ids.h"
#include "../src/avm2/activation.hpp"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/byte_array_shared.hpp"
#include "../src/avm2/domain_memory.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/library_values.hpp"
#include "../src/avm2/loader.hpp"
#include "../src/swf/sound_analysis.h"
#include "../src/core/object_root_scope.hpp"
#include "flashvm/exception.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstring>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "SharedCodecs:%d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
using namespace fvm_avm2;
using avm2_test::Bytes;
enum Slot
{
    Share=1, Shared, Position, SetPosition, Length, SetLength, Encoding, WriteUTF, ReadUTF,
    WriteUTFBytes, ReadUTFBytes, ToString, WriteMulti, ReadMulti, WriteObject, ReadObject,
    Compress, Uncompress, Deflate, Inflate, IndexSet, ComputeSpectrum, Construct0, Construct1, LoadSound, Extract, End
};
enum Operation { ReadProperty, WriteProperty, Call, Construct };
struct Member
{
    const char *name; /* Guest member / Гостевой член. */
    Operation op;     /* Opcode form / Вид opcode. */
    unsigned int argc; /* Explicit member arguments / Аргументы члена. */
};
const Member Members[]={
    {"shareable",WriteProperty,1},{"shareable",ReadProperty,0},{"position",ReadProperty,0},
    {"position",WriteProperty,1},{"length",ReadProperty,0},{"length",WriteProperty,1},
    {"objectEncoding",WriteProperty,1},{"writeUTF",Call,1},{"readUTF",Call,0},
    {"writeUTFBytes",Call,1},{"readUTFBytes",Call,1},{"toString",Call,0},
    {"writeMultiByte",Call,2},{"readMultiByte",Call,2},{"writeObject",Call,1},
    {"readObject",Call,0},{"compress",Call,1},{"uncompress",Call,1},
    {"deflate",Call,0},{"inflate",Call,0},{"0",WriteProperty,1},{"computeSpectrum",Call,1},{"unused",Construct,0},{"unused",Construct,1},
    {"load",Call,1},{"extract",Call,3}
};


/* EN: Emit independent ABC closures with real property and method opcodes.
 * RU: Создать отдельные ABC-замыкания с реальными opcode свойств и методов. */
Bytes film()
{
    const unsigned int n=End-1;
    const unsigned char prefix[]={16,0,46,0,0,0,0};
    Bytes abc(prefix,prefix+sizeof(prefix));
    abc.push_back(n+End);
    for (size_t i=0;i<n;++i)
    {
        avm2_test::string(abc,Members[i].name);
    }
    for (unsigned int i=1;i<End;++i)
    {
        char label[32];
        std::sprintf(label,"closure%u",i);
        avm2_test::string(abc,label);
    }
    const unsigned char ns[]={2,0x16,0,0};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    abc.push_back(n+End);
    for (unsigned int i=1;i<n+End;++i)
    {
        const unsigned char q[]={7,1,static_cast<unsigned char>(i)};
        abc.insert(abc.end(),q,q+sizeof(q));
    }
    abc.push_back(End);
    abc.push_back(0);
    abc.insert(abc.end(),3,0);
    for (unsigned int i=1;i<End;++i)
    {
        const unsigned int argc=Members[i-1].argc+1;
        abc.push_back(argc);
        abc.insert(abc.end(),argc+3,0);
    }
    const unsigned char script[]={0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    for (unsigned int i=1;i<End;++i)
    {
        const unsigned char trait[]={static_cast<unsigned char>(n+i),0,static_cast<unsigned char>(i),0,0};
        abc.insert(abc.end(),trait,trait+sizeof(trait));
    }
    abc.push_back(End);
    Bytes init;
    init.push_back(0xd0);
    init.push_back(0x30);
    for (unsigned int i=1;i<End;++i)
    {
        const unsigned char code[]={0xd0,0x40,static_cast<unsigned char>(i),0x6d,static_cast<unsigned char>(i)};
        init.insert(init.end(),code,code+sizeof(code));
    }
    init.push_back(0x47);
    avm2_test::body(abc,0,2,1,0,1,&init[0],init.size());
    for (unsigned int i=1;i<End;++i)
    {
        const Member &m=Members[i-1];
        Bytes code;
        code.push_back(0xd1);
        for (unsigned int j=0;j<m.argc;++j)
        {
            if (j<2)
            {
                code.push_back(0xd2+j);
            }
            else
            {
                code.push_back(0x62);
                code.push_back(j+2);
            }
        }
        code.push_back(m.op==ReadProperty?0x66:m.op==WriteProperty?0x61:m.op==Construct?0x42:0x46);
        if (m.op!=Construct)
        {
            code.push_back(i);
        }
        if (m.op==Call || m.op==Construct)
        {
            code.push_back(m.argc);
        }
        code.push_back(m.op==WriteProperty?0x47:0x48);
        avm2_test::body(abc,i,5,m.argc+2,1,1,&code[0],code.size());
    }
    return avm2_test::movie(abc,0,false,18);
}


/* EN: Invoke a rooted closure with the active caller profile.
 * RU: Вызвать удерживаемое замыкание в активном профиле вызывающего. */
FVM_Result call(FVM_Object *clip,Slot slot,const FVM_Value &receiver,const FVM_Value *args,FVM_Value &out)
{
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if (!plan || plan->entries.size()!=1 || plan->entries[0].state.values.size()!=End)
    {
        return FVM_ERROR;
    }
    FVM_Value undefined,values[4];
    fvm_value_undefined(&undefined);
    values[0]=receiver;
    const size_t count=Members[slot-1].argc;
    for (size_t i=0;i<count;++i)
    {
        values[i+1]=args[i];
    }
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner,plan->entries[0].state.values[slot].object,undefined,count+1,values,
        1024*1024,0,work,out);
}


/* EN: Set numeric owner metadata through guest code.
 * RU: Установить числовой параметр владельца через гостевой код. */
bool set_number(FVM_Object *root,Slot slot,const FVM_Value &bytes,double value)
{
    FVM_Value arg,out;
    fvm_value_number(&arg,value);
    CHECK(call(root,slot,bytes,&arg,out)==FVM_OK);
    return true;
}


/* EN: Compare counted output, including embedded NUL.
 * RU: Сравнить выход известной длины, включая встроенный NUL. */
bool equal_text(const FVM_Value &out,const char *expected,size_t size)
{
    return out.type==FVM_VALUE_STRING && fvm_value_string_size(&out)==size &&
        (!size || !std::memcmp(out.string,expected,size));
}


/* EN: Verify exact exception and reset pending error.
 * RU: Проверить точное исключение и очистить ошибку. */
bool fault(FVM_Context *context,FVM_Result result,int expected)
{
    FVM_Value error,id;
    CHECK(result==FVM_EXCEPTION && fvm_exception_get(context,&error)==FVM_OK &&
        fvm_object_get(context,error.object,"errorID",&id)==FVM_OK && id.number==expected);
    CHECK(fvm_exception_clear(context)==FVM_OK);
    return true;
}


/* [GC:] EN: Read UTF and charset data through a different facade, compare exact bytes and cursor.
 * RU: Прочитать UTF и кодировки через другое представление, проверить байты и курсор. */
bool text_codecs(FVM_Object *root,const FVM_Value &a,const FVM_Value &b)
{
    FVM_Value args[2],out;
    const char unicode[]="A\xd0\x91\xf0\x9f\x98\x80";
    fvm_value_string(args,unicode);
    CHECK(call(root,WriteUTF,a,args,out)==FVM_OK && call(root,Length,b,0,out)==FVM_OK && out.number==9);
    CHECK(call(root,ReadUTF,b,0,out)==FVM_OK && equal_text(out,unicode,sizeof(unicode)-1));
    CHECK(call(root,Position,a,0,out)==FVM_OK && out.number==9 && call(root,Position,b,0,out)==FVM_OK && out.number==9);
    CHECK(set_number(root,SetLength,a,0) && set_number(root,SetPosition,a,0) && set_number(root,SetPosition,b,0));
    CHECK(call(root,WriteUTFBytes,a,args,out)==FVM_OK && call(root,ToString,b,0,out)==FVM_OK &&
        equal_text(out,unicode,sizeof(unicode)-1) && call(root,Position,b,0,out)==FVM_OK && out.number==0);
    fvm_value_number(args,sizeof(unicode)-1);
    CHECK(call(root,ReadUTFBytes,b,args,out)==FVM_OK && equal_text(out,unicode,sizeof(unicode)-1));
    CHECK(set_number(root,SetLength,a,0) && set_number(root,SetPosition,a,0) && set_number(root,SetPosition,b,0));
    const char cyrillic[]="\xd0\x91\xd0\xb0";
    fvm_value_string(args,cyrillic);
    fvm_value_string(args+1,"windows-1251");
    CHECK(call(root,WriteMulti,a,args,out)==FVM_OK && call(root,Length,b,0,out)==FVM_OK && out.number==2);
    {
        ByteArrayReadAccess access(*byte_array(root->owner,b));
        CHECK(access.data()[0]==0xc1 && access.data()[1]==0xe0);
    }
    fvm_value_number(args,2);
    CHECK(call(root,ReadMulti,b,args,out)==FVM_OK && equal_text(out,cyrillic,sizeof(cyrillic)-1));
    // Prefix says three bytes but payload is absent. Existing prefix consumption is preserved.
    CHECK(set_number(root,SetLength,a,2) && set_number(root,SetPosition,b,0));
    {
        ByteArrayWriteAccess access(*byte_array(root->owner,a));
        access.data()[0]=0;
        access.data()[1]=3;
    }
    CHECK(fault(root->owner,call(root,ReadUTF,b,0,out),2030) && call(root,Position,b,0,out)==FVM_OK && out.number==2);
    return true;
}


/* [GC:] EN: Exercise both AMF stream encodings, rollback and AMF3 self-snapshot.
 * RU: Проверить обе кодировки AMF, откат и снимок самой ByteArray в AMF3. */
bool object_codecs(FVM_Object *root,const FVM_Value &a,const FVM_Value &b)
{
    FVM_Value arg,out;
    for (unsigned int i=0;i<2;++i)
    {
        const unsigned int encoding=i?3:0;
        CHECK(set_number(root,SetLength,a,0) && set_number(root,SetPosition,a,0) && set_number(root,SetPosition,b,0) &&
            set_number(root,Encoding,a,encoding) && set_number(root,Encoding,b,encoding));
        fvm_value_string(&arg,"hello");
        CHECK(call(root,WriteObject,a,&arg,out)==FVM_OK && call(root,ReadObject,b,0,out)==FVM_OK &&
            equal_text(out,"hello",5));
        CHECK(fault(root->owner,call(root,ReadObject,b,0,out),2030));
    }
    CHECK(set_number(root,SetLength,a,0) && set_number(root,SetPosition,a,0));
    fvm_value_string(&arg,"abc");
    CHECK(call(root,WriteUTFBytes,a,&arg,out)==FVM_OK && call(root,WriteObject,a,&a,out)==FVM_OK &&
        set_number(root,SetPosition,b,3) && call(root,ReadObject,b,0,out)==FVM_OK);
    FVM_ObjectRootScope copy(root->owner,out.object);
    const ByteArray *bytes=byte_array(root->owner,out);
    CHECK(bytes && !bytes->shared() && bytes->data.size()==3 && !std::memcmp(bytes->data.begin(),"abc",3));
    return true;
}


/* EN: Verify zlib, raw DEFLATE and LZMA output publication and malformed rollback.
 * RU: Проверить публикацию zlib, raw DEFLATE и LZMA и откат ошибочного потока. */
bool compression(FVM_Object *root,const FVM_Value &a,const FVM_Value &b)
{
    FVM_Value arg,out;
    char input[8192];
    std::memset(input,'x',sizeof(input));
    input[sizeof(input)-1]=0;
    for (unsigned int i=0;i<3;++i)
    {
        CHECK(set_number(root,SetLength,a,0) && set_number(root,SetPosition,a,0) && set_number(root,SetPosition,b,0));
        fvm_value_string(&arg,input);
        CHECK(call(root,WriteUTFBytes,a,&arg,out)==FVM_OK);
        fvm_value_string(&arg,i==2?"lzma":"zlib");
        CHECK(call(root,i==1?Deflate:Compress,a,&arg,out)==FVM_OK);
        CHECK(call(root,Length,b,0,out)==FVM_OK && out.number>0 && out.number<sizeof(input)-1);
        CHECK(call(root,i==1?Inflate:Uncompress,b,&arg,out)==FVM_OK);
        CHECK(call(root,ToString,a,0,out)==FVM_OK && equal_text(out,input,sizeof(input)-1));
        CHECK(call(root,Position,b,0,out)==FVM_OK && out.number==0);
    }
    CHECK(set_number(root,SetLength,a,3) && set_number(root,SetPosition,a,2));
    fvm_value_string(&arg,"zlib");
    CHECK(fault(root->owner,call(root,Uncompress,a,&arg,out),2058));
    CHECK(call(root,Length,b,0,out)==FVM_OK && out.number==3 && call(root,Position,a,0,out)==FVM_OK && out.number==2);
    return true;
}


/* EN: Verify native conflict, capacity, and domainMemory floor transaction boundaries.
 * RU: Проверить конфликт нативной замены, лимит и минимум domainMemory. */
bool transactions(FVM_Object *root,const FVM_Value &a,const FVM_Value &b)
{
    FVM_Context *c=root->owner;
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    FVM_ExecutionWorkScope work(c);
    Script script(c,*plan,0,root,work);
    ByteArray &source=*byte_array(c,a);
    ByteArray &alias=*byte_array(c,b);
    fvm_avm2::Bytes snapshot,output(2);
    CHECK(snapshot_byte_array(source,work,byte_array_limit(c),snapshot)==FVM_OK);
    {
        ByteArrayWriteAccess access(alias);
        access.data()[0]^=1;
    }
    {
        ByteArrayBackingScope retain(source);
        CHECK(fault(c,source.set_shareable(script,false),0) && source.shared());
    }
    const size_t prior=source.position;
    CHECK(fault(c,publish_byte_transform(script,source,snapshot,output,false),0) && source.position==prior);
    {
        ByteArrayReadAccess access(source);
        CHECK(access.data().size()==3 && access.data()[0]!=snapshot[0]);
    }
    CHECK(set_number(root,SetLength,a,1024));
    FVM_Value domain;
    CHECK(application_domain(*plan->resource,domain)==FVM_OK && set_domain_memory(*domain.object,a)==FVM_OK);
    FVM_Value algorithm,out;
    fvm_value_string(&algorithm,"zlib");
    CHECK(fault(c,call(root,Compress,b,&algorithm,out),1506));
    CHECK(call(root,Length,a,0,out)==FVM_OK && out.number==1024);
    // Detached test arena: replacement cap must include allocated capacities.
    SharedByteArena *arena=new SharedByteArena(32);
    CHECK(arena->ready());
    fvm_avm2::Bytes data(4),too_large(33),allowed(16);
    size_t id=0;
    CHECK(arena->publish(data,false,id)==FVM_OK);
    ByteArray test(3);
    CHECK(test.attach_shared(*arena,id)==FVM_OK);
    arena->release(); // Release publication reference.
    arena->release(); // Release initial arena reference; test facade remains.
    CHECK(snapshot_byte_array(test,work,32,snapshot)==FVM_OK);
    CHECK(publish_byte_transform(script,test,snapshot,too_large,false)==FVM_OUT_OF_MEMORY && test.position==0);
    CHECK(publish_byte_transform(script,test,snapshot,allowed,false)==FVM_OK && test.position==16);
    {
        ByteArrayReadAccess access(test);
        CHECK(access.data().size()==16);
    }
    return true;
}


/* EN: Provide a deterministic stereo sample independent of audio devices.
 * RU: Предоставить детерминированные стереоданные независимо от аудиоустройств. */
FVM_Result spectrum_snapshot(FVM_Object *,FVM_SoundAnalysis *out,void *)
{
    for (size_t i=0;i<FVM_SOUND_ANALYSIS_FRAMES;++i)
    {
        out->pcm[i*2]=16384;
        out->pcm[i*2+1]=-16384;
    }
    return FVM_OK;
}


/* [GC:] EN: Actual SoundMixer guest invocation replaces a shared result and
 * the independent alias observes exact binary32 values.
 * RU: Гостевой SoundMixer заменяет общий результат; другое представление
 * видит точные значения binary32. */
bool spectrum(FVM_Object *root,const FVM_Value &a,const FVM_Value &b)
{
    FVM_Context *c=root->owner;
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    FVM_Value klass,out;
    CHECK(builtin_class(*plan,NativeSoundMixer,klass)==FVM_OK &&
        fvm_sound_analysis_set(c,spectrum_snapshot,0)==FVM_OK);
    CHECK(call(root,ComputeSpectrum,klass,&a,out)==FVM_OK &&
        call(root,Length,b,0,out)==FVM_OK && out.number==2048 &&
        call(root,Position,a,0,out)==FVM_OK && out.number==0);
    {
        ByteArrayReadAccess access(*byte_array(c,b));
        CHECK(read_byte_word(access.data().begin(),4,false)==0x3f000000UL &&
            read_byte_word(access.data().begin()+1024,4,false)==0xbf000000UL);
    }
    CHECK(fvm_sound_analysis_set(c,0,0)==FVM_OK);
    return true;
}


/* [GC:] EN: Compare PCM extraction into local and shared guest destinations.
 * RU: Сравнить извлечение PCM в локальное и общее гостевые назначения. */
bool extract(FVM_Object *root,const FVM_Value &a,const FVM_Value &b)
{
    FVM_Context *c=root->owner;
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    avm2_test::ExtractHost host;
    FVM_Value klass,request,sound,local,args[3],out;
    CHECK(fvm_avm1_set_data_request_ex(c,avm2_test::acquire_extract,&host)==FVM_OK);
    CHECK(builtin_class(*plan,NativeURLRequest,klass)==FVM_OK);
    fvm_value_string(args,"tone.mp3");
    CHECK(call(root,Construct1,klass,args,request)==FVM_OK);
    FVM_ObjectRootScope request_root(c,request.object);
    CHECK(builtin_class(*plan,NativeSound,klass)==FVM_OK && call(root,Construct0,klass,0,sound)==FVM_OK);
    FVM_ObjectRootScope sound_root(c,sound.object);
    CHECK(call(root,LoadSound,sound,&request,out)==FVM_OK && avm2_test::deliver_extract(c,host)==FVM_OK);
    CHECK(new_byte_array(c,3,local)==FVM_OK);
    FVM_ObjectRootScope local_root(c,local.object);
    args[0]=local;
    fvm_value_number(args+1,4);
    fvm_value_number(args+2,0);
    CHECK(call(root,Extract,sound,args,out)==FVM_OK && out.number==4);
    CHECK(set_number(root,SetPosition,a,0));
    args[0]=a;
    CHECK(call(root,Extract,sound,args,out)==FVM_OK && out.number==4 &&
        call(root,Position,a,0,out)==FVM_OK && out.number==32);
    {
        ByteArrayReadAccess access(*byte_array(c,b));
        CHECK(access.data().size()>=32 && byte_array(c,local)->data.size()==32 &&
            !std::memcmp(access.data().begin(),byte_array(c,local)->data.begin(),32));
    }
    CHECK(fvm_avm1_set_data_request_ex(c,0,0)==FVM_OK);
    return true;
}


/* [GC:] EN: Establish a group and two owner facades of the same stable slot.
 * RU: Создать группу и два представления владельца одного стабильного слота. */
bool run(FVM_Context *c,FVM_ExecutionMode mode)
{
    const Bytes image=film();
    FVM_Object *root=0;
    CHECK(fvm_load_memory(c,&image[0],image.size())==FVM_OK && fvm_standard_install(c)==FVM_OK &&
        fvm_swf_root(c,&root)==FVM_OK && fvm_movieclip_advance(c,root,1)==FVM_OK);
    FVM_Value a,b,arg,out;
    CHECK(new_byte_array(c,3,a)==FVM_OK);
    FVM_ObjectRootScope ar(c,a.object);
    CHECK(new_byte_array(c,3,b)==FVM_OK);
    FVM_ObjectRootScope br(c,b.object);
    fvm_value_boolean(&arg,true);
    CHECK(call(root,Share,a,&arg,out)==FVM_OK);
    ByteArray *bytes=byte_array(c,a);
    CHECK(bytes->shared() && byte_array(c,b)->attach_shared(*bytes->shared_arena(),bytes->shared_id())==FVM_OK);
    CHECK(text_codecs(root,a,b) && object_codecs(root,a,b) && compression(root,a,b) && transactions(root,a,b) && spectrum(root,a,b) && extract(root,a,b));
    CHECK(fvm_gc_collect(c,0)==FVM_OK);
    FVM_ExecutionStats stats;
    stats.struct_size=sizeof(stats);
    CHECK(fvm_execution_get_stats(c,&stats)==FVM_OK &&
        (mode==FVM_EXECUTION_JIT?stats.native_entries && !stats.fallbacks:stats.interpreter_entries && !stats.native_entries));
    return true;
}
}


/* EN: Run both modes in fresh contexts; report actual native execution.
 * RU: Запустить оба режима в новых контекстах; сообщить нативное выполнение. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime=0;
    if (fvm_config_init(&config)!=FVM_OK || fvm_runtime_create(&config,&runtime)!=FVM_OK)
    {
        return 1;
    }
    const FVM_ExecutionMode modes[]={FVM_EXECUTION_INTERPRETER,FVM_EXECUTION_JIT};
    bool ok=true;
    for (size_t i=0;i<2 && ok;++i)
    {
        if (i && !fvm_jit_available())
        {
            break;
        }
        FVM_Context *c=0;
        ok=fvm_context_create(runtime,&c)==FVM_OK && fvm_execution_set_mode(c,modes[i],0)==FVM_OK && run(c,modes[i]);
        std::printf("shared ByteArray codecs mode %d: %s\n",modes[i],ok?"PASS":"FAIL");
        fvm_context_destroy(c);
    }
    fvm_runtime_destroy(runtime);
    return ok?0:1;
}
