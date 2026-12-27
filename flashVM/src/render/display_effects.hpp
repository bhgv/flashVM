/* Copyright (c) 2026 bhgv
 * EN: Native effect values copied into a detached display recording.
 * RU: Нативные параметры эффектов для независимой записи сцены.
 */
#ifndef FVM_RENDER_DISPLAY_EFFECTS_HPP
#define FVM_RENDER_DISPLAY_EFFECTS_HPP /* Guard detached filter and blend state. */
#include "flashvm/movie_raster.h"
#include "flashvm/raster.h"
#include "flashvm/path.h"
#include "flashvm/pbj_filter_render.h"
#include "displacement.hpp"
#include "../details/vector.hpp"


/* EN: Filter selectors shared by authored objects and native raster replay.
 * RU: Виды фильтров для авторских объектов и растрового воспроизведения. */
enum FVM_DisplayFilterKind
{
    FVM_FILTER_SHADOW = 0,          /* Colored displaced blur of source coverage. */
    FVM_FILTER_BLUR = 1,            /* Separable blur of premultiplied RGBA. */
    FVM_FILTER_GLOW = 2,            /* Colored centered blur of source coverage. */
    FVM_FILTER_BEVEL = 3,           /* Two-sided directional lighting. */
    FVM_FILTER_GRADIENT_GLOW = 4,   /* Glow shaded by a color ramp. */
    FVM_FILTER_CONVOLUTION = 5,     /* User-supplied image kernel. */
    FVM_FILTER_COLOR_MATRIX = 6,    /* Four affine color equations. */
    FVM_FILTER_GRADIENT_BEVEL = 7,  /* Bevel shaded by a color ramp. */
    FVM_FILTER_DISPLACEMENT = 8,    /* Script-only displacement. Never a SWF filter tag. */
    FVM_FILTER_SHADER = 9           /* EN: Native PBJ effect, no SWF tag. / RU: Нативный PBJ, не тег SWF. */
};


/* EN: Blend selectors on the SWF display list.
 * RU: Режимы композиции объектов SWF. */
enum FVM_DisplayBlend
{
    FVM_BLEND_NORMAL = 1,       /* Porter-Duff source over. */
    FVM_BLEND_LAYER = 2,        /* Isolate children before source over. */
    FVM_BLEND_MULTIPLY = 3,     /* Multiply source and destination color. */
    FVM_BLEND_SCREEN = 4,       /* Multiply the complements and invert the result. */
    FVM_BLEND_LIGHTEN = 5,      /* Choose the brighter component. */
    FVM_BLEND_DARKEN = 6,       /* Choose the darker component. */
    FVM_BLEND_DIFFERENCE = 7,   /* Absolute component difference. */
    FVM_BLEND_ADD = 8,          /* Saturating addition. */
    FVM_BLEND_SUBTRACT = 9,     /* Saturating subtraction from destination. */
    FVM_BLEND_INVERT = 10,      /* Invert the destination under source coverage. */
    FVM_BLEND_ALPHA = 11,       /* Multiply an enclosing layer by source alpha. */
    FVM_BLEND_ERASE = 12,       /* Remove destination coverage using source alpha. */
    FVM_BLEND_OVERLAY = 13,     /* Multiply or screen based on destination. */
    FVM_BLEND_HARDLIGHT = 14    /* Multiply or screen based on source. */
};

#define FVM_FILTER_MATRIX_VALUES 20U      /* Four color rows of five coefficients. */
#define FVM_FILTER_GRADIENT_STOPS 15U     /* Maximum stops retained by the SWF gradient renderer. */
#define FVM_FILTER_MAX_BLUR 255.0         /* Maximum processed filter diameter per axis. */
#define FVM_FILTER_MAX_KERNEL_AXIS 15U    /* Maximum accepted convolution width or height. */
#define FVM_FILTER_MAX_COUNT 32U          /* Maximum ordered filters recorded per display object. */
#define FVM_FILTER_MAX_LIST_BYTES 32768U  /* Bound copied filter data in the display graph. */


/* EN: Store a straight RGBA stop at an authored byte position.
 * RU: Цвет RGBA в заданной позиции градиента. */
struct FVM_FilterStop
{
    unsigned ratio;        /* Position from zero to 255. */
    FVM_RasterColor color;  /* Straight RGBA color. */
};


/* EN: Own packed immutable cells for an additional PBJ texture.
 * RU: Владеть неизменяемыми упакованными ячейками дополнительной текстуры PBJ. */
struct FVM_DisplayShaderTexture
{
    unsigned int index;              /* EN: Wire index. / RU: Индекс формата. */
    size_t width;                    /* EN: Columns. / RU: Столбцы. */
    size_t height;                   /* EN: Rows. / RU: Строки. */
    unsigned int channels;           /* EN: Cells per pixel. / RU: Ячейки пикселя. */
    fvm_detail::vector<float> cells; /* EN: Packed owned cells. / RU: Собственные ячейки. */


    /* EN: Begin without a texture. / RU: Начать без текстуры. */
    FVM_DisplayShaderTexture() : index(0), width(0), height(0), channels(0)
    {
    }
};


/* EN: Own all decoded parameters for one replayable filter.
 * RU: Владеть параметрами одного воспроизводимого фильтра. */
