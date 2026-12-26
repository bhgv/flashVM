/* Copyright (c) 2026 bhgv
 * EN: Private owned FreeType face and HarfBuzz handle shared by native font modules.
 * RU: Закрытый шрифт FreeType и дескриптор HarfBuzz, общие для нативных модулей.
 */
#ifndef FVM_FONT_FACE_HPP
#define FVM_FONT_FACE_HPP
#ifdef FVM_HAS_FONTS
#include "../details/vector.hpp"
#include <ft2build.h>
#include FT_FREETYPE_H
#include "hb.h"
#include "hb-ft.h"


/* Define FVM_Font struct and its representation. */
struct FVM_Font
{
    fvm_detail::vector<unsigned char> bytes;
    FT_Library library;
    FT_Face face;
    hb_font_t *shaper;


    /* Initialize Font and its owned state. */
    FVM_Font() : library(0), face(0), shaper(0)
    {
    }


    /* Release the resources owned by this FVM_Font instance. */
    ~FVM_Font()
    {
        if (shaper)
        {
            hb_font_destroy(shaper);
        }
        if (face)
        {
            FT_Done_Face(face);
        }
        if (library)
        {
            FT_Done_FreeType(library);
        }
    }
};
#endif
#endif
