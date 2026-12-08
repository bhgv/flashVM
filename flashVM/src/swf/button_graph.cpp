/* Copyright (c) 2026 bhgv
 * EN: Publish portable independent button state frames and scale grid metadata.
 * RU: Построение переносимых кадров состояний кнопок и параметров сеток.
 */
#include "timeline.hpp"
#include "button_constants.h"
#include "../core/runtime.hpp"

namespace
{


/* [GC:] EN: Copy button's actions to symbol from source, retaining their
 * positions when debug_image identifies the SWF. Report allocation failures.
 * RU: Скопировать действия button в symbol из source, сохраняя смещения
 * при известном debug_image. Передать ошибки выделения памяти вызывающему. */
FVM_Result build_actions(FVM_Context *context, FVM_Object *symbol, const FVM_SWFButton &button,
    const fvm_detail::vector<unsigned char> &source, unsigned long debug_image)
{
    FVM_Object *actions = 0;
    FVM_Result result = fvm_object_create(context, &actions);
    if (result != FVM_OK)
    {
        return result;
    }
    for (size_t index = 0; index < button.actions.size(); ++index)
    {
        const FVM_SWFButtonAction &action = button.actions[index];
        FVM_Object *entry = 0;
        result = fvm_object_create(context, &entry);
        if (result == FVM_OK)
        {
            const FVM_DebugOrigin origin = {debug_image, action.offset, action.size};
            result = fvm_swf::store_block(context, entry, 0, source.begin() + action.offset, action.size, &origin);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Value value;
        fvm_value_number(&value, action.mask);
        entry->properties["events"] = value;
        fvm_value_number(&value, action.key);
        entry->properties["key"] = value;
        actions->indexed[(unsigned long)index] = fvm_swf::managed(entry);
    }
    symbol->properties["button_actions"] = fvm_swf::managed(actions);
    FVM_Value menu;
    fvm_value_boolean(&menu, button.menu);
    symbol->properties["button_menu"] = menu;
    if (button.authored_sounds)
    {
        FVM_Object *sounds = 0;
        result = fvm_object_create(context, &sounds);
        if (result != FVM_OK)
        {
            return result;
        }
        for (unsigned int i = 0; i < FVM_SWF_BUTTON_SOUND_SLOTS; ++i)
        {
            if (button.sounds[i] != (size_t)-1)
            {
                FVM_Value value;
                fvm_value_number(&value, (double)button.sounds[i]);
                sounds->indexed[i] = value;
            }
        }
        symbol->properties["button_sounds"] = fvm_swf::managed(sounds);
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See button.hpp. / См. button.hpp. */
FVM_Result fvm_swf_build_buttons(FVM_Context *context, FVM_Object *definitions,
    const fvm_detail::vector<unsigned char> &source, const FVM_SWFButtonResources &resources, unsigned long debug_image)
{
    typedef fvm_detail::map<unsigned long, FVM_SWFButton> Buttons;
    for (Buttons::const_iterator item = resources.buttons.begin(); item != resources.buttons.end(); ++item)
    {
        FVM_Object *symbol = 0;
        const FVM_Result result = fvm_object_create(context, &symbol);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Value value;
        fvm_value_number(&value, item->first);
        symbol->properties["id"] = value;
        fvm_value_number(&value, FVM_BUTTON_HIT_FRAME);
        symbol->properties["total"] = value;
        definitions->indexed[item->first] = fvm_swf::managed(symbol);
    }
    for (Buttons::const_iterator item = resources.buttons.begin(); item != resources.buttons.end(); ++item)
    {
        const FVM_SWFButton &button = item->second;
        fvm_swf::Timeline states;
        states.id = button.id;
        states.frames = FVM_BUTTON_HIT_FRAME;
        states.labels.resize(states.frames);
        for (unsigned frame = FVM_BUTTON_UP_FRAME; frame <= FVM_BUTTON_HIT_FRAME; ++frame)
        {
            const unsigned state = 1U << (frame - 1);
            for (size_t i = 0; i < button.records.size(); ++i)
            {
                if (button.records[i].states & state)
                {
                    FVM_SWFPlacement placement = button.records[i].placement;
                    placement.frame = frame;
                    states.controls.push_back(placement);
                }
            }
        }
        FVM_Object *symbol = definitions->indexed[item->first].object;
        FVM_Object *frames = 0;
        FVM_Result result = fvm_swf::build_frames(context, source, states, definitions, &frames);
        if (result == FVM_OK)
        {
            result = build_actions(context, symbol, button, source, debug_image);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        symbol->properties["frames"] = fvm_swf::managed(frames);
    }

    typedef fvm_detail::map<unsigned long, FVM_PathBounds> Grids;
    for (Grids::const_iterator item = resources.grids.begin(); item != resources.grids.end(); ++item)
    {
        FVM_Object *symbol = definitions->indexed[item->first].object;
        if (!symbol || symbol->properties.find("kind") != symbol->properties.end() ||
            symbol->properties.find("edit_text") != symbol->properties.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *grid = 0;
        const FVM_Result result = fvm_object_create(context, &grid);
        if (result != FVM_OK)
        {
            return result;
        }
        const char *names[] = {"xMin", "yMin", "xMax", "yMax"};
        const FVM_PathBounds &rect = item->second;
        const double coordinates[] = {rect.x_min, rect.y_min, rect.x_max, rect.y_max};
        for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
        {
            FVM_Value value;
            fvm_value_number(&value, coordinates[i]);
            grid->properties[names[i]] = value;
        }
        symbol->properties["scaling_grid"] = fvm_swf::managed(grid);
    }
    return FVM_OK;
}
