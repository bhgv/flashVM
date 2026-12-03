/* Copyright (c) 2026 bhgv
 * EN: Parsed button records and scaling grids before managed dictionary construction.
 * RU: Записи кнопок и сеток масштабирования до построения управляемого словаря.
 */
#ifndef FVM_SWF_BUTTON_HPP
#define FVM_SWF_BUTTON_HPP /* Guard authored control definitions. */
#include "placement.hpp"
#include "button_constants.h"


/* EN: One conditional action with a slice of the canonical SWF.
 * RU: Одно условное действие с диапазоном исходного SWF. */
struct FVM_SWFButtonAction
{
    unsigned mask; /* State transitions that invoke the block. */
    unsigned key;  /* Raw button KeyPress selector, zero if absent. */
    size_t offset; /* Start of bytecode in the canonical file. */
    size_t size;   /* Counted bytecode with its ActionEnd. */
};


/* EN: One visual record shared by any authored state named in states.
 * RU: Одна запись отображения для состояний, указанных в states. */
struct FVM_SWFButtonRecord
{
    FVM_SWFPlacement placement; /* Child identity, matrix, color and raster effects. */
    unsigned states;            /* Up, Over, Down and HitTest applicability. */
};


/* EN: Keep an authored button's records in their file order.
 * RU: Хранить записи авторской кнопки в порядке файла. */
struct FVM_SWFButton
{
    unsigned id; /* Dictionary character ID. */
    bool menu;   /* Whether press tracking may transfer to another menu button. */
    bool authored_sounds; /* Whether a DefineButtonSound tag has bound the slots. */
    size_t sounds[FVM_SWF_BUTTON_SOUND_SLOTS]; /* Root event ordinals or the absent sentinel. */
    fvm_detail::vector<FVM_SWFButtonRecord> records; /* Owned visual states. */
    fvm_detail::vector<FVM_SWFButtonAction> actions; /* Validated views into the canonical SWF. */


    /* EN: Prepare an empty regular button. / RU: Подготовить пустую обычную кнопку. */
    FVM_SWFButton() : id(0), menu(false), authored_sounds(false)
    {
        for (size_t i = 0; i < FVM_SWF_BUTTON_SOUND_SLOTS; ++i)
        {
            sounds[i] = (size_t)-1;
        }
    }
};


/* EN: Collect extra authored display resources for the shared dictionary.
 * RU: Собрать дополнительные ресурсы сцены в общем словаре. */
struct FVM_SWFButtonResources
{
    fvm_detail::map<unsigned long, FVM_SWFButton> buttons; /* Button definitions by character. */
    fvm_detail::map<unsigned long, FVM_PathBounds> grids; /* Split rectangles by sprite or button. */
};


/* EN: Parse one bounded button or grid tag against already known dictionary entries.
 * RU: Прочитать ограниченный тег кнопки или сетки по добавленным элементам словаря. */
FVM_Result fvm_swf_button_tag(FVM_SWFButtonResources &resources, fvm_detail::map<unsigned long, bool> &known,
    const unsigned char *source, size_t offset, size_t size, unsigned tag, unsigned version);


/* [GC:] EN: Build independent button state frames, actions and optional scaling grids.
 * RU: Построить независимые кадры состояний, действия кнопок и сетки масштабирования. */
FVM_Result fvm_swf_build_buttons(FVM_Context *context, FVM_Object *definitions,
    const fvm_detail::vector<unsigned char> &source, const FVM_SWFButtonResources &resources);
#endif
