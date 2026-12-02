/* Copyright (c) 2026 bhgv
 * EN: Present authored SWF video on the native display list.
 * RU: Вывод встроенного видео SWF в нативном списке отображения.
 */
#ifndef FVM_MOVIECLIP_VIDEO_HPP
#define FVM_MOVIECLIP_VIDEO_HPP /* Guard clip video state and serialization helpers. */
#include "flashvm/flashvm.h"


/* [GC:] EN: Decode the current ratio for a video instance on the owner thread.
 * RU: Декодировать текущий кадр видео в потоке владельца. */
FVM_Result fvm_movieclip_update_video(FVM_Context *context, FVM_Object *clip, FVM_Object *state);


/* [GC:] EN: Drop the cached decoder when changing the authored character.
 * RU: Освободить декодер при смене ресурса экземпляра. */
void fvm_movieclip_reset_video(FVM_Object *clip);


/* [GC:] EN: Identify a decoder cache that graph transfer can reconstruct.
 * RU: Определить восстанавливаемый кэш декодера для переноса графа. */
bool fvm_movieclip_has_video_decoder(const FVM_Object *clip);
#endif
