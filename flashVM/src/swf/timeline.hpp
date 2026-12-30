/* Copyright (c) 2026 bhgv
 * EN: Native SWF timeline records and the importer stages that own them.
 * RU: Записи шкалы SWF и этапы их переноса в управляемые объекты.
 */
#ifndef FVM_SWF_TIMELINE_HPP
#define FVM_SWF_TIMELINE_HPP /* Guard the native timeline and dictionary model. */
#include "bitmap.hpp"
#include "button.hpp"
#include "morph.hpp"
#include "document.hpp"
#include "import_assets.hpp"
#include "placement.hpp"
#include "retained_bytes.hpp"
#include "shape.hpp"
#include "timeline_stream.hpp"
#include "video.hpp"
#include "flashvm/flashvm.h"


struct FVM_SWFTextResources; /* Native-only font and text validation during import. */
struct FVM_AVM2Movie;       /* Script plan retained separately from the native dictionary. */

namespace fvm_swf
{


/* EN: Borrow a validated range in the canonical SWF. No bytecode is copied here.
 * RU: Диапазон проверенного байткода в каноническом SWF без копирования. */
struct ActionRange
{
    unsigned int frame; /* One-based destination frame. */
    size_t offset;      /* First action byte in the decoded SWF. */
    size_t size;        /* Validated action byte count. */
};


/* Parsed timeline data contains offsets only; it owns no interpreter objects. */
struct SoundRange
{
    unsigned int frame;    /* Frame of the timeline containing this StartSound. */
    unsigned long ordinal; /* Canonical StartSound ordinal. */
};


/* Parsed timeline with independently ordered sound notifications. */
struct Timeline
{
    unsigned int id;                              /* Zero identifies the root; nonzero IDs identify sprites. */
    unsigned int frames;                          /* Declared number of frames. */
    fvm_detail::vector<SoundRange> sounds;        /* Notifications, never replayed as visual reconstruction controls. */
    TimelineStream stream;                        /* Stream headers and ranges in an independently playing timeline. */
    bool sound_source;                            /* The timeline needs matching canonical context bytes. */
    fvm_detail::map<unsigned long, bool> sound_ids; /* Validated DefineSound identities, excluding font records. */
    size_t sound_events;                          /* Next ordinal for all timelines and buttons (used by root). */
    FVM_SWFDocument document;                     /* Borrowed root metadata copied into managed frame storage later. */
    fvm_detail::vector<FVM_SWFPlacement> controls;       /* Ordered display-list controls for all frames. */
    fvm_detail::vector<ActionRange> actions;      /* Independent DoAction byte ranges. */
    fvm_detail::vector<ActionRange> initializers; /* Root DoInitAction blocks in source order. */
    fvm_detail::vector<fvm_detail::string> labels; /* Optional label at each frame. */
    fvm_detail::vector<ImportBatch> imports;        /* External dictionary requests in root file order. */


