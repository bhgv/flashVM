/* Copyright (c) 2026 bhgv
 * EN: Decode ScreenVideo version 1 blocks with the bundled zlib.
 * RU: Декодирование блоков ScreenVideo первой версии через встроенный zlib.
 */
#include "swf_backends.hpp" /* Use the common private codec interface. */
#include <new> /* Use nonthrowing allocation for native handles. */
#include <zlib.h> /* Use the bundled zlib decoder for ScreenVideo tiles. */

#define FVM_SCREEN_HEADER_BYTES 4U  /* Two big-endian size descriptors. */
#define FVM_SCREEN_EXTENT_MASK 0x0fffU /* Low twelve bits of an image size descriptor. */
#define FVM_SCREEN_BLOCK_SHIFT 12U  /* High nibble of an image size descriptor. */
#define FVM_SCREEN_BLOCK_UNIT 16U   /* One unit of block extent. */
#define FVM_SCREEN_BLOCK_LENGTH_BYTES 2U /* Big-endian compressed block length. */


/* EN: Retain the last fully decoded picture for interframe blocks.
 * RU: Хранить последний полный кадр для межкадровых блоков. */
struct FVM_ScreenVideo /* Define the per-instance decoder handle. */
{ /* Begin the layout of the owned decoder state. */
    unsigned width;  /* Declared picture width in pixels. */
    unsigned height; /* Declared picture height in pixels. */
    fvm_detail::vector<unsigned char> pixels; /* Latest straight RGBA image, top row first. */

    /* EN: Prepare an empty history with the declared bounds.
     * RU: Подготовить пустую историю с заданными размерами. */
    FVM_ScreenVideo(unsigned w, unsigned h) : width(w), height(h) /* Capture the declared dimensions with an empty reference. */
    { /* Begin the native operation. */
    } /* End the native operation. */
}; /* End the layout of the owned decoder state. */

namespace /* Keep the parsing helpers local to this translation unit. */
{ /* Begin the local decoder helpers. */

/* EN: Read a byte-aligned unsigned big-endian descriptor.
 * RU: Прочитать выровненное беззнаковое поле со старшим байтом первым. */
unsigned word(const unsigned char *bytes) /* Accept a validated two-byte field. */
{ /* Begin the native operation. */
    return (static_cast<unsigned>(bytes[0]) << 8) | bytes[1]; /* Place the high byte before the low byte. */
} /* End the native operation. */


/* EN: Expand one bounded block and copy its bottom-up BGR into top-down RGBA.
 * RU: Распаковать один блок и преобразовать BGR снизу вверх в RGBA сверху вниз. */
FVM_Result block(const unsigned char *source, size_t bytes, unsigned int width, unsigned int height, /* Borrow one exact compressed tile from the packet. */
    unsigned int pitch, unsigned char *bottom_row, fvm_detail::vector<unsigned char> &scratch) /* Pass the destination row stride, bottom address and reusable buffer. */
{ /* Begin the native operation. */
    const unsigned long expected = static_cast<unsigned long>(width) * height * 3U; /* Allow exactly three source color bytes per tile pixel. */
    scratch.resize(expected); /* Reserve space for this tile's uncompressed bytes. */
    unsigned long input = static_cast<unsigned long>(bytes), output = expected; /* Pass independent input and output lengths to zlib. */
    const int result = uncompress2(scratch.begin(), &output, source, &input); /* Inflate one complete zlib stream into the scratch buffer. */
    if (result != Z_OK || output != expected || input != bytes) /* Require exact compressed and expanded lengths. */
    { /* Begin the conditional operation. */
        return result == Z_MEM_ERROR ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT; /* Distinguish inflater allocation failure from invalid tile data. */
    } /* End the conditional operation. */
    for (unsigned int y = 0; y < height; ++y) /* Copy each scan line of the tile. */
    { /* Begin the bounded iteration. */
        const unsigned char *sample = scratch.begin() + static_cast<size_t>(y) * width * 3U; /* Start at the next BGR scan line. */
        unsigned char *pixel = bottom_row - static_cast<size_t>(y) * pitch; /* Walk upward through the top-down destination. */
        for (unsigned int x = 0; x < width; ++x, sample += 3, pixel += 4) /* Advance the three-byte input and four-byte output by one pixel. */
        { /* Begin the bounded iteration. */
            pixel[0] = sample[2]; /* Store red from BGR's third byte. */
            pixel[1] = sample[1]; /* Keep green in the middle color channel. */
            pixel[2] = sample[0]; /* Store blue from BGR's first byte. */
            pixel[3] = 255; /* Mark the lossless RGB tile fully opaque. */
        } /* End the bounded iteration. */
    } /* End the bounded iteration. */
    return FVM_OK; /* Return success for this native operation. */
} /* End the native operation. */
} /* End the local decoder helpers. */


/* EN/RU: See swf_backends.hpp. / См. swf_backends.hpp. */
FVM_Result fvm_screen_video_create(unsigned width, unsigned height, FVM_ScreenVideo **out) /* Implement the backend contract documented above. */
{ /* Begin the native operation. */
    *out = new (std::nothrow) FVM_ScreenVideo(width, height); /* Allocate the small ScreenVideo history owner. */
    return *out ? FVM_OK : FVM_OUT_OF_MEMORY; /* Report allocation failure without publishing a decoder. */
} /* End the native operation. */


/* EN/RU: See swf_backends.hpp. / См. swf_backends.hpp. */
void fvm_screen_video_destroy(FVM_ScreenVideo *decoder) /* Implement the backend contract documented above. */
{ /* Begin the native operation. */
    delete decoder; /* Release the owned decoder state. */
} /* End the native operation. */