struct FVM_DisplayFilter
{
    unsigned kind;                         /* FVM_DisplayFilterKind selector. */
    unsigned passes;                       /* Number of separable blur passes. */
    bool inner;                            /* Limit the effect to source coverage. */
    bool knockout;                         /* Replace covered source with the filtered result. */
    bool composite;                        /* Composite the source with the effect. */
    bool on_top;                           /* Select a full bevel with the lighting in front. */
    bool clamp;                            /* Repeat edge pixels for convolution. */
    bool preserve_alpha;                   /* Copy source alpha in convolution. */
    double blur_x;                         /* Horizontal blur diameter. */
    double blur_y;                         /* Vertical blur diameter. */
    double distance;                       /* Displacement of directional lighting, in pixels. */
    double angle;                          /* Displacement angle in radians. */
    double strength;                       /* Coverage multiplier before saturation. */
    double divisor;                        /* Convolution normalization. */
    double bias;                           /* Convolution bias in byte units. */
    unsigned columns;                     /* Convolution kernel width. */
    unsigned rows;                        /* Convolution kernel height. */
    FVM_RasterColor colors[2];             /* Primary/shadow and highlight colors. */
    fvm_detail::vector<FVM_FilterStop> stops; /* Ordered gradient ramp. */
    fvm_detail::vector<double> matrix;       /* Color or convolution coefficients. */
    FVM_Displacement displacement;         /* Script-only displacement state. */
    FVM_RasterPoint view_scale;             /* Device scale independent of the display object's scale. */
    unsigned int map_width;                 /* Width of detached RGBA map pixels. */
    unsigned int map_height;                /* Height of detached RGBA map pixels. */
    fvm_detail::vector<unsigned char> map_pixels; /* Copied map data safe for raster workers. */
    fvm_detail::vector<unsigned char> shader_code; /* EN: Detached PBJ program. / RU: Независимый PBJ. */
    fvm_detail::vector<double> shader_input; /* EN: Copied exact uniforms. / RU: Копии параметров. */
    FVM_PbjFilterExtensions shader_extensions; /* EN: Signed raster margins. / RU: Знаковые поля. */
    size_t shader_coordinate; /* EN: XY cell or sentinel. / RU: Ячейка XY или маркер. */
    unsigned int shader_source; /* EN: Source texture index. / RU: Индекс текстуры. */
    fvm_detail::vector<FVM_DisplayShaderTexture> shader_textures; /* EN: Additional copied textures. / RU: Дополнительные копии текстур. */


    /* EN: Prepare neutral options before reading the variant.
     * RU: Инициализировать общие поля перед разбором варианта. */
    FVM_DisplayFilter() : kind(0), passes(0), inner(false), knockout(false), composite(true),
        on_top(false), clamp(false), preserve_alpha(false), blur_x(0), blur_y(0), distance(0), angle(0),
        strength(1), divisor(1), bias(0), columns(0), rows(0), view_scale(), map_width(0), map_height(0), shader_extensions(),
        shader_coordinate(FVM_PBJ_GRID_NO_COORDINATE), shader_source(0)
    {
        const FVM_RasterColor transparent = {0, 0, 0, 0};
        colors[0] = transparent;
        colors[1] = transparent;
        view_scale.x = view_scale.y = 1;
    }
};


/* EN: Borrow the optional sample poll only during synchronous replay. Record
 * its first failure so an optional cache or tile retry cannot hide cancellation.
 * RU: Заимствовать необязательный опрос отсчётов только во время синхронного
 * воспроизведения. Запомнить первый отказ, чтобы повтор кэша/плитки не скрыл отмену. */
struct FVM_RasterShaderPoll
{
    FVM_PbjGridPoll callback; /* EN: Borrowed host callback. / RU: Заимствованный callback хоста. */
    void *opaque;             /* EN: Borrowed host data. / RU: Заимствованные данные хоста. */
    FVM_Result status;        /* EN: First non-OK result. / RU: Первый отказ. */
    FVM_PbjPreparePoll prepare_callback; /* EN: Optional preparation. / RU: Необязательная подготовка. */
    FVM_MovieRasterShaderSamplePoll sample_work; /* EN: Work-aware sample. / RU: Отсчёт с учётом команд. */
    size_t operations;        /* EN: Current plan operation count. / RU: Число команд текущего плана. */

    FVM_RasterShaderPoll(FVM_PbjGridPoll poll, void *data) :
        callback(poll), opaque(data), status(FVM_OK), prepare_callback(0), sample_work(0), operations(0)
    {
    }

    /* EN: Adapt the common C grid callback, never resume after failure.
     * RU: Адаптировать callback общей C-сетки; не продолжать после отказа. */
    static FVM_Result sample(void *opaque, size_t completed, size_t total);


    /* EN: Record the first preparation refusal with the same sticky contract.
     * RU: Запомнить первый отказ подготовки по тому же контракту. */
    static FVM_Result prepare(void *opaque, FVM_PbjPrepareStage stage, size_t completed, size_t total);
};


/* EN: Apply an ordered list to the isolated, straight RGBA layer using the shared scratch budget.
 * RU: Применить фильтры по порядку к отдельному слою RGBA с общим лимитом памяти. */
FVM_Result fvm_display_filters(FVM_RasterSurface &layer, const fvm_detail::vector<FVM_DisplayFilter> &filters,
    size_t available, const FVM_PathBounds *geometry, FVM_RasterShaderPoll *poll = 0);


/* EN: Blend a same-size source into destination, with Layer ancestry for Alpha and Erase.
 * RU: Наложить равновеликий источник на фон с учётом родительского Layer для Alpha и Erase. */
void fvm_display_blend(FVM_RasterSurface &destination, const FVM_RasterSurface &source, unsigned mode, bool in_layer);
#endif