    /* Initialize a parsed timeline without allocating managed state. */
    Timeline() : id(0), frames(0), sound_source(false), sound_events(0)
    {
    }
};


/* EN: Register sounds and their ordered controls against the loaded canonical SWF.
 * RU: Зарегистрировать звуки и их очередность по загруженному каноническому SWF. */
FVM_Result read_timeline_sound(FVM_Context *context, const fvm_detail::vector<unsigned char> &bytes,
    size_t offset, size_t size, unsigned int tag, unsigned int version, unsigned int frame, Timeline &timeline, size_t &sound_events,
    fvm_detail::map<unsigned long, bool> &known, FVM_SWFButtonResources &buttons);


/* EN: Linkage for a declared character. / RU: Имя связи объявленного ресурса. */
struct Export
{
    unsigned int id;         /* Source character ID. */
    fvm_detail::string name; /* NUL-terminated linkage name copied from SWF. */
    bool sound;              /* Omit audio resources from the visual dictionary. */
};


/* EN: Check that the library can supply artwork without executing AVM1 actions,
 * including actions on child timelines, placement and button transitions.
 * RU: Проверить, что библиотека отдаёт графику без действий AVM1, включая
 * действия дочерних шкал, размещений и переходов кнопок. */
bool script_free_artwork(const Timeline &root, const fvm_detail::vector<Timeline> &sprites,
    const FVM_SWFButtonResources &buttons);


/* EN: Validate a canonical stream starting at at and ending before end. A root
 * supplies dictionary outputs. Sprites borrow known and publish only their own
 * controls. Version and bitmap_limit bound decoding. The mute flag applies to root
 * sound blocks already validated by the caller. A detached or explicitly retained root keeps PCM blocks.
 * avm2 applies to the whole movie dictionary, including nested controls.
 * RU: Проверить канонический поток [at, end). Корень заполняет словари,
 * спрайт заимствует known и заполняет свою шкалу. version и bitmap_limit ограничивают
 * разбор. Флаг mute относится к уже проверенным блокам звука корня. Отдельно
 * загруженный или явно выбранный корень хранит блоки PCM. avm2 относится ко всему
 * словарю фильма, в том числе к командам вложенных спрайтов. */
FVM_Result inspect_timeline(FVM_Context *context, const fvm_detail::vector<unsigned char> &bytes,
    size_t at, size_t end, unsigned int version, Timeline &timeline,
    fvm_detail::vector<Timeline> *sprites, fvm_detail::vector<Export> *exports,
    fvm_detail::vector<FVM_SWFShape> *shapes, fvm_detail::vector<FVM_SWFBitmap> *bitmaps,
    size_t bitmap_limit, fvm_detail::map<unsigned long, bool> &known, FVM_SWFTextResources *text,
    FVM_SWFVideos &videos, FVM_SWFMorphs &morphs, FVM_SWFButtonResources &buttons, bool mute_root_streams = false,
    size_t *shared_sound_events = 0, bool retain_root_streams = false, bool avm2 = false);


/* EN: Select and validate registered display resources outside the ordinary shape/bitmap branches.
 * RU: Выбрать и проверить дополнительные ресурсы сцены вне веток фигур и изображений. */
bool extended_resource_tag(unsigned tag);
FVM_Result read_extended_resource(const unsigned char *source, size_t offset, size_t size,
    unsigned tag, unsigned version, bool root, bool avm2, const fvm_detail::vector<FVM_SWFBitmap> *bitmaps,
    fvm_detail::map<unsigned long, bool> &known, FVM_SWFVideos &videos, FVM_SWFMorphs &morphs,
    FVM_SWFButtonResources &buttons, fvm_detail::vector<ImportBatch> &imports);


/* EN: Validate a shape's identity and bitmap references before registering it.
 * RU: Проверить идентификатор фигуры и ссылки на изображения до регистрации. */
FVM_Result validate_shape(unsigned version, const FVM_SWFShape &shape,
    const fvm_detail::vector<FVM_SWFBitmap> *bitmaps, const fvm_detail::map<unsigned long, bool> &known);


/* EN: Return the first supported SWF version of a text resource tag, or zero.
 * RU: Вернуть первую версию SWF тега текста или ноль. */
unsigned int text_resource_version(unsigned int tag);


/* EN: Register a font, text shape or font settings in the temporary dictionaries.
 * RU: Зарегистрировать шрифт, текстовую фигуру или настройки во временных словарях. */
FVM_Result read_text_resource(const unsigned char *bytes, size_t size, unsigned int tag, unsigned int version,
    FVM_SWFTextResources &resources, fvm_detail::vector<FVM_SWFShape> &shapes,
    fvm_detail::map<unsigned long, bool> &known);


/* [GC:] EN: Wrap a managed object as a borrowed edge. RU: Обернуть объект для сохранения ссылки. */
FVM_Value managed(FVM_Object *object);


/* [GC:] EN: Turn one parsed timeline and its borrowed source and dictionary into owned frames.
 * RU: Построить управляемые кадры из шкалы, исходных байтов и словаря. */
FVM_Result build_frames(FVM_Context *c, const fvm_detail::vector<unsigned char> &bytes,
    const Timeline &timeline, FVM_Object *definitions, FVM_Object **out, size_t *remaining = 0,
    unsigned long debug_image = 0);


/* EN: Check the native kind of resolved imports against the movie's linked classes before publication.
 * RU: Сверить типы ресурсов импорта со связанными классами фильма до публикации. */
FVM_Result validate_import_symbols(const FVM_AVM2Movie &movie, const fvm_detail::vector<ImportedSymbol> &imports);


/* [GC:] EN: Build and attach resource definitions and linkage to clip using the owning context.
 * RU: Создать и присоединить к clip ресурсы и имена из словарей контекста. */
FVM_Result build_library(FVM_Context *c, const fvm_detail::vector<unsigned char> &bytes,
    unsigned int version, const fvm_detail::vector<Timeline> &sprites, const fvm_detail::vector<Export> &exports,
    const fvm_detail::vector<FVM_SWFShape> &shapes, const fvm_detail::vector<FVM_SWFBitmap> &bitmaps,
    const FVM_SWFTextResources &text, const FVM_SWFVideos &videos, const FVM_SWFMorphs &morphs,
    const FVM_SWFButtonResources &buttons, const fvm_detail::vector<ImportedSymbol> &imports, FVM_Object *clip,
    size_t *remaining, unsigned long debug_image);
}
#endif
