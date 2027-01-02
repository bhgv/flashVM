/* Copyright (c) 2027 bhgv
 * EN: CAD session token creation, validation and explicit release.
 * RU: Создание токенов CAD, проверка и явное освобождение.
 */
#include "cad_state.hpp"
#include <BRepCheck_Analyzer.hxx>
#include <TopExp.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <cstring>
#include <limits>
#include <locale>
#include <random>
#include <sstream>
#include <iomanip>

namespace fvm_cad
{


/* EN/RU: See cad_state.hpp. / См. cad_state.hpp. */
bool Call::text(int index,size_t limit,std::string &out) const
{
    const char *data=0;
    size_t size=0;
    if (api.stack_checkstring_bytes(stack,index,&data,&size)!=FVM_OK ||
        !data || !size || size>limit || std::memchr(data,0,size))
    {
        return false;
    }
    out.assign(data,size);
    return true;
}


/* EN/RU: See cad_state.hpp. / См. cad_state.hpp. */
const TopoDS_Shape *Call::shape(int index) const
{
    std::string key;
    if (!text(index,80,key))
    {
        return 0;
    }
    const auto found=state.shapes.find(key);
    return found==state.shapes.end() ? 0 : &found->second;
}


/* EN/RU: See cad_state.hpp. / См. cad_state.hpp. */
bool Call::points(int index,std::vector<gp_Pnt> &out) const
{
    std::string input;
    if (!text(index,65536,input))
    {
        return false;
    }
    std::istringstream read(input);
    read.imbue(std::locale::classic());
    while (read >> std::ws && !read.eof())
    {
        double x,y,z;
        if (out.size()>=PointLimit || !(read>>x>>y>>z) ||
            !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) ||
            std::abs(x)>CoordinateLimit || std::abs(y)>CoordinateLimit || std::abs(z)>CoordinateLimit)
        {
            return false;
        }
        out.push_back(gp_Pnt(x,y,z));
    }
    return read.eof() && !out.empty();
}


/* EN/RU: See cad_state.hpp. / См. cad_state.hpp. */
int Call::publish(const TopoDS_Shape &shape)
{
    if (shape.IsNull())
    {
        return FVM_ERROR;
    }
    if (state.shapes.size()>=ShapeLimit || state.serial==std::numeric_limits<unsigned long>::max())
    {
        return FVM_OUT_OF_MEMORY;
    }
    TopTools_IndexedMapOfShape topology;
    TopExp::MapShapes(shape,topology);
    if (static_cast<size_t>(topology.Extent())>TopologyLimit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (!BRepCheck_Analyzer(shape).IsValid())
    {
        return FVM_ERROR;
    }
    std::ostringstream id;
    id.imbue(std::locale::classic());
    id<<state.nonce<<':'<<++state.serial;
    const std::string key=id.str();
    state.shapes.emplace(key,shape);
    const int result=string(key);
    if (result!=1)
    {
        state.shapes.erase(key);
    }
    return result;
}


/* EN: Use a new random session prefix even if the DSO is unloaded and opened
 * again. The handle is an identifier, not a pointer or authorization token.
 * RU: Новый случайный префикс даже после повторной загрузки DSO. Handle —
 * идентификатор, без указателя и без использования как средство авторизации. */
FVM_Result start(void *,void **out)
{
    State *state=0;
    try
    {
        state=new State;
        std::random_device random;
        std::ostringstream id;
        id.imbue(std::locale::classic());
        id<<"cad:"<<std::hex<<std::setfill('0');
        for (int i=0;i<4;++i)
        {
            id<<std::setw(8)<<static_cast<unsigned int>(random());
        }
        state->nonce=id.str();
        state->serial=0;
        *out=state;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        delete state;
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        delete state;
        return FVM_ERROR;
    }
}


/* EN: Release all shapes and state. RU: Освободить все фигуры и состояние. */
void stop(void *state)
{
    delete static_cast<State *>(state);
}


/* EN: Remove exactly one live handle. RU: Удалить один действующий handle. */
int drop(Call &call)
{
    std::string key;
    if (call.count()!=1 || !call.text(1,80,key))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return call.state.shapes.erase(key)==1 ? 0 : FVM_NOT_FOUND;
}


/* EN: Retire every shape without resetting the serial. RU: Снять все фигуры без сброса serial. */
int clear(Call &call)
{
    if (call.count())
    {
        return FVM_INVALID_ARGUMENT;
    }
    call.state.shapes.clear();
    return 0;
}
}
