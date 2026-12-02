/* Copyright (c) 2026 bhgv
 * EN: Decode and retain corresponding endpoints of an authored SWF morph.
 * RU: Декодирование и хранение соответствующих исходных фигур морфинга SWF.
 */
#ifndef FVM_SWF_MORPH_HPP
#define FVM_SWF_MORPH_HPP /* Guard morph dictionary declarations. */
#include "shape.hpp"
#include "reader.hpp"

#define FVM_SWF_TAG_DEFINE_MORPH 46U  /* DefineMorphShape, introduced in SWF 3. */
#define FVM_SWF_TAG_DEFINE_MORPH2 84U /* DefineMorphShape2, introduced in SWF 8. */


/* EN: Keep both endpoints with identical paint and command order.
 * RU: Хранить обе фигуры с одинаковым порядком стилей и команд. */
struct FVM_SWFMorph
{
    FVM_SWFShape start; /* Geometry and styles at ratio zero. */
    FVM_SWFShape end;   /* Geometry and styles at ratio 65535. */
};

typedef fvm_detail::vector<FVM_SWFMorph> FVM_SWFMorphs;


/* EN: Pair one style between the two endpoint shapes.
 * RU: Сопоставить стиль между двумя исходными фигурами. */
struct FVM_SWFMorphPaint
{
    FVM_SWFShapePaint start; /* First fill or stroke style. */
    FVM_SWFShapePaint end;   /* Last fill or stroke style. */
};

typedef fvm_detail::vector<FVM_SWFMorphPaint> FVM_SWFMorphPaints;


/* EN: Decode both shapes using matching edge records. / RU: Прочитать обе фигуры по соответствующим рёбрам. */
FVM_Result fvm_swf_read_morph(const unsigned char *data, size_t size, bool extended, FVM_SWFMorph &out);


/* EN: Read paired fill and stroke styles before the start edge stream.
 * RU: Прочитать парные заливки и штрихи перед потоком начальных рёбер. */
FVM_Result fvm_swf_read_morph_styles(FVM_SWFReader &reader, bool extended,
    FVM_SWFMorphPaints &fills, FVM_SWFMorphPaints &lines);
#endif
