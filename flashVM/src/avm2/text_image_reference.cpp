/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve a named HTML image to stable, movie-owned display content.
 * RU: Разрешать именованное HTML-изображение в постоянный объект сцены фильма.
 */
#include "text_field.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "domain_resource.hpp"
#include "library_values.hpp"
#include "loader.hpp"
#include "loader_job.hpp"
#include "movie_security.hpp"
#include "reflection.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/text_html.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Match supported authored display classes without calling a non-display constructor.
 * RU: Определить поддерживаемый класс сцены без вызова постороннего конструктора. */
bool display_source(FVM_Context *context, const FVM_Value &token)
{
    const FVM_AVM2Movie *domain = fvm_avm2_class_domain(context, token);
    const size_t index = domain ? class_index(*domain, token) : FVM_AVM2_NO_CLASS;
    if (index == FVM_AVM2_NO_CLASS)
    {
        return false;
    }
    const GlobalNative base = domain->classes[index].base;
    return base == NativeMovieClip || base == NativeSprite || base == NativeShape ||
        base == NativeBitmap || base == NativeSimpleButton;
}
}


/* [GC:] EN/RU: See text_field.hpp. / См. text_field.hpp. */
FVM_Result TextOperation::image_reference(FVM_Object &clip, FVM_Object &field, const FVM_Value &argument, FVM_Value &out)
{
    FVM_Context *context = clip.owner;
    fvm_detail::vector<FVM_Value> values(3);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = argument;
    FVM_Result result = frame_.coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS);
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_Value &id = values[0];
    out = object(0);
    FVM_Object *state = 0, *table = 0;
    if (id.type != FVM_VALUE_STRING || private_object(&field, FVM_TEXT_HTML_STATE, state) != FVM_OK ||
        private_object(state, FVM_TEXT_HTML_IMAGES, table) != FVM_OK)
    {
        return FVM_OK;
    }
    const Properties::const_iterator item = table->properties.find(fvm_detail::string(id.string, fvm_string_size(id)));
    if (item == table->properties.end())
    {
        return FVM_OK;
    }
    result = check_display_script(context, &clip);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object &image = *item->second.object;
    FVM_ObjectRootScope keep_state(context, state);
    FVM_ObjectRootScope retained(context, &image);
    if (fvm_movieclip_storage::field(&image, FVM_TEXT_HTML_IMAGE_OBJECT, out) == FVM_OK)
    {
        return FVM_OK;
    }
    out = object(0);
    FVM_Object *domain = display_security_movie(&clip);
    FVM_ObjectRootScope keep_domain(context, domain);
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(domain);
    FVM_Object *root = 0;
    if (!plan || plan->entries.empty() || private_object(plan->library, "root", root) != FVM_OK)
    {
        return FVM_OK;
    }
    if (fvm_movieclip_storage::field(&image, FVM_TEXT_HTML_IMAGE_SOURCE, values[0]) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    image.properties[FVM_TEXT_HTML_IMAGE_OBJECT] = object(0);
    Script owner(context, *plan, 0, root, frame_.script_.work);
    result = lookup_definition(owner, plan, values[0], false, frame_.available_, frame_.depth_ + 1, values[1]);
    if (result == FVM_OK && display_source(context, values[1]))
    {
        result = frame_.construct(values[1], 0, 0, values[2]);
    }
    else if (result == FVM_NOT_FOUND)
    {
        result = construct_loader(owner, NativeLoader, 0, 0, values[2]);
        if (result == FVM_OK)
        {
            result = enqueue_load(owner, loader_info(values[2].object), values[0]);
        }
    }
    else if (result == FVM_OK)
    {
        values[2] = object(0);
    }
    if (result != FVM_OK)
    {
        image.properties.erase(FVM_TEXT_HTML_IMAGE_OBJECT);
        return result;
    }
    FVM_Object *current = 0;
    if (private_object(&field, FVM_TEXT_HTML_STATE, current) == FVM_OK && current == state)
    {
        image.properties[FVM_TEXT_HTML_IMAGE_OBJECT] = values[2];
        out = values[2];
    }
    return FVM_OK;
}
}
