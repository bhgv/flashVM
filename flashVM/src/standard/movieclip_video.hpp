/* Copyright (c) 2026 bhgv
 * EN: Present authored SWF video on the native display list.
 * RU: Вывод встроенного видео SWF в нативном списке отображения.
 */
#ifndef FVM_MOVIECLIP_VIDEO_HPP
#define FVM_MOVIECLIP_VIDEO_HPP /* Guard clip video state and serialization helpers. */
#include "flashvm/flashvm.h"
#include "../details/vector.hpp"


/* [GC:] EN: Decode the current ratio for a video instance on the owner thread.
 * RU: Декодировать текущий кадр видео в потоке владельца. */
FVM_Result fvm_movieclip_update_video(FVM_Context *context, FVM_Object *clip, FVM_Object *state);


/* [GC:] EN: Drop the cached decoder when changing the authored character.
 * RU: Освободить декодер при смене ресурса экземпляра. */
void fvm_movieclip_reset_video(FVM_Object *clip);


/* [GC:] EN: Identify a decoder cache that graph transfer can reconstruct.
 * RU: Определить восстанавливаемый кэш декодера для переноса графа. */
bool fvm_movieclip_has_video_decoder(const FVM_Object *clip);


/* [GC:] EN: Identify a video symbol, including older graphs that use the static-shape kind.
 * RU: Определить символ видео, включая прежние графы с типом статической фигуры. */
bool fvm_video_symbol(const FVM_Object *symbol);


/* [GC:] EN: Borrow the video instance state and its authored definition.
 * RU: Заимствовать состояние экземпляра и его описание видео. */
bool fvm_movieclip_video_state(FVM_Object *clip, FVM_Object *&state, FVM_Object *&symbol);


/* [GC:] EN: Remove the current picture while preserving the descriptor and decode position.
 * RU: Очистить текущий кадр, сохраняя описание и позицию декодера. */
FVM_Result fvm_movieclip_clear_video(FVM_Context *context, FVM_Object *state, FVM_Object *symbol);


/* [GC:] EN: Apply sampling to both the current surface and subsequent decoded pictures.
 * RU: Задать способ выборки текущего и последующих видеокадров. */
FVM_Result fvm_movieclip_smooth_video(FVM_Context *context, FVM_Object *state, bool smoothing);


/* [GC:] EN: Update the instance's deblocking preference for subsequent decode work.
 * RU: Задать предпочтение устранения блочности для следующих кадров. */
void fvm_movieclip_deblock_video(FVM_Object *clip, FVM_Object *state, unsigned deblocking);

/* [GC:] EN: Publish borrowed RGB video pixels fitted to the authored rectangle.
 * producer is the retained stream or camera that supplied the pixels.
 * RU: Вывести заимствованные пиксели видео в пределах авторского прямоугольника.
 * producer указывает на удерживаемый поток или камеру, передавшую кадр. */
FVM_Result fvm_movieclip_present_video(FVM_Context *context, FVM_Object *state, FVM_Object *symbol,
    unsigned width, unsigned height, const fvm_detail::vector<unsigned char> &rgba, FVM_Object *producer);
#endif
