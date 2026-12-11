/* Copyright (c) 2026 bhgv
 * EN: Accumulate antialiased circular sweeps over a frozen pane during one stroke.
 * RU: Накапливать сглаженные следы круглой кисти поверх сохранённой панели.
 */


/* EN: Size of a lazily allocated coverage block in pixels.
 * RU: Сторона блока покрытия в пикселях. */
enum { ink_block = 32 };


/* EN: Store original RGBA only for pixels touched in this block.
 * RU: Хранить исходный RGBA только для затронутых пикселей блока. */
struct InkBlock
{
    unsigned short coverage[ink_block * ink_block]; /* Union of the 16 subpixel samples. */
    unsigned char original[ink_block * ink_block * 4]; /* Base color saved at first coverage. */


    /* EN: Initialize untouched pixels. / RU: Отметить пиксели как нетронутые. */
    InkBlock()
    {
        std::memset(coverage, 0, sizeof(coverage));
    }
};


/* EN: Keep the paint below this stroke and its union of subpixel samples.
 * RU: Хранить изображение под мазком и объединение подпиксельных отсчётов. */
struct FVM_MovieInk
{
    std::vector<InkBlock *> blocks;           /* Sparse blocks with original bytes and coverage. */
    unsigned columns;                        /* Block count per tile row. */
    unsigned long stroke;                    /* Publication that started the stroke. */
    int x;                                   /* Frozen tile position on the surface. */
    int y;                                   /* Frozen tile position on the surface. */


    /* EN: Release the owner-private blocks at the end of the contact.
     * RU: Освободить личные блоки владельца по завершении контакта. */
    ~FVM_MovieInk()
    {
        for (size_t i = 0; i < blocks.size(); ++i)
        {
            delete blocks[i];
        }
    }
};

