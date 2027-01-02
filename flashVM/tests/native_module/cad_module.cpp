/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise exact CAD through the public native stack module loader.
 * RU: Проверить точную CAD через публичный загрузчик модулей стека.
 */
#include "guest.hpp"
#include "flashvm/native_module.h"
#include "flashvm/air.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>
#include <sstream>
#if defined(FVM_CAD_TEST_MODELIO)
#include "modelio/obj.h"
#endif

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr,"CAD:%d: %s\n",__LINE__,#test); return false; } } while (0)

namespace
{
/* EN: Keep argument strings stable independently of the VM's GC.
 * RU: Хранить строки аргументов независимо от GC ВМ. */
struct Arg
{
    std::string text; /* Counted text / Текст с длиной. */
    double number; /* Scalar / Число. */
    bool is_text; /* Type / Тип. */

    Arg(double n):number(n),is_text(false) {}
    Arg(const std::string &s):text(s),number(0),is_text(true) {}
    Arg(const char *s):text(s),number(0),is_text(true) {}
};


/* EN: Store a variable argument list with C++98. RU: Список аргументов C++98. */
struct Args:std::vector<Arg>
{
    Args &operator<<(const Arg &a)
    {
        push_back(a);
        return *this;
    }
};


/* [GC:] EN: Invoke a named function and copy the returned value before the
 * next VM call. RU: Вызвать функцию и скопировать результат до нового вызова. */
bool invoke(FVM_Context *context,const char *name,const Args &args,FVM_Value &result,FVM_Result expected=FVM_OK)
{
    std::vector<FVM_Value> values(args.size());
    for (size_t i=0;i<args.size();++i)
    {
        if (args[i].is_text)
        {
            CHECK(fvm_value_string_bytes(&values[i],args[i].text.data(),args[i].text.size())==FVM_OK);
        }
        else
        {
            fvm_value_number(&values[i],args[i].number);
        }
    }
    FVM_Value cad;
    CHECK(fvm_get_global(context,"CAD",&cad)==FVM_OK && cad.type==FVM_VALUE_OBJECT);
    const FVM_Result status=fvm_object_call(context,cad.object,name,static_cast<unsigned int>(args.size()),values.empty()?0:&values[0],&result);
    if (status!=expected)
    {
        std::fprintf(stderr,"%s: status=%d expected=%d\n",name,status,expected);
        return false;
    }
    return true;
}


/* EN: Retrieve a string result. RU: Получить строковый результат. */
bool string_result(FVM_Context *context,const char *name,const Args &args,std::string &out)
{
    FVM_Value result;
    CHECK(invoke(context,name,args,result) && result.type==FVM_VALUE_STRING);
    out.assign(result.string,fvm_value_string_size(&result));
    CHECK(!out.empty());
    return true;
}


/* EN: Read exact volume. RU: Прочитать точный объём. */
bool volume(FVM_Context *context,const std::string &handle,double &out)
{
    FVM_Value result;
    CHECK(invoke(context,"volume",Args()<<handle,result) && result.type==FVM_VALUE_NUMBER);
    out=result.number;
    return true;
}


/* EN: Validate a positive volume with tolerance. RU: Проверить положительный объём с допуском. */
bool near_volume(FVM_Context *context,const std::string &handle,double expected,double tolerance)
{
    double actual;
    CHECK(volume(context,handle,actual));
    if (std::fabs(actual-expected)>tolerance)
    {
        std::fprintf(stderr,"volume: %.10g expected %.10g\n",actual,expected);
        return false;
    }
    return true;
}


/* EN: Build a planar square at height z. RU: Построить плоский квадрат на высоте z. */
bool square(FVM_Context *context,double lo,double hi,double z,std::string &out)
{
    std::ostringstream coords;
    coords<<lo<<' '<<lo<<' '<<z<<' '<<hi<<' '<<lo<<' '<<z<<' '
         <<hi<<' '<<hi<<' '<<z<<' '<<lo<<' '<<hi<<' '<<z;
    return string_result(context,"wire",Args()<<coords.str()<<1.0,out);
}


/* EN: Check exact Boolean, round and bevel results and input preservation.
 * RU: Проверить точные булевы операции, скругления, фаски и исходную фигуру. */
bool solids(FVM_Context *context,std::string &box)
{
    std::string small,result;
    CHECK(string_result(context,"box",Args()<<10.0<<10.0<<10.0,box));
    CHECK(string_result(context,"box",Args()<<5.0<<5.0<<5.0,small));
    CHECK(string_result(context,"common",Args()<<box<<small,result));
    CHECK(near_volume(context,result,125.0,1e-6));
    CHECK(string_result(context,"cut",Args()<<box<<small,result));
    CHECK(near_volume(context,result,875.0,1e-6));
    CHECK(string_result(context,"fuse",Args()<<box<<small,result));
    CHECK(near_volume(context,result,1000.0,1e-6));
    CHECK(string_result(context,"fillet",Args()<<box<<0.5,result));
    double rounded,beveled;
    CHECK(volume(context,result,rounded) && rounded>970 && rounded<1000);
    CHECK(string_result(context,"chamfer",Args()<<box<<0.5,result));
    CHECK(volume(context,result,beveled) && beveled>970 && beveled<1000);
    CHECK(near_volume(context,box,1000.0,1e-6));
    std::printf("rounded=%.6f beveled=%.6f\n",rounded,beveled);
    return true;
}


/* EN: Verify straight, rotated, swept and lofted shapes, surface operations.
 * RU: Проверить прямую и вращательную протяжку, проход по кривой, переход и поверхности. */
bool profiles(FVM_Context *context)
{
    std::string w,face,path,w2,w3,result;
    CHECK(square(context,-1,1,0,w));
    CHECK(string_result(context,"face",Args()<<w,face));
    CHECK(string_result(context,"extrude",Args()<<face<<0.0<<0.0<<5.0,result));
    CHECK(near_volume(context,result,20.0,1e-6));
    CHECK(string_result(context,"revolve",Args()<<face<<3.0<<0.0<<0.0<<0.0<<1.0<<0.0<<2*std::acos(-1.0),result));
    CHECK(near_volume(context,result,24*std::acos(-1.0),1e-5));
    CHECK(string_result(context,"curve",Args()<<"0 0 0 0 0 3 1 0 6 2 0 9"<<0.0,path));
    CHECK(string_result(context,"sweep",Args()<<face<<path,result));
    double swept;
    CHECK(volume(context,result,swept) && swept>30 && swept<50);
    CHECK(square(context,-2,2,5,w2));
    CHECK(square(context,-1,1,10,w3));
    CHECK(string_result(context,"loft",Args()<<1.0<<0.0<<w<<w2<<w3,result));
    double loft;
    CHECK(volume(context,result,loft) && loft>60 && loft<170);
    CHECK(string_result(context,"offset",Args()<<face<<0.5,result));
    CHECK(string_result(context,"thicken",Args()<<face<<0.5,result));
    CHECK(near_volume(context,result,2.0,1e-6));
    CHECK(string_result(context,"thicken",Args()<<face<<-0.5,result));
    CHECK(near_volume(context,result,2.0,1e-6));
    std::ostringstream grid;
    for (int u=0;u<4;++u)
    {
        for (int v=0;v<4;++v)
        {
            grid<<u<<' '<<v<<' '<<0.15*u*v<<' ';
        }
    }
    CHECK(string_result(context,"surface",Args()<<4.0<<4.0<<grid.str(),result));
    CHECK(string_result(context,"offset",Args()<<result<<0.1,path));
    CHECK(string_result(context,"mesh",Args()<<path<<0.1<<0.3,result));
    CHECK(result.find("\nv ")!=std::string::npos && result.find("\nf ")!=std::string::npos);
    std::printf("sweep=%.6f loft=%.6f\n",swept,loft);
    return true;
}


/* EN: Verify variable section sweeps, orientation and strict admission.
 * RU: Проверить протяжку переменного сечения, ориентацию и допуск. */
bool section_sweeps(FVM_Context *context,const std::string &box)
{
    std::string path,a,b,curved,end,open,result;
    CHECK(string_result(context,"wire",Args()<<"0 0 0 0 0 5"<<0.0,path));
    CHECK(square(context,-1,1,0,a));
    CHECK(square(context,-2,2,5,b));
    CHECK(string_result(context,"sweepSections",Args()<<path<<1.0<<0.0<<0.0<<0.0<<a<<b,result));
    CHECK(near_volume(context,result,5.0*(4+8+16)/3,1e-4));
    for (int mode=0;mode<=4;++mode)
    {
        Args args;
        args<<path<<1.0<<static_cast<double>(mode)<<0.0<<0.0;
        if (mode==3)
        {
            args<<0.0<<1.0<<0.0;
        }
        if (mode==4)
        {
            args<<0.0<<0.0<<1.0<<1.0<<0.0<<0.0;
        }
        CHECK(string_result(context,"sweepSections",args<<a,result));
        CHECK(near_volume(context,result,20.0,1e-5));
    }
    CHECK(string_result(context,"bezier",Args()<<"0 0 0 0 0 3 2 0 6 2 0 9",curved));
    CHECK(square(context,-1.5,1.5,9,end));
    CHECK(string_result(context,"translate",Args()<<end<<2.0<<0.0<<0.0,end));
    CHECK(string_result(context,"sweepSections",Args()<<curved<<1.0<<0.0<<1.0<<1.0<<a<<end,result));
    double actual;
    CHECK(volume(context,result,actual) && actual>35 && actual<90);
    CHECK(string_result(context,"mesh",Args()<<result<<0.1<<0.3,end));
    CHECK(end.find("\nf ")!=std::string::npos);
    CHECK(string_result(context,"wire",Args()<<"-1 -1 0 1 -1 0 1 1 0"<<0.0,open));
    CHECK(string_result(context,"sweepSections",Args()<<path<<0.0<<0.0<<0.0<<0.0<<open,result));
    FVM_Value invalid;
    CHECK(invoke(context,"sweepSections",Args()<<path<<1.0<<0.0<<0.0<<0.0<<open,invalid,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"sweepSections",Args()<<box<<1.0<<0.0<<0.0<<0.0<<a,invalid,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"sweepSections",Args()<<path<<1.0<<1.5<<0.0<<0.0<<a,invalid,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"sweepSections",Args()<<path<<1.0<<3.0<<0.0<<0.0<<0.0<<0.0<<0.0<<a,invalid,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"sweepSections",Args()<<path<<1.0<<4.0<<0.0<<0.0<<0.0<<0.0<<1.0<<0.0<<0.0<<1.0<<a,invalid,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"sweepSections",Args()<<path<<1.0<<0.0<<2.0<<0.0<<a,invalid,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"sweepSections",Args()<<path<<1.0<<0.0<<0.0<<0.0,invalid,FVM_INVALID_ARGUMENT));
    CHECK(near_volume(context,box,1000,1e-6));
    std::printf("PASS variable section sweep, curved volume=%.6f\n",actual);
    return true;
}


#include "cad_guided_sweeps.inc"


/* EN: Exact conics, composite arcs, Bezier, holes and rigid/scale placement.
 * RU: Точные коники, составные дуги, Безье, отверстия и преобразования. */
bool curves(FVM_Context *context,const std::string &box)
{
    const double pi=std::acos(-1.0);
    std::string circle,ellipse,outer,face,result,first,second,joined,curve,target;
    CHECK(string_result(context,"circle",Args()<<5.0<<5.0<<0.0<<0.0<<0.0<<1.0<<2.0,circle));
    CHECK(square(context,0,10,0,outer));
    CHECK(string_result(context,"face",Args()<<outer<<circle,face));
    CHECK(string_result(context,"extrude",Args()<<face<<0.0<<0.0<<2.0,result));
    CHECK(near_volume(context,result,2*(100-4*pi),1e-5));
    std::string hole2,overlap;
    CHECK(string_result(context,"circle",Args()<<8.0<<8.0<<0.0<<0.0<<0.0<<-1.0<<1.0,hole2));
    CHECK(string_result(context,"face",Args()<<outer<<circle<<hole2,face));
    CHECK(string_result(context,"extrude",Args()<<face<<0.0<<0.0<<2.0,result));
    CHECK(near_volume(context,result,2*(100-5*pi),1e-5));
    CHECK(string_result(context,"circle",Args()<<6.0<<5.0<<0.0<<0.0<<0.0<<1.0<<2.0,overlap));
    FVM_Value rejected;
    CHECK(invoke(context,"face",Args()<<outer<<circle<<overlap,rejected,FVM_ERROR));
    CHECK(string_result(context,"ellipse",Args()<<0.0<<0.0<<0.0<<0.0<<0.0<<1.0<<3.0<<2.0<<0.0<<1.0<<0.0,ellipse));
    CHECK(string_result(context,"face",Args()<<ellipse,face));
    CHECK(string_result(context,"extrude",Args()<<face<<0.0<<0.0<<2.0,result));
    CHECK(near_volume(context,result,12*pi,1e-5));
    CHECK(string_result(context,"arc",Args()<<"2 0 0 0 2 0 -2 0 0",first));
    CHECK(string_result(context,"arc",Args()<<"-2 0 0 0 -2 0 2 0 0",second));
    CHECK(string_result(context,"join",Args()<<first<<second,joined));
    CHECK(string_result(context,"face",Args()<<joined,face));
    CHECK(string_result(context,"extrude",Args()<<face<<0.0<<0.0<<3.0,result));
    CHECK(near_volume(context,result,12*pi,1e-5));
    CHECK(string_result(context,"bezier",Args()<<"0 0 0 0 0 3 2 0 6 2 0 9",curve));
    CHECK(square(context,-1,1,0,outer));
    CHECK(string_result(context,"face",Args()<<outer,face));
    CHECK(string_result(context,"sweep",Args()<<face<<curve,result));
    double swept;
    CHECK(volume(context,result,swept) && swept>30 && swept<50);
    CHECK(string_result(context,"translate",Args()<<box<<10.0<<0.0<<0.0,target));
    CHECK(string_result(context,"fuse",Args()<<box<<target,result));
    CHECK(near_volume(context,result,2000.0,1e-5));
    CHECK(string_result(context,"rotate",Args()<<box<<0.0<<0.0<<0.0<<0.0<<0.0<<1.0<<pi/4,result));
    CHECK(near_volume(context,result,1000.0,1e-5));
    CHECK(string_result(context,"scale",Args()<<box<<0.0<<0.0<<0.0<<2.0,result));
    CHECK(near_volume(context,result,8000.0,1e-5));
    CHECK(near_volume(context,box,1000.0,1e-6));
    FVM_Value invalid;
    CHECK(invoke(context,"face",Args()<<outer<<circle,invalid,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"join",Args()<<first<<curve,invalid,FVM_ERROR));
    std::puts("PASS exact conics / holes / placement");
    return true;
}


/* EN: Cut an internal through-feature from the box's lower to upper face.
 * RU: Вырезать сквозную призму от нижней грани до верхней. */
bool limit(FVM_Context *context,const std::string &box)
{
    std::string bottom,top,w,face,result;
    CHECK(string_result(context,"faceAt",Args()<<box<<5.0,bottom));
    CHECK(string_result(context,"faceAt",Args()<<box<<6.0,top));
    CHECK(square(context,2,4,0,w));
    CHECK(string_result(context,"face",Args()<<w,face));
    CHECK(string_result(context,"prismLimit",Args()<<box<<face<<bottom<<top<<0.0<<0.0<<1.0<<0.0,result));
    CHECK(near_volume(context,result,960.0,1e-5));
    CHECK(string_result(context,"prismLimit",Args()<<box<<face<<bottom<<top<<0.0<<0.0<<1.0<<0.0<<bottom,result));
    CHECK(near_volume(context,result,960.0,1e-5));
    std::string target;
    CHECK(square(context,2,4,10,w));
    CHECK(string_result(context,"face",Args()<<w,face));
    CHECK(square(context,0,10,15,w));
    CHECK(string_result(context,"face",Args()<<w,target));
    CHECK(string_result(context,"prismLimit",Args()<<box<<face<<top<<target<<0.0<<0.0<<1.0<<1.0,result));
    CHECK(near_volume(context,result,1020.0,1e-5));
    std::ostringstream grid;
    for (int u=0;u<4;++u)
    {
        for (int v=0;v<4;++v)
        {
            const double x=10.0*u/3,y=10.0*v/3;
            grid<<x<<' '<<y<<' '<<14+0.02*(x*x+y*y)<<' ';
        }
    }
    CHECK(string_result(context,"surface",Args()<<4.0<<4.0<<grid.str(),target));
    CHECK(string_result(context,"prismLimit",Args()<<box<<face<<top<<target<<0.0<<0.0<<1.0<<1.0,result));
    CHECK(near_volume(context,result,1000+4*(4+0.04*28.0/3),0.05));
    CHECK(near_volume(context,box,1000,1e-6));
    return true;
}


/* EN: Decode the CAD OBJ with the independent ModelIO loader and check
 * oriented triangles, complete smooth normals, and the 12 box triangles.
 * RU: Разобрать OBJ независимым ModelIO, проверить ориентированные
 * треугольники, полные нормали и 12 треугольников параллелепипеда. */
bool mesh_check(const std::string &obj)
{
    CHECK(obj.find("\nv ")!=std::string::npos && obj.find("\nvn ")!=std::string::npos &&
        obj.find("\nf ")!=std::string::npos);
#if defined(FVM_CAD_TEST_MODELIO)
    modelio_obj_mesh *mesh=0;
    CHECK(modelio_obj_decode(obj.data(),obj.size(),1024*1024,&mesh)==MODELIO_OBJ_OK);
    bool valid=mesh->face_count==12 && mesh->normal_count==mesh->position_count;
    for (size_t i=0;valid && i<mesh->face_count;++i)
    {
        const modelio_obj_face &f=mesh->faces[i];
        if (f.corner_count!=3)
        {
            valid=false;
            break;
        }
        const modelio_obj_corner *c=mesh->corners+f.first_corner;
        const float *a=mesh->positions[c[0].position].xyzw;
        const float *b=mesh->positions[c[1].position].xyzw;
        const float *d=mesh->positions[c[2].position].xyzw;
        const double u[]={b[0]-a[0],b[1]-a[1],b[2]-a[2]};
        const double v[]={d[0]-a[0],d[1]-a[1],d[2]-a[2]};
        const double cross[]={u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]};
        for (size_t j=0;j<3;++j)
        {
            if (c[j].normal>=mesh->normal_count)
            {
                valid=false;
                break;
            }
            const float *n=mesh->normals[c[j].normal].xyz;
            const double length=n[0]*n[0]+n[1]*n[1]+n[2]*n[2];
            if (std::fabs(length-1.0)>1e-5 || cross[0]*n[0]+cross[1]*n[1]+cross[2]*n[2]<=0)
            {
                valid=false;
                break;
            }
        }
    }
    modelio_obj_free(mesh);
    CHECK(valid);
    std::puts("PASS ModelIO OBJ: 12 triangles, oriented unit normals");
#endif
    return true;
}


