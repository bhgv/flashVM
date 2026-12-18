/* Copyright (c) 2026 bhgv
 * [GC:] EN: Initialize authored MovieClip children in native depth order.
 * RU: Инициализировать авторские MovieClip в порядке нативных глубин.
 */
#include "proxy.hpp"
#include "abc_ids.h"
#include "scene.hpp"
#include "domain_resource.hpp"
#include "instance.hpp"
#include "font.hpp"
#include "graphics.hpp"
#include "frame_phases.hpp"
#include "host_bindings.hpp"
#include "timeline_fields.hpp"
#include "../avm1/encoding_constants.h"
#include "../core/depth_order.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "../standard/movieclip_button_states.hpp"
#include "../standard/movieclip_construction.hpp"
#include "../standard/movieclip_scene.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../standard/scene_constants.h"
#include "flashvm/exception.h"
#include <cstring>

namespace
{
using namespace fvm_avm2;
using namespace fvm_movieclip_storage;

const char Primed[] = "__avm2_first_scene"; /* A newly placed clip's first frame was prepared. */


/* [GC:] EN: Raise the VerifyError for constructing an interface with the counted name.
 * RU: Бросить VerifyError при создании экземпляра интерфейса с именем name. */
FVM_Result unimplemented_constructor(FVM_Context *context, const FVM_Value &name)
{
    const char prefix[] = "Error #1001: The method ";
    const char suffix[] = "() is not implemented.";
    const size_t head = sizeof(prefix) - 1;
    const size_t tail = sizeof(suffix) - 1;
    const size_t length = fvm_value_string_size(&name);
    if (length > static_cast<size_t>(-1) - head - tail)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<char> message(head + length + tail);
    std::memcpy(message.begin(), prefix, head);
    std::memcpy(message.begin() + head, name.string, length);
    std::memcpy(message.begin() + head + length, suffix, tail);
    FVM_Value args[2], error;
    FVM_Result result = fvm_value_string_bytes(args, message.begin(), message.size());
    if (result == FVM_OK)
    {
        fvm_value_number(args + 1, FVM_AVM2_UNIMPLEMENTED_METHOD_ERROR);
        result = construct_error(context, NativeVerifyError, 2, args, error);
    }
    return result == FVM_OK ? fvm_exception_raise(context, &error) : result;
}


/* EN: Identify a fresh authored clip or the exact imported alias in this movie's dictionary.
 * RU: Найти новый авторский клип или точный псевдоним импорта в словаре этого фильма. */
unsigned long pending_symbol(const FVM_AVM2Movie &movie, FVM_Object *clip)
{
    FVM_Object *data = 0, *definition = 0;
    if (!movie.library || state(clip, data) != FVM_OK ||
        data->properties.find(Primed) != data->properties.end() ||
        data->properties.find("static_art") != data->properties.end() ||
        data->properties.find("button_probe") != data->properties.end() ||
        private_object(data, "scene_symbol", definition) != FVM_OK)
    {
        return 0;
    }
    unsigned long id = 0;
    if (integer_field(definition, "id", FVM_SCENE_MAX_CHARACTER_ID, id) != FVM_OK || !id)
    {
        return 0;
    }
    if (display_node(movie, object(clip)))
    {
        return id;
    }
    FVM_Object *definitions = 0;
    if (definition->properties.find("import_library") == definition->properties.end() ||
        movie.symbols.find(id) == movie.symbols.end() ||
        private_object(movie.library, "sprites", definitions) != FVM_OK)
    {
        return 0;
    }
    const Slots::const_iterator alias = definitions->indexed.find(id);
    return alias != definitions->indexed.end() && alias->second.type == FVM_VALUE_OBJECT &&
        alias->second.object == definition ? id : 0;
}


/* [GC:] EN: Prepare clip's first frame and use movie's script domain for a freshly bound imported clip.
 * RU: Подготовить первый кадр clip и назначить домен movie импортированному клипу с привязкой. */
FVM_Result prepare_linked_scene(FVM_AVM2Movie &movie, FVM_Object *clip, bool linked)
{
    if (linked && !display_node(movie, object(clip)))
    {
        fvm_avm2_bind_timeline(clip->resource_result.object, movie.resource);
    }
    return prepare_scene(movie.owner, clip);
}


/* [GC:] EN: Materialize one authored child and construct its same-domain subtree.
 * RU: Подготовить авторский клип и вызвать конструкторы его поддерева в данном домене. */
FVM_Result construct_child(Script &script, FVM_Object *clip, unsigned long symbol, size_t available, unsigned int depth)
{
    FVM_Object *data = clip->resource_result.object;
    FVM_ObjectRootScope retained(script.context, data);
    const fvm_detail::map<unsigned long, size_t>::const_iterator match = script.movie.symbols.find(symbol);
    const bool linked = match != script.movie.symbols.end() && symbol_visible(script.movie, script.movie.classes[match->second]);
    const FVM_Result staged = prepare_linked_scene(script.movie, clip, linked);
    if (staged != FVM_OK)
    {
        return staged;
    }
    FramePhases::record_late_child(*script.context, *clip, *data);
    if (linked)
    {
        return construct_instance(script, clip, match->second, 0, 0, available, depth);
    }
    return construct_children(script, clip, available, depth);
}
}


