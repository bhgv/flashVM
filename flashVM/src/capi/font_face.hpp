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


/* EN: Own independent font bytes, FreeType library/face and shaping handle.
 * RU: Владеет независимыми байтами, библиотекой/шрифтом FreeType и шейпером. */
struct FVM_Font
{
    fvm_detail::vector<unsigned char> bytes; /* Owned source / Собственные байты. */
    FT_Library library; /* Owned library / Библиотека. */
    FT_Face face;       /* Owned face / Шрифт. */
    hb_font_t *shaper;  /* Owned shaper / Шейпер. */


    /* EN: Start with empty handles so partial initialization is safe to release.
     * RU: Начать с пустых дескрипторов для безопасной очистки при ошибке. */
    FVM_Font() : library(0), face(0), shaper(0)
    {
    }


    /* EN: Release dependent HarfBuzz handle before FreeType face and library.
     * RU: Освободить зависимый HarfBuzz до шрифта и библиотеки FreeType. */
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
