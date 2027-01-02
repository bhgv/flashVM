/* Copyright (c) 2027 bhgv
 * EN: Generate an original six-bolt flange using the public FlashVM CAD module.
 * RU: Построить оригинальный фланец на шесть болтов через публичный CAD-модуль FlashVM.
 */
#include "flashvm/native_module.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define HANDLE_BYTES 80 /* Counted session handle plus NUL / Handle сеанса с терминатором. */


/* [GC:] EN: Invoke a shape operation and copy its handle out of the VM's
 * borrowed string result. RU: Вызвать операцию и скопировать строковый handle. */
static int shape(FVM_Context *context,FVM_Object *cad,const char *name,unsigned int count,
                 FVM_Value *args,char out[HANDLE_BYTES])
{
    FVM_Value result;
    size_t bytes;
    const FVM_Result ready=fvm_object_call(context,cad,name,count,args,&result);
    if (ready!=FVM_OK || result.type!=FVM_VALUE_STRING)
    {
        fprintf(stderr,"%s: %d\n",name,ready);
        return 0;
    }
    bytes=fvm_value_string_size(&result);
    if (!bytes || bytes>=HANDLE_BYTES)
    {
        return 0;
    }
    memcpy(out,result.string,bytes);
    out[bytes]=0;
    return 1;
}


/* EN: Read xyz center and radius in model units; normal is +Z.
 * RU: Центр xyz и радиус в единицах модели; нормаль +Z. */
static int circle(FVM_Context *context,FVM_Object *cad,double x,double y,double z,double radius,
                  char out[HANDLE_BYTES])
{
    FVM_Value args[7];
    fvm_value_number(args+0,x);
    fvm_value_number(args+1,y);
    fvm_value_number(args+2,z);
    fvm_value_number(args+3,0);
    fvm_value_number(args+4,0);
    fvm_value_number(args+5,1);
    fvm_value_number(args+6,radius);
    return shape(context,cad,"circle",7,args,out);
}


/* EN: Create an annular planar face with optionally six bolt holes.
 * RU: Создать кольцевую плоскую грань с необязательными шестью отверстиями. */
static int ring(FVM_Context *context,FVM_Object *cad,double z,double radius,int bolts,char out[HANDLE_BYTES])
{
    char wires[8][HANDLE_BYTES];
    FVM_Value args[8];
    unsigned int i,count=bolts ? 8U : 2U;
    if (!circle(context,cad,0,0,z,radius,wires[0]) || !circle(context,cad,0,0,z,1.8,wires[1]))
    {
        return 0;
    }
    for (i=2;i<count;++i)
    {
        const double angle=(i-2)*acos(-1.0)/3;
        if (!circle(context,cad,4.5*cos(angle),4.5*sin(angle),z,0.65,wires[i]))
        {
            return 0;
        }
    }
    for (i=0;i<count;++i)
    {
        if (fvm_value_string(args+i,wires[i])!=FVM_OK)
        {
            return 0;
        }
    }
    return shape(context,cad,"face",count,args,out);
}


/* EN: Extrude a face along +Z by height; return exact solid handle.
 * RU: Выдавить грань по +Z на высоту, вернуть handle точного тела. */
static int extrude(FVM_Context *context,FVM_Object *cad,const char *profile,double height,char out[HANDLE_BYTES])
{
    FVM_Value args[4];
    if (fvm_value_string(args,profile)!=FVM_OK)
    {
        return 0;
    }
    fvm_value_number(args+1,0);
    fvm_value_number(args+2,0);
    fvm_value_number(args+3,height);
    return shape(context,cad,"extrude",4,args,out);
}


/* [GC:] EN: Build the flange and neck, join exact solids, verify exact
 * volume and write the generated mesh text to an explicitly chosen path.
 * RU: Построить фланец и втулку, объединить тела, проверить объём
 * и записать созданную сетку по явно заданному пути. */
static int generate(FVM_Context *context,FVM_Object *cad,const char *path)
{
    char profile[HANDLE_BYTES],plate[HANDLE_BYTES],neck[HANDLE_BYTES],body[HANDLE_BYTES];
    FVM_Value args[3],result;
    const double expected=acos(-1.0)*(2*(36-1.8*1.8-6*0.65*0.65)+4*(9-1.8*1.8));
    FILE *output;
    size_t bytes;
    int complete;
    if (!ring(context,cad,0,6,1,profile) || !extrude(context,cad,profile,2,plate) ||
        !ring(context,cad,2,3,0,profile) || !extrude(context,cad,profile,4,neck) ||
        fvm_value_string(args,plate)!=FVM_OK || fvm_value_string(args+1,neck)!=FVM_OK ||
        !shape(context,cad,"fuse",2,args,body) || fvm_value_string(args,body)!=FVM_OK ||
        fvm_object_call(context,cad,"volume",1,args,&result)!=FVM_OK || result.type!=FVM_VALUE_NUMBER ||
        fabs(result.number-expected)>1e-5)
    {
        fprintf(stderr,"Flange BRep or volume failed\n");
        return 0;
    }
    printf("Exact flange volume: %.8f\n",result.number);
    fvm_value_number(args+1,0.04);
    fvm_value_number(args+2,0.20);
    if (fvm_object_call(context,cad,"mesh",3,args,&result)!=FVM_OK || result.type!=FVM_VALUE_STRING)
    {
        return 0;
    }
    bytes=fvm_value_string_size(&result);
    output=fopen(path,"wb");
    if (!output)
    {
        perror(path);
        return 0;
    }
    complete=fputs("# Copyright (c) 2027 bhgv\n# Original six-bolt flange / CAD\n",output)>=0 &&
        fwrite(result.string,1,bytes,output)==bytes;
    if (fclose(output)!=0)
    {
        complete=0;
    }
    return complete;
}


/* [GC:] EN: Register the actual trusted local DSO and release all native state
 * after generating the text asset. RU: Загрузить доверенную библиотеку и
 * освободить состояние после построения текстовой модели. */
int main(int argc,char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime=0;
    FVM_Context *context=0;
    FVM_NativeModule *module=0;
    FVM_Result status;
    FVM_Object *cad=0;
    int complete=0;
    if (argc!=3)
    {
        fprintf(stderr,"usage: %s absolute-cad-module output.obj\n",argv[0]);
        return 1;
    }
    status=fvm_config_init(&config);
    if (status==FVM_OK)
    {
        status=fvm_runtime_create(&config,&runtime);
    }
    if (status==FVM_OK)
    {
        status=fvm_context_create(runtime,&context);
    }
    if (status==FVM_OK)
    {
        status=fvm_native_module_open(context,argv[1],0,&module);
    }
    if (status==FVM_OK)
    {
        status=fvm_native_module_object(module,&cad);
    }
    if (status==FVM_OK)
    {
        status=fvm_native_extension_publish(context,"CAD",3,cad);
    }
    if (status==FVM_OK)
    {
        complete=generate(context,cad,argv[2]);
    }
    if (module && fvm_native_module_close(module)!=FVM_OK)
    {
        complete=0;
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    if (status!=FVM_OK)
    {
        fprintf(stderr,"CAD module status: %d\n",status);
    }
    return complete ? 0 : 1;
}
