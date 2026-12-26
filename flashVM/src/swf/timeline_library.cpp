/* Copyright (c) 2026 bhgv
 * EN: Build the managed SWF resource dictionary before it becomes visible.
 * RU: Построение управляемого словаря SWF до публикации.
 */
#include "timeline.hpp"
#include "shape_graph.hpp"
#include "font.hpp"
#include "flashvm/swf_font4.h"
#include "flashvm/property.h"
#include "../avm2/initializer.hpp"
#include "../standard/base_state.hpp"
#include "../standard/bitmap_state.hpp"
#include "../standard/movieclip_provenance_constants.h"
#include "../standard/text_constants.h"

namespace fvm_swf
{

namespace
{
const char SpriteDefinition[] = "sprite_definition"; /* Distinguish authored sprite timelines from static art. */
}


/* EN/RU: See timeline.hpp. / См. timeline.hpp. */
FVM_Result validate_import_symbols(const FVM_AVM2Movie &movie, const fvm_detail::vector<ImportedSymbol> &imports)
{
    for (size_t i = 0; i < imports.size(); ++i)
    {
        const ImportedSymbol &symbol = imports[i];
        const fvm_detail::map<unsigned long, size_t>::const_iterator match = movie.symbols.find(symbol.local.id);
        if (match == movie.symbols.end())
        {
            continue;
        }
        const fvm_avm2::GlobalNative base = movie.classes[match->second].base;
        const fvm_detail::map<fvm_detail::string, FVM_Value> &properties = symbol.definition->properties;
        const bool compatible = symbol.font ? base == fvm_avm2::NativeFont :
            (base == fvm_avm2::NativeSimpleButton && properties.find("button_actions") != properties.end()) ||
            ((base == fvm_avm2::NativeMovieClip || base == fvm_avm2::NativeSprite) &&
             properties.find(SpriteDefinition) != properties.end());
        if (!compatible)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Bind an embedded face by linkage in the library's font table.
 * RU: Сохранить встроенный шрифт по имени связи в таблице шрифтов библиотеки. */
static FVM_Result publish_font_export(FVM_Context *context, FVM_Object *library, FVM_Object *&fonts,
    const fvm_detail::string &name, const FVM_Value &face)
{
    if (!fonts)
    {
        const FVM_Result result = fvm_object_create(context, &fonts);
        if (result != FVM_OK)
        {
            return result;
        }
        library->properties[FVM_TEXT_LIBRARY_FONT_EXPORTS_KEY] = managed(fonts);
    }
    fonts->properties[name] = face;
    return FVM_OK;
}


/* [GC:] EN: Open each borrowed CFF body once on the VM owner and store a private
 * copy in library. No native handle survives. Failure aborts the unpublished import.
 * RU: Открыть каждое тело CFF в потоке VM, сохранить копию в library и закрыть
 * нативный шрифт. Ошибка прерывает импорт до публикации словаря. */
static FVM_Result build_cff(FVM_Context *context, FVM_Object *library, const FVM_SWFTextResources &text)
{
    FVM_Object *catalog = 0;
    size_t budget = FVM_TEXT_FONT_MAX_BYTES;
    size_t slots = FVM_TEXT_FONT_MAX_FACES;
    typedef fvm_detail::map<unsigned long, FVM_SWFTextWire> Records;
    for (Records::const_iterator i = text.font_records.begin(); i != text.font_records.end(); ++i)
    {
        const FVM_SWFTextWire &wire = i->second;
        if (wire.tag != FVM_SWF_TAG_DEFINE_FONT4)
        {
            continue;
        }
        if (!slots || wire.size > budget)
        {
            return FVM_UNSUPPORTED;
        }
        --slots;
        budget -= wire.size;
        FVM_SWFFont4 info;
        FVM_Result result = fvm_swf_font4_open(wire.bytes, wire.size, 12, &info);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_font_destroy(info.font);
        if (!catalog)
        {
            result = fvm_object_create(context, &catalog);
            if (result != FVM_OK)
            {
                return result;
            }
            library->properties[FVM_TEXT_LIBRARY_CFF_KEY] = managed(catalog);
        }
        FVM_Object *face = 0;
        result = fvm_object_create(context, &face);
        if (result != FVM_OK)
        {
            return result;
        }
        catalog->indexed[info.id] = managed(face);
        FVM_Value value;
        fvm_value_boolean(&value, true);
        face->properties[FVM_TEXT_FACE_CFF_KEY] = value;
        fvm_value_number(&value, info.bold | (info.italic << 1));
        face->properties["variant"] = value;
        result = fvm_value_string(&value, info.name);
        if (result == FVM_OK)
        {
            result = fvm_object_set(context, face, "name", &value);
        }
        if (result == FVM_OK)
        {
            result = store_block(context, face, 0, wire.bytes, wire.size);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See timeline.hpp. / См. timeline.hpp. */
FVM_Result build_library(FVM_Context *c,
                         const fvm_detail::vector<unsigned char> &bytes,
                         unsigned int version,
                         const fvm_detail::vector<Timeline> &sprites,
                         const fvm_detail::vector<Export> &exports,
                         const fvm_detail::vector<FVM_SWFShape> &shapes,
                         const fvm_detail::vector<FVM_SWFBitmap> &bitmaps,
                         const FVM_SWFTextResources &text,
                         const FVM_SWFVideos &videos,
                         const FVM_SWFMorphs &morphs,
                         const FVM_SWFButtonResources &buttons,
                         const fvm_detail::vector<ImportedSymbol> &imports,
                         FVM_Object *clip,
                         size_t *remaining,
                         unsigned long debug_image)
{
    FVM_Object *library = 0, *definitions = 0, *names = 0, *font_names = 0;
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
    for (size_t i = 0; i < imports.size(); ++i)
    {
        const ImportedSymbol &symbol = imports[i];
        if (symbol.font)
        {
            r = publish_font_export(c, library, font_names, symbol.local.name, managed(symbol.definition));
            if (r != FVM_OK)
            {
                return r;
            }
            names->properties.erase(symbol.local.name);
            continue;
        }
        if (font_names)
        {
            font_names->properties.erase(symbol.local.name);
        }
        FVM_Object *alias = 0;
        r = fvm_object_create(c, &alias);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] Independent ID and linkage, shared immutable artwork and bytecode. */
        alias->properties = symbol.definition->properties;
        if (alias->properties.find("import_library") == alias->properties.end())
        {
            alias->properties["import_library"] = managed(symbol.library);
        }
        FVM_Value id;
        fvm_value_number(&id, symbol.local.id);
        alias->properties["id"] = id;
        definitions->indexed[symbol.local.id] = managed(alias);
        names->properties[symbol.local.name] = managed(alias);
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
        fvm_value_boolean(&definition->properties[SpriteDefinition], 1);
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
        fvm_swf_bitmap_geometry(bitmaps[i].id, bitmaps[i].width, bitmaps[i].height,
            FVM_SWF_FILL_BITMAP_CLIPPED, geometry);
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
    r = build_cff(c, library, text);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Object *outline_faces = 0;
    r = fvm_swf_build_font_catalog(c, text, imports, &outline_faces);
    if (r != FVM_OK)
    {
        return r;
    }
    if (outline_faces)
    {
        library->properties[FVM_TEXT_LIBRARY_CATALOG_KEY] = managed(outline_faces);
    }
    for (fvm_detail::map<unsigned long, FVM_SWFEditText>::const_iterator i = text.fields.begin();
         i != text.fields.end(); ++i)
    {
        const unsigned int font_id = i->second.font_id;
        FVM_Object *face = 0;
        const bool imported_font = font_id && text.fonts.find(font_id) == text.fonts.end();
        if (imported_font || (i->second.flags & FVM_SWF_EDIT_USE_OUTLINES))
        {
            if (outline_faces)
            {
                const fvm_detail::map<unsigned long, FVM_Value>::const_iterator entry = outline_faces->indexed.find(font_id);
                if (entry != outline_faces->indexed.end())
                {
                    face = entry->second.object;
                }
            }
            if (!face)
            {
                return imported_font ? FVM_INVALID_ARGUMENT : FVM_UNSUPPORTED;
            }
        }
        FVM_Object *definition = 0;
        r = fvm_swf_build_edit_text(c, i->second, face, &definition);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] Retain the immutable definition until the owning timeline creates fields. */
        definitions->indexed[i->first] = managed(definition);
    }
    for (size_t i = 0; i < morphs.size(); ++i)
    {
        FVM_Object *start = 0, *end = 0;
        r = fvm_swf_shape_build(c, morphs[i].start, &start, definitions);
        if (r == FVM_OK)
        {
            r = fvm_swf_shape_build(c, morphs[i].end, &end, definitions);
        }
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] The paired paint graphs remain reachable through the dictionary. */
        start->properties["morph_end_paths"] = end->properties["paths"];
        definitions->indexed[morphs[i].start.id] = managed(start);
    }
    r = fvm_swf_video_build(c, definitions, bytes, videos);
    if (r != FVM_OK)
    {
        return r;
    }
    r = fvm_swf_build_buttons(c, definitions, bytes, buttons, debug_image);
    if (r != FVM_OK)
    {
        return r;
    }
    for (size_t i = 0; i < sprites.size(); ++i)
    {
        FVM_Object *frames = 0;
        r = build_frames(c, bytes, sprites[i], definitions, &frames, remaining, debug_image);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] A definition owns its frames, which may refer to earlier definitions. */
        definitions->indexed[sprites[i].id].object->properties["frames"] = managed(frames);
        if (frames->properties.find("pcm_stream") != frames->properties.end())
        {
            FVM_Value present;
            fvm_value_boolean(&present, 1);
            library->properties["pcm_sprite_streams"] = present;
        }
    }
    FVM_Object *sounds = 0;
    fvm_detail::map<unsigned long, fvm_detail::string> previous;
    for (size_t i = 0; i < exports.size(); ++i)
    {
        const FVM_Value *face = 0;
        if (outline_faces)
        {
            const fvm_detail::map<unsigned long, FVM_Value>::const_iterator item =
                outline_faces->indexed.find(exports[i].id);
            if (item != outline_faces->indexed.end())
            {
                face = &item->second;
            }
        }
        fvm_detail::map<unsigned long, fvm_detail::string>::iterator old = previous.find(exports[i].id);
        if (old != previous.end())
        {
            fvm_detail::map<fvm_detail::string, FVM_Value>::iterator binding = names->properties.find(old->second);
            if (!exports[i].sound && !face && binding != names->properties.end() &&
                binding->second.object == definitions->indexed[exports[i].id].object)
            {
                names->properties.erase(old->second);
            }
            if (exports[i].sound && sounds)
            {
                fvm_detail::map<fvm_detail::string, FVM_Value>::iterator audio =
                    sounds->properties.find(old->second);
                if (audio != sounds->properties.end() && audio->second.number == exports[i].id)
                {
                    sounds->properties.erase(old->second);
                }
            }
            if (face && font_names)
            {
                fvm_detail::map<fvm_detail::string, FVM_Value>::iterator font = font_names->properties.find(old->second);
                if (font != font_names->properties.end() && font->second.object == face->object)
                {
                    font_names->properties.erase(old->second);
                }
            }
        }
        previous[exports[i].id] = exports[i].name;
        if (font_names)
        {
            font_names->properties.erase(exports[i].name);
        }
        if (exports[i].sound)
        {
            if (!sounds)
            {
                r = fvm_object_create(c, &sounds);
                if (r != FVM_OK)
                {
                    return r;
                }
                library->properties["sound_exports"] = managed(sounds);
            }
            FVM_Value id;
            fvm_value_number(&id, exports[i].id);
            sounds->properties[exports[i].name] = id;
            names->properties.erase(exports[i].name);
            continue;
        }
        if (sounds)
        {
            sounds->properties.erase(exports[i].name);
        }
        if (face)
        {
            r = publish_font_export(c, library, font_names, exports[i].name, *face);
            if (r != FVM_OK)
            {
                return r;
            }
            names->properties.erase(exports[i].name);
        }
        else
        {
            const fvm_detail::map<unsigned long, FVM_Value>::const_iterator item = definitions->indexed.find(exports[i].id);
            if (item == definitions->indexed.end())
            {
                return FVM_UNSUPPORTED;
            }
            names->properties[exports[i].name] = item->second;
        }
    }
    if (version >= FVM_SWF_VERSION_8 && outline_faces && font_names)
    {
        outline_faces->properties[FVM_TEXT_CATALOG_LINKAGE_KEY] = managed(font_names);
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