namespace
{


/* EN: Test the 4-by-4 sample grid against the finite round sweep at pixel x,y.
 * RU: Проверить сетку 4 на 4 в пикселе x,y на попадание в след круглой кисти. */
unsigned sweep_samples(const FVM_StrokeSegment &segment, int x, int y, double radius2, double inverse,
    double inside2, double outside2)
{
    const double dx = segment.x1 - segment.x0;
    const double dy = segment.y1 - segment.y0;
    unsigned bits = 0;
    const double px_center = x + 0.5 - segment.x0;
    const double py_center = y + 0.5 - segment.y0;
    const double center_along = std::min(1.0, std::max(0.0, (px_center * dx + py_center * dy) * inverse));
    const double center_x = px_center - center_along * dx;
    const double center_y = py_center - center_along * dy;
    const double center2 = center_x * center_x + center_y * center_y;
    if (center2 > outside2)
    {
        return 0;
    }
    if (center2 <= inside2)
    {
        return 0xffff;
    }
    for (unsigned row = 0; row < 4; ++row)
    {
        const double py = y + (2 * row + 1) * 0.125 - segment.y0;
        for (unsigned column = 0; column < 4; ++column)
        {
            const double px = x + (2 * column + 1) * 0.125 - segment.x0;
            const double along = std::min(1.0, std::max(0.0, (px * dx + py * dy) * inverse));
            const double sx = px - along * dx;
            const double sy = py - along * dy;
            if (sx * sx + sy * sy <= radius2)
            {
                bits |= 1U << (row * 4 + column);
            }
        }
    }
    return bits;
}


/* EN: Composite a changed sample mask against its original pixel, using
 * straight RGBA. A retraced edge keeps the same alpha.
 * RU: Наложить маску отсчётов на исходный пиксель с прямым RGBA.
 * Повторный проход по той же границе сохраняет альфу. */
void stroke_pixel(unsigned char *dst, const unsigned char *base, unsigned bits, unsigned long rgb)
{
    unsigned covered = 0;
    for (; bits; bits &= bits - 1)
    {
        ++covered;
    }
    const unsigned source_alpha = (covered * 255 + 8) / 16;
    const unsigned under = base[3] * (255 - source_alpha);
    const unsigned source = source_alpha * 255;
    const unsigned total = source + under;
    for (unsigned channel = 0; channel < 3; ++channel)
    {
        const unsigned color = (rgb >> (16 - 8 * channel)) & 255;
        dst[channel] = (unsigned char)((color * source + base[channel] * under + total / 2) / total);
    }
    dst[3] = (unsigned char)((total + 127) / 255);
}


/* EN: Write only new coverage inside the visible rectangle of this segment.
 * RU: Записать только добавленное покрытие в видимой области отрезка. */
void stamp_segment(FVM_MovieInk &ink, PaneTile &tile, const FVM_StrokeSegment &segment,
    double radius, unsigned long rgb, const int rect[4])
{
    const int left = std::max(rect[0], (int)std::floor(std::min(segment.x0, segment.x1) - radius));
    const int top = std::max(rect[1], (int)std::floor(std::min(segment.y0, segment.y1) - radius));
    const int right = std::min(rect[2], (int)std::ceil(std::max(segment.x0, segment.x1) + radius));
    const int bottom = std::min(rect[3], (int)std::ceil(std::max(segment.y0, segment.y1) + radius));
    const double dx = segment.x1 - segment.x0;
    const double dy = segment.y1 - segment.y0;
    const double length2 = dx * dx + dy * dy;
    const double inverse = length2 > 0 ? 1.0 / length2 : 0;
    const double radius2 = radius * radius;
    const double margin = 0.531; /* Upper bound of center-to-sample distance. */
    const double inside2 = radius >= margin ? (radius - margin) * (radius - margin) : -1;
    const double outside2 = (radius + margin) * (radius + margin);
    for (int y = top; y < bottom; ++y)
    {
        for (int x = left; x < right; ++x)
        {
            const unsigned tx = (unsigned)(x - ink.x);
            const unsigned ty = (unsigned)(y - ink.y);
            InkBlock &block = *ink.blocks[(ty / ink_block) * ink.columns + tx / ink_block];
            const unsigned at = (ty % ink_block) * ink_block + tx % ink_block;
            const unsigned prior = block.coverage[at];
            if (prior != 0xffff)
            {
                const unsigned joined = prior | sweep_samples(segment, x, y, radius2, inverse, inside2, outside2);
                if (joined != prior)
                {
                    unsigned char *pixel = tile.plane.surface.pixels + ty * tile.plane.surface.stride + tx * 4;
                    unsigned char *original = block.original + at * 4;
                    if (!prior)
                    {
                        std::memcpy(original, pixel, 4);
                    }
                    block.coverage[at] = (unsigned short)joined;
                    stroke_pixel(pixel, original, joined, rgb);
                }
            }
        }
    }
}


/* EN: Reserve the visible blocks before changing any tile pixels.
 * RU: Выделить видимые блоки до изменения пикселей плитки. */
void prepare_blocks(FVM_MovieInk &ink, const int rect[4])
{
    const unsigned left = (unsigned)(rect[0] - ink.x) / ink_block;
    const unsigned top = (unsigned)(rect[1] - ink.y) / ink_block;
    const unsigned right = (unsigned)(rect[2] - 1 - ink.x) / ink_block;
    const unsigned bottom = (unsigned)(rect[3] - 1 - ink.y) / ink_block;
    for (unsigned y = top; y <= bottom; ++y)
    {
        for (unsigned x = left; x <= right; ++x)
        {
            InkBlock *&block = ink.blocks[y * ink.columns + x];
            if (!block)
            {
                block = new InkBlock;
            }
        }
    }
}
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" int fvm_movie_raster_ink(FVM_MovieRaster *job, const FVM_DesktopDamage *pane, FVM_MovieInk **state,
    unsigned long stroke, unsigned long rgb, double radius, const FVM_StrokeSegment *segments, unsigned count,
    FVM_RasterSurface *surface, const int rect[4])
{
    if (!job || !job->desktop || pane->index >= job->panes.size() ||
        job->width != surface->width || job->height != surface->height ||
        rect[0] < 0 || rect[1] < 0 || rect[0] >= rect[2] || rect[1] >= rect[3] ||
        (unsigned)rect[2] > surface->width || (unsigned)rect[3] > surface->height)
    {
        return 0;
    }
    PaneTile &tile = *job->panes[pane->index];
    if (tile.hidden || rect[0] < tile.mark.x || rect[1] < tile.mark.y ||
        rect[2] > tile.mark.x + (int)tile.mark.w || rect[3] > tile.mark.y + (int)tile.mark.h)
    {
        return 0;
    }
    try
    {
        if (!*state)
        {
            *state = new FVM_MovieInk;
            (*state)->stroke = stroke;
            (*state)->x = tile.mark.x;
            (*state)->y = tile.mark.y;
            (*state)->columns = (tile.mark.w + ink_block - 1) / ink_block;
            (*state)->blocks.resize((size_t)(*state)->columns * ((tile.mark.h + ink_block - 1) / ink_block), 0);
        }
        else if ((*state)->stroke != stroke || tile.stroke != stroke ||
            (*state)->x != tile.mark.x || (*state)->y != tile.mark.y)
        {
            return 0;
        }
        prepare_blocks(**state, rect);
        tile.plane.make_writable();
    }
    catch (const std::bad_alloc &)
    {
        return 0;
    }
    for (unsigned i = 0; i < count; ++i)
    {
        stamp_segment(**state, tile, segments[i], radius, rgb, rect);
    }
    job->preview_tile = 0;
    tile.stroke = stroke;
    patch_desktop_overlay(*job, rect, surface);
    return 1;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" void fvm_movie_raster_ink_destroy(FVM_MovieInk *ink)
{
    delete ink;
}
