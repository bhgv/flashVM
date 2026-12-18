/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish a decoded Loader child after validating its complete source.
 * RU: Публиковать декодированного потомка Loader после проверки всего источника.
 */
#ifndef FVM_AVM2_LOADER_CONTENT_HPP
#define FVM_AVM2_LOADER_CONTENT_HPP
#include "flashvm/swf.h"

class FVM_ExecutionWorkScope;
class FVM_BitmapStream;

namespace fvm_avm2
{


/* [GC:] EN: Reset published LoaderInfo values or detach its existing child.
 * Detach delivers removal events when the caller provides work.
 * RU: Сбросить опубликованные значения LoaderInfo или отсоединить его потомка.
 * При наличии work доставить события удаления. */
void clear_load_content(FVM_Object *info);
FVM_Result detach_load_content(FVM_Object *info, FVM_ExecutionWorkScope *work,
                               size_t available = 0, unsigned int depth = 0);


/* [GC:] EN: Attach an independent movie or Bitmap from the borrowed VFS source.
 * An optional image supplies already decoded pixels owned by the active stream.
 * ioError delivery remains the responsibility of the caller of this operation.
 * RU: Присоединить отдельный фильм или Bitmap из заимствованного источника VFS.
 * Необязательный image передаёт готовые пиксели, которыми владеет активный поток.
 * Ответственность за доставку ioError остаётся у вызывающей стороны. */
FVM_Result install_load_content(FVM_Object &job, const FVM_SWFLibrarySource &source, FVM_ExecutionWorkScope &work,
                                const FVM_BitmapStream *image = 0);
}
#endif
