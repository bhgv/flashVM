/* Copyright (c) 2026 bhgv
 * EN: Own one progressive native image decoder until publication or cancellation.
 * RU: Владеть одним потоковым декодером до публикации либо отмены.
 */
#ifndef FVM_BITMAP_STREAM_HPP
#define FVM_BITMAP_STREAM_HPP
#include "bitmap_decode.hpp"

struct FVM_SWFPngStream;  /* Private C PNG decoder state. */
struct FVM_SWFGifStream;  /* Private C GIF decoder state. */
struct FVM_SWFJpegStream; /* Private C JPEG decoder state. */


/* EN: Private image state borrowed only within a Loader turn.
 * RU: Закрытое состояние изображения, заимствуемое в пределах такта Loader. */
class FVM_BitmapStream
{
    FVM_SWFPngStream *png_;   /* Owned PNG state, when selected. */
    FVM_SWFGifStream *gif_;   /* Owned GIF state, when selected. */
    FVM_SWFJpegStream *jpeg_; /* Owned JPEG state, when selected. */

    /* EN/RU: Keep unique decoder ownership. / Сохранить единственного владельца декодера. */
    FVM_BitmapStream(const FVM_BitmapStream &);


    /* EN/RU: Keep the decoder's owner fixed. / Сохранить владельца декодера. */
    FVM_BitmapStream &operator=(const FVM_BitmapStream &);

  public:

    /* EN: Prepare empty image state. RU: Подготовить пустое состояние. */
    FVM_BitmapStream();

    /* EN: Release private decoder and pixels. RU: Освободить декодер и закрытые пиксели. */
    ~FVM_BitmapStream();

    /* EN: Initialize format for size encoded bytes once. Fail without exposing pixels.
     * RU: Один раз открыть format для size входных байтов. При ошибке не выдавать пиксели. */
    FVM_Result open(FVM_BitmapImageFormat format, size_t size);

    /* EN: Advance an opened decoder through ready bytes of prefix within budget.
     * RU: Продвинуть открытый декодер по ready байтам prefix в пределах budget. */
    FVM_Result feed(const unsigned char *prefix, size_t ready, size_t budget);

    /* EN: Check whether an image was opened. RU: Проверить, открыт ли декодер. */
    bool active() const;

    /* EN: Return charged RGBA bytes. RU: Вернуть объём учтённого RGBA. */
    size_t bytes() const;

    /* EN: Borrow validated RGBA and dimensions until this decoder is destroyed.
     * RU: Заимствовать проверенные RGBA и размеры до освобождения декодера. */
    const unsigned char *pixels(unsigned &width, unsigned &height) const;


    /* EN: Return the transparency mode of a completed image for Loader publication.
     * RU: Вернуть режим прозрачности готового изображения для публикации в Loader. */
    bool transparent() const;
};
#endif
