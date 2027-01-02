/* Copyright (c) 2027 bhgv
 * EN: Run a native-compiler AS3 document against two real CAD opens.
 * RU: Выполнить документ AS3 нативного компилятора с двумя открытиями CAD.
 */
#include "flashvm/air.h"
#include "flashvm/avm1.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "flashvm/movieclip.h"
#include "flashvm/native_module.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include <cstdio>
#include <cstring>
#include <vector>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr,"authored CAD:%d: %s\n",__LINE__,#test); return false; } } while (0)


/* EN: Verify exact ordered traces produced by the authored constructor.
 * RU: Проверить точные сообщения конструктора в правильном порядке. */
static FVM_Result trace(FVM_Context *,FVM_Object *,unsigned int argc,const FVM_Value *argv,FVM_Value *,void *data)
{
    const char *const expected[]={"1000","125","125"};
    unsigned int &count=*static_cast<unsigned int *>(data);
    if (count>=sizeof(expected)/sizeof(*expected) || argc!=1 || argv[0].type!=FVM_VALUE_STRING ||
        fvm_value_string_size(argv)!=std::strlen(expected[count]) ||
        std::memcmp(argv[0].string,expected[count],fvm_value_string_size(argv)))
    {
        std::fprintf(stderr,"unexpected CAD trace\n");
        count=sizeof(expected)/sizeof(*expected)+1;
        return FVM_ERROR;
    }
    ++count;
    return FVM_OK;
}


/* [GC:] EN: Open, publish, execute first frame and close in one selected engine.
 * RU: Открыть, опубликовать, выполнить первый кадр и закрыть в выбранном движке. */
static bool run(FVM_Runtime *runtime,const char *path,const std::vector<unsigned char> &movie,FVM_ExecutionMode mode)
{
    FVM_Context *context=0;
    FVM_NativeModule *one=0,*two=0;
    FVM_Object *first=0,*second=0,*root=0;
    unsigned int count=0;
    CHECK(fvm_context_create(runtime,&context)==FVM_OK);
    CHECK(fvm_execution_set_mode(context,mode,0)==FVM_OK);
    CHECK(fvm_air_load_memory(context,FVM_AIR_51,&movie[0],movie.size())==FVM_OK);
    CHECK(fvm_standard_install(context)==FVM_OK);
    CHECK(fvm_avm1_set_trace_rooted(context,trace,&count,0)==FVM_OK);
    CHECK(fvm_native_module_open(context,path,0,&one)==FVM_OK);
    CHECK(fvm_native_module_object(one,&first)==FVM_OK);
    CHECK(fvm_native_extension_publish(context,"CAD",3,first)==FVM_OK);
    CHECK(fvm_native_module_open(context,path,0,&two)==FVM_OK);
    CHECK(fvm_native_module_object(two,&second)==FVM_OK);
    CHECK(fvm_native_extension_publish(context,"OtherCAD",8,second)==FVM_OK);
    CHECK(fvm_gc_collect(context,0)==FVM_OK);
    CHECK(fvm_swf_root(context,&root)==FVM_OK);
    CHECK(fvm_movieclip_advance(context,root,1)==FVM_OK);
    CHECK(count==3);
    CHECK(fvm_native_module_close(one)==FVM_OK);
    CHECK(fvm_native_extension_unpublish(context,"CAD",3,first)==FVM_OK);
    CHECK(fvm_native_module_close(two)==FVM_OK);
    CHECK(fvm_native_extension_unpublish(context,"OtherCAD",8,second)==FVM_OK);
    fvm_context_destroy(context);
    std::printf("PASS source-built CAD mode=%d\n",mode);
    return true;
}


/* EN: Read the small generated SWF and exercise both execution modes.
 * RU: Прочитать небольшой созданный SWF и проверить оба режима. */
int main(int argc,char **argv)
{
    if (argc!=3)
    {
        return 1;
    }
    std::FILE *input=std::fopen(argv[2],"rb");
    if (!input)
    {
        return 1;
    }
    std::vector<unsigned char> movie;
    unsigned char buffer[4096];
    size_t read=0;
    while ((read=std::fread(buffer,1,sizeof(buffer),input))!=0)
    {
        movie.insert(movie.end(),buffer,buffer+read);
    }
    const bool loaded=!std::ferror(input) && !movie.empty();
    std::fclose(input);
    FVM_Config config;
    FVM_Runtime *runtime=0;
    if (!loaded || fvm_config_init(&config)!=FVM_OK || fvm_runtime_create(&config,&runtime)!=FVM_OK)
    {
        return 1;
    }
    const bool ready=run(runtime,argv[1],movie,FVM_EXECUTION_INTERPRETER) &&
        (!fvm_jit_available() || run(runtime,argv[1],movie,FVM_EXECUTION_JIT));
    fvm_runtime_destroy(runtime);
    return ready ? 0 : 1;
}