/* EN/RU: See swf_backends.hpp. / См. swf_backends.hpp. */
FVM_Result fvm_screen_video_push(FVM_ScreenVideo *decoder, const unsigned char *packet, size_t size, bool &decoded) /* Implement the backend contract documented above. */
{ /* Begin the native operation. */
    if (size < FVM_SCREEN_HEADER_BYTES) /* Reject the packet before reading either size field. */
    { /* Begin the conditional operation. */
        return FVM_INVALID_ARGUMENT; /* Reject the invalid parameter or packet. */
    } /* End the conditional operation. */
    const unsigned int packed_width = word(packet), packed_height = word(packet + 2); /* Read both width and height descriptors in wire order. */
    const unsigned int width = packed_width & FVM_SCREEN_EXTENT_MASK, height = packed_height & FVM_SCREEN_EXTENT_MASK; /* Extract the low twelve bits as declared image dimensions. */
    if (width != decoder->width || height != decoder->height) /* Verify the packet dimensions against the instance's visible extent. */
    { /* Begin the conditional operation. */
        return FVM_INVALID_ARGUMENT; /* Reject the invalid parameter or packet. */
    } /* End the conditional operation. */
    const unsigned int tile_width = ((packed_width >> FVM_SCREEN_BLOCK_SHIFT) + 1U) * FVM_SCREEN_BLOCK_UNIT; /* Expand the horizontal block-unit selector. */
    const unsigned int tile_height = ((packed_height >> FVM_SCREEN_BLOCK_SHIFT) + 1U) * FVM_SCREEN_BLOCK_UNIT; /* Expand the vertical block-unit selector. */
    const unsigned int pitch = width * 4U; /* Calculate the row stride of the straight RGBA raster. */
    const bool reference = !decoder->pixels.empty(); /* Track whether an earlier complete image can supply skipped tiles. */
    fvm_detail::vector<unsigned char> pixels = decoder->pixels; /* Keep a private candidate frame until every tile validates. */
    pixels.resize(static_cast<size_t>(pitch) * height); /* Allocate the first image or retain the copied interframe pixels. */
    fvm_detail::vector<unsigned char> scratch; /* Reuse one decompression buffer across the packet's tiles. */
    size_t at = FVM_SCREEN_HEADER_BYTES; /* Start after the two packed size fields. */
    for (unsigned int y = 0; y < height; y += tile_height) /* Walk block rows from bottom to top. */
    { /* Begin the bounded iteration. */
        const unsigned int rows = height - y < tile_height ? height - y : tile_height; /* Shorten the top edge block when the image ends mid-tile. */
        for (unsigned int x = 0; x < width; x += tile_width) /* Walk the blocks from left to right within this row. */
        { /* Begin the bounded iteration. */
            if (size - at < FVM_SCREEN_BLOCK_LENGTH_BYTES) /* Check any remaining bytes before reading the tile length. */
            { /* Begin the conditional operation. */
                return FVM_INVALID_ARGUMENT; /* Reject the invalid parameter or packet. */
            } /* End the conditional operation. */
            const unsigned int length = word(packet + at); /* Read the tile's exact compressed byte count. */
            at += FVM_SCREEN_BLOCK_LENGTH_BYTES; /* Advance past the size of this block. */
            if (length > size - at || (!length && !reference)) /* Reject a truncated tile or one lacking its interframe reference. */
            { /* Begin the conditional operation. */
                return FVM_INVALID_ARGUMENT; /* Reject the invalid parameter or packet. */
            } /* End the conditional operation. */
            if (!length) /* Recognize an unchanged interframe block. */
            { /* Begin the conditional operation. */
                continue; /* Preserve the copied pixels for an unchanged block. */
            } /* End the conditional operation. */
            const unsigned int cols = width - x < tile_width ? width - x : tile_width; /* Shorten the block on the right edge if needed. */
            unsigned char *bottom_row = pixels.begin() + static_cast<size_t>(height - 1U - y) * pitch + x * 4U; /* Locate the tile's first row in the top-down candidate frame. */
            const FVM_Result result = block(packet + at, length, cols, rows, pitch, bottom_row, scratch); /* Decode this tile without changing the prior history. */
            if (result != FVM_OK) /* Check the native operation before continuing. */
            { /* Begin the conditional operation. */
                return result; /* Forward the native status to the caller. */
            } /* End the conditional operation. */
            at += length; /* Consume the exact compressed tile payload. */
        } /* End the bounded iteration. */
    } /* End the bounded iteration. */
    if (at != size) /* Require the last tile to consume the end of the packet. */
    { /* Begin the conditional operation. */
        return FVM_INVALID_ARGUMENT; /* Reject the invalid parameter or packet. */
    } /* End the conditional operation. */
    decoder->pixels.swap(pixels); /* Publish the validated image as the new reference. */
    decoded = true; /* Tell the timeline a fresh picture is ready. */
    return FVM_OK; /* Return success for this native operation. */
} /* End the native operation. */


/* EN/RU: See swf_backends.hpp. / См. swf_backends.hpp. */
FVM_Result fvm_screen_video_pixels(FVM_ScreenVideo *decoder, fvm_detail::vector<unsigned char> &out) /* Implement the backend contract documented above. */
{ /* Begin the native operation. */
    out = decoder->pixels; /* Copy the owned image into the caller's staging buffer. */
    return FVM_OK; /* Return success for this native operation. */
} /* End the native operation. */
