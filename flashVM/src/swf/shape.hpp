/* FlashVM: owned decoded SWF vector paints, independent of backend pointers. */
#ifndef FVM_SWF_SHAPE_HPP
#define FVM_SWF_SHAPE_HPP /* Include guard for decoded shape resources. */
#include "flashvm/gradient.h"
#include "format_constants.h"
#include "../render/stroke_constants.h"
#include "../details/vector.hpp"
#include "../details/hash_table.hpp"
#include "../details/string.hpp"


/* One SWF gradient control point retaining its original byte ratio and straight RGBA. */
struct FVM_SWFGradientStop
{
    unsigned int ratio;    /* Ordered position from zero to 255. */
    FVM_RasterColor color; /* Red/green/blue/alpha bytes copied from the SWF record. */


    /* Initialize an opaque black control point at the start of the ramp. */
    FVM_SWFGradientStop() : ratio(0)
    {
        color.r = color.g = color.b = 0;
        color.a = 255;
    }
};


/* One decoded fill or legacy stroke with owned style and quadratic contour geometry. */
struct FVM_SWFShapePaint
{
    unsigned long rgb;                             /* Packed red/green/blue color. */
    double alpha;                                  /* Opacity percentage for the common MovieClip renderer. */
    double width;                                  /* Pixel stroke width; zero selects a fill. */
    unsigned int gradient_type;                    /* Zero for solid; linear, radial or focal fill discriminator. */
    unsigned int gradient_spread;                  /* Pad, reflect or repeat; legacy shapes always use pad. */
    unsigned int gradient_interpolation;           /* RGB or linearRGB; legacy shapes always use RGB. */
    double gradient_focal;                         /* Signed interior focal position, zero for non-focal gradients. */
    FVM_Affine gradient_matrix;                    /* Maps SWF gradient coordinates in pixels to shape-local pixels. */
    fvm_detail::vector<FVM_SWFGradientStop> stops; /* Owned sorted control points for a gradient fill. */
    unsigned int bitmap_type;                      /* Zero or bitmap fill style 0x40..0x43. */
    unsigned int bitmap_id;                        /* Referenced bitmap character ID, zero for non-bitmap paints. */
    FVM_Affine bitmap_matrix;                      /* Maps source pixel coordinates to shape-local pixels. */
    unsigned stroke_cap;                           /* LINESTYLE2 first cap; zero retains legacy round. */
    unsigned stroke_end_cap;                       /* LINESTYLE2 last cap; zero retains legacy round. */
    unsigned stroke_join;                          /* LINESTYLE2 round, bevel or miter join selector. */
    unsigned stroke_scale;                        /* LINESTYLE2 flags suppressing width scale components. */
    double stroke_miter_limit;                     /* Decoded 8.8 limit for a miter join. */
    bool no_close;                                /* LINESTYLE2 keeps coincident endpoints capped rather than joined. */
    bool stroke_hint;                             /* LINESTYLE2 aligns stroke anchors to physical pixels. */
    bool stroke;                                  /* Distinguishes a zero-width hairline from a fill. */
    fvm_detail::vector<FVM_PathCommand> commands; /* Owned vector commands in pixel coordinates. */


    /* Initialize a fully opaque solid fill with no geometry. */
    FVM_SWFShapePaint()
        : rgb(0), alpha(100), width(0), gradient_type(0), gradient_spread(0), gradient_interpolation(0),
          gradient_focal(0), bitmap_type(0), bitmap_id(0), stroke_cap(FVM_SWF_LINESTYLE_ROUND),
          stroke_end_cap(FVM_SWF_LINESTYLE_ROUND), stroke_join(FVM_SWF_LINESTYLE_ROUND),
          stroke_scale(FVM_STROKE_SCALE_NORMAL),
          stroke_miter_limit(FVM_STROKE_MITER_DEFAULT_LIMIT),
          no_close(false), stroke_hint(false), stroke(false)
    {
        bitmap_matrix.xx = bitmap_matrix.yy = 1;
        bitmap_matrix.xy = bitmap_matrix.yx = bitmap_matrix.x0 = bitmap_matrix.y0 = 0;
        gradient_matrix.xx = gradient_matrix.yy = 1;
        gradient_matrix.xy = gradient_matrix.yx = gradient_matrix.x0 = gradient_matrix.y0 = 0;
    }
};


/* EN: Retain the source coordinates and optional layout extents of one drawn character.
 * RU: Сохранить исходные координаты и необязательные границы одного символа. */
struct FVM_SWFStaticGlyph
{
    unsigned int font;      /* Source font id, resolved through the shape's family table. */
    unsigned int index;     /* Index in the original authored text record. */
    unsigned long color;    /* Packed ARGB of the source record. */
    double x;               /* Pen position before the text matrix. */
    double y;               /* Baseline before the text matrix. */
    double height;          /* Authored text height in pixels. */
    double advance;         /* Signed pen movement in pixels. */
    bool has_bounds;        /* Font provided layout extents for this glyph. */
    double top;             /* Top relative to the baseline in pixels. */
    double bottom;          /* Bottom relative to the baseline in pixels. */
};


/* One immutable decoded character before its managed graph representation is constructed. */
struct FVM_SWFShape
{
    unsigned int id;                              /* Nonzero dictionary character identifier. */
    FVM_PathBounds bounds;                        /* Declared SWF bounds in pixels, retained for inspection. */
    fvm_detail::vector<FVM_SWFShapePaint> paints; /* Ordered fills followed by ordered strokes. */
    fvm_detail::vector<unsigned short> text; /* UTF-16 for authored text, with optional line breaks. */
    fvm_detail::vector<FVM_SWFStaticGlyph> text_glyphs; /* Glyphs in character order without breaks. */
    fvm_detail::map<unsigned int, fvm_detail::string> text_fonts; /* Face names shared by all authored runs. */
    FVM_Affine text_matrix; /* Transform between authored text space and shape space. */
    bool static_text; /* The shape came from DefineText or DefineText2. */
    bool nonzero_winding; /* Shape4 fills use the sum of directed crossings. */


    /* Start an unidentified resource with empty bounds. */
    FVM_SWFShape() : id(0), text_matrix(), static_text(false), nonzero_winding(false)
    {
        bounds.x_min = bounds.y_min = bounds.x_max = bounds.y_max = 0;
    }
};


/* Decode DefineShape/2/3 and bounded DefineShape4 styles and edge records with bounded allocations and coordinates. */
FVM_Result fvm_swf_read_shape(const unsigned char *, size_t, unsigned int tag, unsigned int version, FVM_SWFShape &);


/* EN: Read a font's unstyled SHAPE into one owned fill in twips divided by 20.
 * The caller bounds bytes and catches allocation failure.
 * RU: Прочитать SHAPE шрифта в одну заливку с координатами в твипах,
 * делённых на 20. Вызывающий ограничивает вход и обрабатывает ошибки памяти. */
FVM_Result fvm_swf_read_glyph(const unsigned char *bytes, size_t size,
    fvm_detail::vector<FVM_PathCommand> &out);
#endif
