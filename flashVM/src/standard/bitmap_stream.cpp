/* Copyright (c) 2026 bhgv
 * EN: Dispatch private Loader image work to the selected native codec.
 * RU: Передавать закрытое декодирование Loader выбранному нативному кодеку.
 */
#include "bitmap_stream.hpp"
#include "../capi/swf_image_internal.h"
#include "../capi/swf_jpeg_internal.h"


/* EN/RU: See bitmap_stream.hpp. / См. bitmap_stream.hpp. */
FVM_BitmapStream::FVM_BitmapStream() : png_(0), gif_(0), jpeg_(0)
{
}


/* EN/RU: See bitmap_stream.hpp. / См. bitmap_stream.hpp. */
FVM_BitmapStream::~FVM_BitmapStream()
{
    fvm_swf_png_stream_destroy(png_);
    fvm_swf_gif_stream_destroy(gif_);
    fvm_swf_jpeg_stream_destroy(jpeg_);
}


/* EN/RU: See bitmap_stream.hpp. / См. bitmap_stream.hpp. */
FVM_Result FVM_BitmapStream::open(FVM_BitmapImageFormat format, size_t size)
{
    switch (format)
    {
    case FVM_BITMAP_IMAGE_PNG:
        return fvm_swf_png_stream_create(size, &png_);
    case FVM_BITMAP_IMAGE_GIF:
        return fvm_swf_gif_stream_create(size, &gif_);
    case FVM_BITMAP_IMAGE_JPEG:
        return fvm_swf_jpeg_stream_create(size, &jpeg_);
    default:
        return FVM_UNSUPPORTED;
    }
}


/* EN/RU: See bitmap_stream.hpp. / См. bitmap_stream.hpp. */
FVM_Result FVM_BitmapStream::feed(const unsigned char *prefix, size_t ready, size_t budget)
{
    if (png_)
    {
        return fvm_swf_png_stream_feed(png_, prefix, ready, budget);
    }
    if (gif_)
    {
        return fvm_swf_gif_stream_feed(gif_, prefix, ready, budget);
    }
    return fvm_swf_jpeg_stream_feed(jpeg_, prefix, ready, budget);
}


/* EN/RU: See bitmap_stream.hpp. / См. bitmap_stream.hpp. */
bool FVM_BitmapStream::active() const
{
    return png_ || gif_ || jpeg_;
}


/* EN/RU: See bitmap_stream.hpp. / См. bitmap_stream.hpp. */
size_t FVM_BitmapStream::bytes() const
{
    return fvm_swf_png_stream_bytes(png_) + fvm_swf_gif_stream_bytes(gif_) + fvm_swf_jpeg_stream_bytes(jpeg_);
}


/* EN/RU: See bitmap_stream.hpp. / См. bitmap_stream.hpp. */
const unsigned char *FVM_BitmapStream::pixels(unsigned &width, unsigned &height) const
{
    if (png_)
    {
        return fvm_swf_png_stream_pixels(png_, &width, &height);
    }
    if (gif_)
    {
        return fvm_swf_gif_stream_pixels(gif_, &width, &height);
    }
    return fvm_swf_jpeg_stream_pixels(jpeg_, &width, &height);
}


/* EN/RU: See bitmap_stream.hpp. / См. bitmap_stream.hpp. */
bool FVM_BitmapStream::transparent() const
{
    return gif_ || fvm_swf_png_stream_has_alpha(png_);
}
