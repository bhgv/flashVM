/* Copyright (c) 2026 bhgv
 * EN: Build the managed SWF resource dictionary before it becomes visible.
 * RU: Построение управляемого словаря SWF до публикации.
 */
#include "timeline.hpp"
#include "shape_graph.hpp"
#include "font.hpp"
#include "../standard/base_state.hpp"
#include "../standard/bitmap_state.hpp"
#include "../standard/movieclip_provenance_constants.h"
#include <cstring>

namespace fvm_swf
{


/* [GC:] EN/RU: See timeline.hpp. / См. timeline.hpp. */
FVM_Result build_library(FVM_Context *c,
                         const fvm_detail::vector<unsigned char> &bytes,
                         unsigned int version,
                         const fvm_detail::vector<Timeline> &sprites,
                         const fvm_detail::vector<Export> &exports,
                         const fvm_detail::vector<FVM_SWFShape> &shapes,
                         const fvm_detail::vector<FVM_SWFBitmap> &bitmaps,
                         const FVM_SWFTextResources &text,
                         FVM_Object *clip)
{
    FVM_Object *library = 0, *definitions = 0, *names = 0;
    FVM_Result r = fvm_object_create(c, &library);
    if (r != FVM_OK)
    {
        return r;
    }
    r = fvm_object_create(c, &definitions);
    if (r != FVM_OK)
    {
        return r;
    }
    r = fvm_object_create(c, &names);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] Allocate all definition identities before installing any inter-definition edges. */
    for (size_t i = 0; i < sprites.size(); ++i)
    {
        FVM_Object *definition = 0;
        r = fvm_object_create(c, &definition);
        if (r != FVM_OK)
        {
            return r;
        }
        FVM_Value total, id;
        fvm_value_number(&total, sprites[i].frames);
        fvm_value_number(&id, sprites[i].id);
        definition->properties["total"] = total;
        definition->properties["id"] = id;
        definitions->indexed[sprites[i].id] = managed(definition);
    }
    for (size_t i = 0; i < bitmaps.size(); ++i)
    { /* [GC:] Allocate the dictionary holder before linking bitmap identity into shape fills. */
        FVM_Object *definition = 0;
        r = fvm_object_create(c, &definition);
        if (r != FVM_OK)
        {
            return r;
        }
        FVM_Value pixels;
        r = fvm_bitmap_create_pixels(
            c, bitmaps[i].width, bitmaps[i].height, bitmaps[i].transparent, bitmaps[i].pixels, &pixels);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] The dictionary owns the decoded bitmap before any fills reference it. */
        definition->properties["bitmap_data"] = pixels;
        /* [GC:] Retain each resource holder while constructing its optional direct-display
         * geometry. */
        definitions->indexed[bitmaps[i].id] = managed(definition);
        FVM_SWFShape geometry;
        geometry.id = bitmaps[i].id;
        geometry.bounds.x_min = geometry.bounds.y_min = 0;
        geometry.bounds.x_max = bitmaps[i].width;
        geometry.bounds.y_max = bitmaps[i].height;
        FVM_SWFShapePaint paint;
        paint.bitmap_id = bitmaps[i].id;
        paint.bitmap_type = 0x41;
        const double xy[] = {0,
                             0,
                             (double)bitmaps[i].width,
                             0,
                             (double)bitmaps[i].width,
                             (double)bitmaps[i].height,
                             0,
                             (double)bitmaps[i].height};
        for (unsigned j = 0; j < 8; j += 2)
        {
            FVM_PathCommand command;
            std::memset(&command, 0, sizeof(command));
            command.verb = j ? FVM_PATH_LINE : FVM_PATH_MOVE;
            command.x[0] = xy[j];
            command.y[0] = xy[j + 1];
            paint.commands.push_back(command);
        }
        FVM_PathCommand close;
        std::memset(&close, 0, sizeof(close));
        close.verb = FVM_PATH_CLOSE;
        paint.commands.push_back(close);
        geometry.paints.push_back(paint);
        r = fvm_swf_shape_build(c, geometry, &definition, definitions);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] Keep the resource bitmap accessible independently of its static paint descriptor.
         */
        definition->properties["bitmap_data"] = pixels;
        /* [GC:] Publish the complete static definition with the same bitmap resource identity. */
        definitions->indexed[bitmaps[i].id] = managed(definition);
    }
    for (size_t i = 0; i < shapes.size(); ++i)
    {
        FVM_Object *definition = 0;
        r = fvm_swf_shape_build(c, shapes[i], &definition, definitions);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] The dictionary owns the managed solid vector resource. */
        definitions->indexed[shapes[i].id] = managed(definition);
    }
    for (fvm_detail::map<unsigned long, FVM_SWFEditText>::const_iterator i = text.fields.begin();
         i != text.fields.end(); ++i)
    {
        FVM_Object *definition = 0;
        r = fvm_swf_build_edit_text(c, i->second, &definition);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] Retain the immutable definition until the owning timeline creates fields. */
        definitions->indexed[i->first] = managed(definition);
    }
    for (size_t i = 0; i < sprites.size(); ++i)
    {
        FVM_Object *frames = 0;
        r = build_frames(c, bytes, sprites[i], definitions, &frames);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] A definition owns its frames, which may refer to earlier definitions. */
        definitions->indexed[sprites[i].id].object->properties["frames"] = managed(frames);
    }
    fvm_detail::map<unsigned long, fvm_detail::string> previous;
    for (size_t i = 0; i < exports.size(); ++i)
    {
        fvm_detail::map<unsigned long, fvm_detail::string>::iterator old = previous.find(exports[i].id);
        if (old != previous.end())
        {
            fvm_detail::map<fvm_detail::string, FVM_Value>::iterator binding = names->properties.find(old->second);
            if (binding != names->properties.end() &&
                binding->second.object == definitions->indexed[exports[i].id].object)
            {
                names->properties.erase(old->second);
            }
        }
        previous[exports[i].id] = exports[i].name;
        names->properties[exports[i].name] = definitions->indexed[exports[i].id];
    }
    for (fvm_detail::map<fvm_detail::string, FVM_Value>::iterator i = names->properties.begin();
         i != names->properties.end();
         ++i)
    {
        FVM_Value linkage;
        fvm_value_string(&linkage, i->first.c_str());
        r = fvm_object_set(c, i->second.object, "linkage", &linkage);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    FVM_Object *classes = 0;
    r = fvm_base_class_registry(c, &classes);
    if (r != FVM_OK && r != FVM_NOT_FOUND)
    {
        return r;
    }
    /* [GC:] The library retains the live class registry, builtin prototype and all definitions. */
    if (classes)
    {
        library->properties["classes"] = managed(classes);
    }
    FVM_Value movie_version;
    fvm_value_number(&movie_version, version);
    /* Retain source provenance through reloads and graph transport of any descendant. */
    library->properties[FVM_MOVIECLIP_LIBRARY_VERSION_NAME] = movie_version;
    library->properties["prototype"] = managed(clip->prototype);
    library->properties["sprites"] = managed(definitions);
    library->properties["exports"] = managed(names);
    /* [GC:] Descendants retain the source root used by importer-scope init actions. */
    library->properties["root"] = managed(clip);
    /* [GC:] Publishing this edge makes the library travel with any owning clip. */
    clip->resource_result.object->properties["library"] = managed(library);
    return FVM_OK;
}
}
