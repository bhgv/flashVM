/* Copyright (c) 2026 bhgv
 * [GC:] EN: Expose LoaderInfo on loaded media and displays in the owning movie.
 * RU: Предоставить LoaderInfo для загруженных ресурсов и объектов исходного фильма.
 */
#ifndef FVM_AVM2_LOADER_INFO_HPP
#define FVM_AVM2_LOADER_INFO_HPP
#include "flashvm/value.h"

namespace fvm_avm2
{


/* [GC:] EN: Create managed metadata for an optional rooted loader. The caller must root
 * out before further allocation. On failure no object is published to the display list.
 * RU: Создать управляемые метаданные для необязательного удерживаемого loader.
 * До дальнейших выделений нужно удержать out. При ошибке сцена не меняется. */
FVM_Result new_loader_info(FVM_Context *context, FVM_Object *loader, FVM_Object *&out);


/* [GC:] EN: Resolve stable metadata for display or return null outside a loaded movie.
 * The returned value is retained by its content root. Non-displays return FVM_NOT_FOUND.
 * RU: Найти общие метаданные для display или вернуть null вне загруженного фильма.
 * Корень фильма удерживает результат. Для объектов вне сцены вернуть FVM_NOT_FOUND. */
FVM_Result read_display_loader_info(FVM_Object &display, FVM_Value &out);


/* [GC:] EN: Read parameters from rooted info's source and return a new Object.
 * RU: Прочитать параметры источника удерживаемого info и вернуть новый Object. */
FVM_Result read_loader_parameters(FVM_Object &info, FVM_Value &out);


/* [GC:] EN: Return the stable script-dispatchable channel owned by rooted info.
 * RU: Вернуть постоянный канал скриптовых событий удерживаемого info. */
FVM_Result read_loader_shared_events(FVM_Object &info, FVM_Value &out);


/* [GC:] EN: Read the domain relation of already published native content.
 * RU: Прочитать отношение доменов уже опубликованного нативного содержимого. */
FVM_Result read_loader_relationship(FVM_Object &info, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Resolve LoaderInfo using the defining movie of a rooted authored
 * class or instance. Built-ins without their own movie yield null.
 * RU: Найти LoaderInfo по фильму, определившему удерживаемый класс или экземпляр.
 * Встроенные классы без собственного фильма возвращают null. */
FVM_Result loader_info_for_definition(FVM_Context *context, const FVM_Value &value, FVM_Value &out);
}
#endif