/* EN/RU: See scene.hpp. / См. scene.hpp. */
bool fvm_avm2_scene_prepared(FVM_Object *content, unsigned long frame)
{
    unsigned long projected = 0;
    return content->properties.find(Primed) != content->properties.end() &&
        integer_field(content, "scene_frame", FVM_MOVIECLIP_MAX_FRAMES, projected) == FVM_OK && projected == frame;
}

namespace fvm_avm2
{

/* EN/RU: See scene.hpp. / См. scene.hpp. */
bool symbol_visible(const FVM_AVM2Movie &movie, const Class &klass)
{
    if (!klass.symbol_frame || klass.symbol_frame <= movie.registered_frame)
    {
        return true;
    }
    if (!movie.visible)
    {
        return false;
    }
    const Entry &registered = movie.entries[movie.visible - 1];
    return registered.frame == klass.symbol_frame && registered.block + 1U > klass.symbol_blocks;
}


/* EN: Find the closest available timeline symbol of index in this dictionary.
 * Character zero identifies the document and does not provide reusable art.
 * RU: Найти ближайший доступный символ таймлайна класса index в данном словаре.
 * Нулевой идентификатор обозначает документ и не используется как повторяемый символ. */
static unsigned long display_symbol(const FVM_AVM2Movie &movie, size_t index)
{
    for (size_t current = index; current != FVM_AVM2_NO_CLASS; current = movie.classes[current].base_class)
    {
        const Class &klass = movie.classes[current];
        if (klass.symbol && symbol_visible(movie, klass))
        {
            return klass.symbol;
        }
    }
    return 0;
}


/* [GC:] EN/RU: See scene.hpp. / См. scene.hpp. */
FVM_Result construct_class_value(Script &script, FVM_AVM2Movie &domain, size_t index, const FVM_Value &token,
                                 size_t count, const FVM_Value *args, size_t available, unsigned int depth,
                                 FVM_Value &out)
{
    const Class &klass = domain.classes[index];
    if (klass.interface_type)
    {
        return unimplemented_constructor(script.context, klass.name);
    }
    FVM_Object *root = script.root;
    if (&domain != &script.movie)
    {
        const FVM_Result result = private_object(domain.library, "root", root);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_Context *context = script.context;
    FVM_Object *receiver = 0;
    const bool display = !ordinary_base(klass.base) && klass.base != NativeFont;
    const unsigned long symbol = display ? display_symbol(domain, index) :
        symbol_visible(domain, klass) ? klass.symbol : 0;
    FVM_Result result;
    if (klass.base == NativeFont)
    {
        result = make_font(context, font_symbol(domain, symbol), receiver);
    }
    else if (klass.base == NativeArray)
    {
        result = fvm_array_create_like(context, 0, 0, &receiver, true);
    }
    else
    {
        result = display ? fvm_movieclip_create_symbol(context, domain.library, symbol, &receiver) :
            fvm_object_create(context, &receiver);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, receiver);
    if (display)
    {
        result = prepare_linked_scene(domain, receiver, symbol != 0);
    }
    if (result == FVM_OK)
    {
        Script declaring(context, domain, klass.entry, root, script.work);
        result = construct_instance(declaring, receiver, index, count, args, available, depth, &token);
    }
    if (result == FVM_OK)
    {
        out = object(receiver);
    }
    return result;
}


/* EN/RU: See scene.hpp. / См. scene.hpp. */
FVM_Result prepare_scene(FVM_Context *context, FVM_Object *clip)
{
    const FVM_Result result = fvm_movieclip_scene_run(context, clip, 1, false);
    if (result == FVM_OK)
    {
        clip->resource_result.object->properties[Primed] = number(1);
    }
    return result;
}


/* [GC:] EN/RU: See scene.hpp. / См. scene.hpp. */
FVM_Result construct_children(Script &script, FVM_Object *clip, size_t available, unsigned int depth)
{
    if (depth >= FVM_AVM1_MAX_SCRIPT_DEPTH)
    {
        return FVM_ERROR;
    }
    FVM_Object *children = 0;
    FVM_Result result = fvm_movieclip_scene_children(clip, &children);
    if (result != FVM_OK)
    {
        return result;
    }
    if (fvm_button_states(clip) && children->indexed.size() == 1)
    {
        FVM_Object *candidate = children->indexed.begin()->second.object;
        FVM_Object *data = 0;
        if (state(candidate, data) == FVM_OK &&
            data->properties.find("button_state_art") != data->properties.end())
        {
            FVM_ObjectRootScope retained(script.context, candidate);
            return construct_children(script, candidate, available, depth + 1);
        }
    }
    fvm_detail::vector<unsigned long> order;
    for (Slots::const_iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
    {
        result = script.work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (i->second.type == FVM_VALUE_OBJECT && pending_symbol(script.movie, i->second.object))
        {
            order.push_back(i->first);
        }
    }
    result = fvm_depth_order::sort(order, script.work);
    if (result != FVM_OK)
    {
        return result;
    }
    /* [GC:] A constructor can service collection before its later siblings are visited. */
    fvm_detail::vector<FVM_Value> pending;
    pending.reserve(order.size());
    for (size_t i = 0; i < order.size(); ++i)
    {
        pending.push_back(children->indexed.find(order[i])->second);
    }
    FVM_ValueVectorRootScope retained(script.context, pending);
    for (size_t i = 0; i < pending.size(); ++i)
    {
        FVM_Object *child = pending[i].object;
        const unsigned long symbol = parent(child) == clip ? pending_symbol(script.movie, child) : 0;
        if (symbol)
        {
            result = construct_child(script, child, symbol, available, depth + 1);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    return sync_timeline_fields(script, *clip);
}


/* [GC:] EN/RU: See scene.hpp. / См. scene.hpp. */
FVM_Result construct_frame_child(Script &script, FVM_Object &container, FVM_Object &child, size_t available)
{
    const unsigned long symbol = parent(&child) == &container ? pending_symbol(script.movie, &child) : 0;
    return symbol ? construct_child(script, &child, symbol, available, 1) : FVM_OK;
}


/* [GC:] EN/RU: See scene.hpp. / См. scene.hpp. */
FVM_Result construct_instance(Script &script, FVM_Object *clip, size_t index, size_t count, const FVM_Value *args,
                              size_t available, unsigned int depth, const FVM_Value *token)
{
    if (depth >= FVM_AVM1_MAX_SCRIPT_DEPTH)
    {
        return FVM_ERROR;
    }
    const Class &klass = script.movie.classes[index];
    if (klass.entry >= script.movie.visible)
    {
        return FVM_NOT_FOUND;
    }
    Script declaring(script.context, script.movie, klass.entry, script.root, script.work);
    FVM_Value definition;
    if (!token)
    {
        FVM_Result result = declaring.initialize(available, depth);
        if (result == FVM_OK)
        {
            result = declaring.get(klass.slot, definition);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        token = &definition;
    }
    if (class_index(script.movie, *token) != index)
    {
        return FVM_ERROR;
    }
    FVM_ObjectRootScope retained(script.context, token->object);
    FVM_Result result = init_instance(script.movie, clip, index, *token, script.work);
    if (result == FVM_OK && !ordinary_base(klass.base) && klass.base != NativeFont)
    {
        mark_display(clip, klass.base);
        result = construct_children(declaring, clip, available, depth);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value ignored;
    const FVM_Value receiver = object(clip);
    return Activation::invoke(declaring, klass.instance_init, receiver, count, args, available, depth, ignored);
}
}
