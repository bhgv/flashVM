/* Copyright (c) 2027 bhgv
 * EN: Pack bounded preview pixels directly in top-down order when admitted;
 * otherwise reorder rows in small bulk copies. Fill only missing pixels.
 * RU: При поддержке читать ограниченные пиксели сразу сверху вниз, иначе
 * переставить строки небольшими блочными копиями. Заполнять только пропуски.
 */
#include "preview_readback.hpp"
#include <cstring>

namespace
{
#define FVM_PREVIEW_RGBA_BYTES 4U /* Straight RGBA8 pixel / Пиксель RGBA8. */
#define FVM_PREVIEW_FLIP_BLOCK 512U /* Stack scratch bytes / Байты стека перестановки. */


/* EN: Fill count caller-owned RGBA pixels. Opaque black is a repeated
 * four-byte pattern; bulk copies double the initialized prefix.
 * RU: Заполнить count пикселей RGBA вызывающего. Непрозрачный чёрный —
 * повтор четырёх байтов; блочные копии удваивают готовый префикс. */
void black(unsigned char *pixels, size_t count, bool transparent)
{
    if (!count)
    {
        return;
    }
    const size_t bytes = count*FVM_PREVIEW_RGBA_BYTES;
    if (transparent)
    {
        std::memset(pixels, 0, bytes);
        return;
    }
    const unsigned char color[FVM_PREVIEW_RGBA_BYTES] = {0,0,0,255};
    std::memcpy(pixels, color, sizeof(color));
    size_t filled = sizeof(color);
    while (filled < bytes)
    {
        const size_t next = bytes-filled < filled ? bytes-filled : filled;
        std::memcpy(pixels+filled, pixels, next);
        filled += next;
    }
}


/* EN: Initialize only the complement of the trusted rectangle r in the
 * checked width*height caller buffer; the covered pixels come from GL.
 * RU: Заполнить только дополнение проверенного прямоугольника r в буфере
 * width*height вызывающего; пиксели внутри поступят из GL. */
void complement(unsigned int width, unsigned int height, const FvmPreviewRect &r,
    bool transparent, unsigned char *pixels)
{
    const size_t stride = static_cast<size_t>(width)*FVM_PREVIEW_RGBA_BYTES;
    black(pixels, static_cast<size_t>(r.top)*width, transparent);
    for (unsigned int y = r.top; y < r.bottom; ++y)
    {
        unsigned char *row = pixels+y*stride;
        black(row, r.left, transparent);
        black(row+r.right*FVM_PREVIEW_RGBA_BYTES, width-r.right, transparent);
    }
    black(pixels+r.bottom*stride, static_cast<size_t>(height-r.bottom)*width, transparent);
}


/* EN: Exchange disjoint top and bottom row spans of bytes without a
 * row-sized allocation; scratch is local, with no alignment requirement.
 * RU: Поменять местами непересекающиеся отрезки строк top и bottom
 * длиной bytes без выделения строки; локальный буфер без выравнивания. */
void swap_rows(unsigned char *top, unsigned char *bottom, size_t bytes)
{
    unsigned char block[FVM_PREVIEW_FLIP_BLOCK];
    for (size_t offset = 0; offset < bytes;)
    {
        const size_t count = bytes-offset < sizeof(block) ? bytes-offset : sizeof(block);
        std::memcpy(block, top+offset, count);
        std::memcpy(top+offset, bottom+offset, count);
        std::memcpy(bottom+offset, block, count);
        offset += count;
    }
}
}


/* EN/RU: Contract/Договор — preview_readback.hpp. */
void fvm_gles_preview_background(unsigned int width, unsigned int height, bool transparent,
    unsigned char *pixels)
{
    black(pixels, static_cast<size_t>(width)*height, transparent);
}


/* EN/RU: Contract/Договор — preview_readback.hpp. */
bool fvm_gles_preview_readback(const FvmGl *gl, unsigned int width, unsigned int height,
    bool transparent, const FvmPreviewRect &region, unsigned char *pixels, size_t &cpu_flip_rows)
{
    if (gl->glGetError() != GL_NO_ERROR)
    {
        return false;
    }
    const unsigned int columns = region.right-region.left;
    const unsigned int rows = region.bottom-region.top;
    const size_t stride = static_cast<size_t>(width)*FVM_PREVIEW_RGBA_BYTES;
    complement(width, height, region, transparent, pixels);
    unsigned char *start = pixels+region.top*stride+region.left*FVM_PREVIEW_RGBA_BYTES;
    gl->glPixelStorei(GL_PACK_ALIGNMENT, 1);
    gl->glPixelStorei(GL_PACK_ROW_LENGTH, width);
    if (gl->glGetError() != GL_NO_ERROR)
    {
        gl->glPixelStorei(GL_PACK_ROW_LENGTH, 0);
        return false;
    }
    GLenum reverse = gl->reverse_pack;
    if (reverse)
    {
        gl->glPixelStorei(reverse, GL_TRUE);
        if (gl->glGetError() != GL_NO_ERROR)
        {
            /* The extension is optional; a refused enable uses normal rows.
             * Расширение необязательно; при отказе обычные строки. */
            reverse = 0;
        }
    }
    gl->glReadPixels(region.left, height-region.bottom, columns, rows, GL_RGBA,
        GL_UNSIGNED_BYTE, start);
    if (reverse)
    {
        gl->glPixelStorei(reverse, GL_FALSE);
    }
    gl->glPixelStorei(GL_PACK_ROW_LENGTH, 0);
    if (gl->glGetError() != GL_NO_ERROR)
    {
        return false;
    }
    cpu_flip_rows = 0;
    if (!reverse)
    {
        const size_t bytes = static_cast<size_t>(columns)*FVM_PREVIEW_RGBA_BYTES;
        for (unsigned int y = 0; y < rows/2U; ++y)
        {
            swap_rows(start+y*stride, start+(rows-1U-y)*stride, bytes);
            ++cpu_flip_rows;
        }
    }
    return true;
}