/* [GC:] EN: Real AVM2 script call on the loaded root. RU: Вызов AVM2 в загруженном root. */
bool abc_volume(FVM_Object *root,const std::string &box)
{
    FVM_Value args[3],result;
    CHECK(fvm_value_string(args,"CAD")==FVM_OK);
    CHECK(fvm_value_string(args+1,"volume")==FVM_OK);
    CHECK(fvm_value_string_bytes(args+2,box.data(),box.size())==FVM_OK);
    CHECK(guest(root,ExtensionCall,args,result)==FVM_OK && result.type==FVM_VALUE_NUMBER && std::fabs(result.number-1000)<1e-6);
    return true;
}


/* [GC:] EN: Run each mode, independent opens, GC during use and cleanup.
 * RU: Проверить режим, независимые открытия, GC и очистку. */
bool exercise(FVM_Runtime *runtime,const char *path,FVM_ExecutionMode mode)
{
    FVM_Context *context=0;
    FVM_Object *root=0;
    FVM_NativeModule *module=0,*other=0;
    const Bytes image=film(51);
    CHECK(fvm_context_create(runtime,&context)==FVM_OK);
    CHECK(fvm_execution_set_mode(context,mode,0)==FVM_OK);
    CHECK(fvm_air_load_memory(context,FVM_AIR_51,&image[0],image.size())==FVM_OK);
    CHECK(fvm_standard_install(context)==FVM_OK && fvm_swf_root(context,&root)==FVM_OK);
    CHECK(fvm_movieclip_advance(context,root,1)==FVM_OK);
    CHECK(fvm_native_module_open(context,path,0,&module)==FVM_OK);
    size_t count=0;
    CHECK(fvm_native_module_export_count(module,&count)==FVM_OK && count==32);
    FVM_Object *cad=0,*cad_other=0;
    CHECK(fvm_native_module_object(module,&cad)==FVM_OK);
    CHECK(fvm_native_extension_publish(context,"CAD",3,cad)==FVM_OK);
    FVM_Value namespace_value;
    fvm_value_undefined(&namespace_value);
    namespace_value.type=FVM_VALUE_OBJECT;
    namespace_value.object=cad;
    CHECK(fvm_set_global(context,"CAD",&namespace_value)==FVM_OK);
    CHECK(fvm_get_global(context,"box",&namespace_value)!=FVM_OK || namespace_value.type==FVM_VALUE_UNDEFINED);
    std::string box,obj;
    CHECK(solids(context,box));
    CHECK(profiles(context));
    CHECK(section_sweeps(context,box));
    CHECK(guided_sweeps(context,box));
    CHECK(boundary_sweeps(context));
    CHECK(limit(context,box));
    CHECK(curves(context,box));
    CHECK(string_result(context,"mesh",Args()<<box<<0.1<<0.3,obj));
    CHECK(mesh_check(obj));
    CHECK(fvm_gc_collect(context,0)==FVM_OK);
    CHECK(abc_volume(root,box));
    CHECK(fvm_native_module_open(context,path,0,&other)==FVM_OK);
    FVM_Value arg,result;
    CHECK(fvm_native_module_object(other,&cad_other)==FVM_OK && cad_other!=cad);
    CHECK(fvm_native_extension_publish(context,"OtherCAD",8,cad_other)==FVM_OK);
    CHECK(fvm_value_string_bytes(&arg,box.data(),box.size())==FVM_OK);
    CHECK(fvm_object_call(context,cad_other,"volume",1,&arg,&result)!=FVM_OK);
    CHECK(fvm_native_module_close(other)==FVM_OK);
    CHECK(invoke(context,"drop",Args()<<box,result));
    CHECK(fvm_object_call(context,cad,"volume",1,&arg,&result)!=FVM_OK);
    CHECK(invoke(context,"clear",Args(),result));
    for (int i=0;i<128;++i)
    {
        CHECK(string_result(context,"box",Args()<<1.0<<1.0<<1.0,obj));
    }
    CHECK(invoke(context,"box",Args()<<1.0<<1.0<<1.0,result,FVM_OUT_OF_MEMORY));
    CHECK(invoke(context,"clear",Args(),result));
    CHECK(string_result(context,"box",Args()<<1.0<<1.0<<1.0,box));
    fvm_context_destroy(context);
    CHECK(fvm_native_module_close(module)==FVM_OK);
    std::printf("PASS CAD mode=%d\n",mode);
    return true;
}
}


/* EN: Test the actual independent local module. RU: Проверить реальный локальный модуль. */
int main(int argc,char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime=0;
    if (argc!=2 || fvm_config_init(&config)!=FVM_OK || fvm_runtime_create(&config,&runtime)!=FVM_OK)
    {
        return 1;
    }
    const bool ready=exercise(runtime,argv[1],FVM_EXECUTION_INTERPRETER) &&
        (!fvm_jit_available() || exercise(runtime,argv[1],FVM_EXECUTION_JIT));
    fvm_runtime_destroy(runtime);
    return ready ? 0 : 1;
}
