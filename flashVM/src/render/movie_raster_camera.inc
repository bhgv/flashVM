/* Copyright (c) 2026 bhgv
 * EN: Reuse the previous table image and paint only newly exposed strips.
 * RU: Переиспользовать растровый стол, дорисовывая открывшиеся полосы.
 */

namespace
{
const size_t camera_bytes_per_pixel = 4; /* Packed RGBA camera surfaces. */
const size_t camera_max_bytes = 96U * 1024U * 1024U; /* One table buffer and three fixed layers. */
const double camera_shift_limit = 65536.0; /* Maximum change from the recording in device pixels. */

/* EN: Identify the moving range and the separately painted fixed outline.
 * RU: Найти подвижный диапазон и отдельно рисуемую рамку на неподвижном слое. */
bool camera_marks(const FVM_MovieRaster &base, const RasterMark **table, const RasterMark **indicator)
{
    *table = *indicator = 0;
    for (size_t i = 0; i < base.marks.size(); ++i)
    {
        const RasterMark &mark = base.marks[i];
        if (mark.key == FVM_DESKTOP_RASTER_WINDOWS)
        {
            if (*table)
            {
                return false;
            }
            *table = &mark;
        }
        else if (mark.key == FVM_DESKTOP_RASTER_INDICATOR)
        {
            if (*indicator)
            {
                return false;
            }
            *indicator = &mark;
        }
    }
    return *table && *indicator && (*table)->end <= (*indicator)->first;
}


/* EN: Draw the given range into a plane at the supplied integer device offset.
 * RU: Нарисовать диапазон в слое с указанным целочисленным сдвигом. */
FVM_Result camera_paint(const FVM_MovieRaster &base, size_t first, size_t end,
    FVM_RasterSurface *plane, int x, int y)
{
    for (size_t i = first; i < end; ++i)
    {
        FVM_Result result = draw(*base.paints[i], plane, x, y);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
}


/* EN: Index nonempty fixed-layer tiles once, so empty desktop areas cost no blend per frame.
 * RU: Один раз найти непустые блоки неподвижных слоёв, чтобы не смешивать пустые области. */
struct CameraTile
{
    FVM_RasterSurface pixels;
    unsigned x, y;
};

static void camera_tiles(const FVM_RasterSurface &plane, std::vector<CameraTile> &tiles)
{
    const unsigned size = 64;
    for (unsigned y = 0; y < plane.height; y += size)
    {
        for (unsigned x = 0; x < plane.width; x += size)
        {
            CameraTile tile = {{plane.pixels + y * plane.stride + x * camera_bytes_per_pixel,
                (std::min)(size, plane.width - x), (std::min)(size, plane.height - y), plane.stride}, x, y};
            bool visible = false;
            for (unsigned row = 0; row < tile.pixels.height && !visible; ++row)
            {
                const unsigned char *alpha = tile.pixels.pixels + row * plane.stride + 3;
                for (unsigned col = 0; col < tile.pixels.width; ++col)
                {
                    if (alpha[col * camera_bytes_per_pixel])
                    {
                        visible = true;
                        break;
                    }
                }
            }
            if (visible)
            {
                tiles.push_back(tile);
            }
        }
    }
}

static void camera_over(FVM_RasterSurface *target, const std::vector<CameraTile> &tiles)
{
    for (size_t i = 0; i < tiles.size(); ++i)
    {
        const CameraTile &tile = tiles[i];
        fvm_raster_over(target, &tile.pixels, tile.x, tile.y);
    }
}


/* EN: The worker owns the cache. Its detached base outlives the copied pixels.
 * RU: Кэш принадлежит рабочему потоку. Независимая запись живёт дольше пикселей. */
struct FVM_MovieCamera
{
    const FVM_MovieRaster *base; /* Borrowed immutable desktop. */
    const RasterMark *table;    /* Moving painter range within base. */
    RasterPlane stage;          /* Fixed backdrop under the table. */
    RasterPlane rail;           /* Fixed layers below the viewport outline. */
    RasterPlane cover;          /* Fixed layers above the viewport outline. */
    std::vector<CameraTile> rail_tiles, cover_tiles; /* Visible parts of the fixed planes. */
    RasterPlane table_pixels;   /* Reusable table output shifted in place. */
    FVM_RasterColor fill;       /* Strip fill, opaque when the backdrop is uniform. */
    bool flat;                  /* The stage is already baked into the table output. */
    int dx;                     /* Current horizontal offset relative to the recording. */
    int dy;                     /* Current vertical offset relative to the recording. */
    bool valid;                 /* The previous plane contains table pixels. */
    bool bounded_empty;         /* Previous frame had only fixed layers and a bounded indicator. */
    int empty_region[4];        /* Previous indicator coverage in device pixels. */
};


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" int fvm_movie_camera_usable(const FVM_MovieRaster *base)
{
    const RasterMark *table, *indicator;
    if (!base || base->preview_tile || !camera_marks(*base, &table, &indicator) ||
        (size_t)base->width * base->height > camera_max_bytes / (camera_bytes_per_pixel * 4))
    {
        return 0;
    }
    for (size_t i = table->first; i < base->paints.size(); ++i)
    {
        const PaintGroup *group = base->paints[i]->group;
        if (group && group->blend != FVM_BLEND_NORMAL && group->blend != FVM_BLEND_LAYER)
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Build fixed planes around the outline, preserving the original drawing order.
 * RU: Собрать неподвижные слои вокруг рамки, сохраняя порядок рисования. */
static FVM_Result make_camera(const FVM_MovieRaster &base, FVM_MovieCamera **out)
{
    const RasterMark *table, *indicator;
    if (!camera_marks(base, &table, &indicator))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_MovieCamera *camera = new (std::nothrow) FVM_MovieCamera;
    if (!camera)
    {
        return FVM_OUT_OF_MEMORY;
    }
    camera->base = &base;
    camera->table = table;
    const FVM_RasterColor transparent = {0, 0, 0, 0};
    camera->fill = transparent;
    camera->flat = false;
    camera->valid = false;
    camera->bounded_empty = false;
    camera->dx = camera->dy = 0;
    FVM_Result status = FVM_OK;
    try
    {
        if (base.desktop)
        {
            camera->stage.retain(base.desktop->stage);
        }
        else
        {
            camera->stage.allocate(base.width, base.height);
            clear(&camera->stage.surface, base.background);
            status = camera_paint(base, 0, table->first, &camera->stage.surface, 0, 0);
        }
        if (status == FVM_OK)
        {
            camera->rail.allocate(base.width, base.height);
            status = camera_paint(base, table->end, indicator->first, &camera->rail.surface, 0, 0);
        }
        if (status == FVM_OK && indicator->end < base.paints.size())
        {
            camera->cover.allocate(base.width, base.height);
            status = camera_paint(base, indicator->end, base.paints.size(), &camera->cover.surface, 0, 0);
        }
        if (status == FVM_OK)
        {
            camera_tiles(camera->rail.surface, camera->rail_tiles);
            camera_tiles(camera->cover.surface, camera->cover_tiles);
            camera->table_pixels.allocate(base.width, base.height);
            const FVM_RasterSurface &stage = camera->stage.surface;
            const size_t row_bytes = (size_t)stage.width * camera_bytes_per_pixel;
            bool flat = base.desktop && stage.pixels[3] == 255;
            for (size_t x = camera_bytes_per_pixel; flat && x < row_bytes; x += camera_bytes_per_pixel)
            {
                flat = std::memcmp(stage.pixels, stage.pixels + x, camera_bytes_per_pixel) == 0;
            }
            for (unsigned y = 1; flat && y < stage.height; ++y)
            {
                flat = std::memcmp(stage.pixels, stage.pixels + y * stage.stride, row_bytes) == 0;
            }
            if (flat)
            {
                const FVM_RasterColor opaque = {stage.pixels[0], stage.pixels[1], stage.pixels[2], 255};
                camera->fill = opaque;
                camera->flat = true;
            }
        }
    }
    catch (const std::bad_alloc &)
    {
        status = FVM_OUT_OF_MEMORY;
    }
    if (status != FVM_OK)
    {
        delete camera;
        return status;
    }
    *out = camera;
    return FVM_OK;
}


/* EN: Paint one exposed rectangle with a device origin adjusted to that strip.
 * RU: Нарисовать открытый прямоугольник со смещением к началу полосы. */
static FVM_Result camera_strip(const FVM_MovieCamera &camera, FVM_RasterSurface &target,
    int l, int t, int r, int b, int dx, int dy)
{
    if (l >= r || t >= b)
    {
        return FVM_OK;
    }
    FVM_RasterSurface strip = {target.pixels + t * target.stride + l * camera_bytes_per_pixel,
        (unsigned)(r - l), (unsigned)(b - t), target.stride};
    clear(&strip, camera.fill);
    const FVM_MovieRaster &base = *camera.base;
    if (base.desktop)
    {
        for (size_t i = 0; i < base.panes.size(); ++i)
        {
            const PaneTile &tile = *base.panes[i];
            if (!tile.hidden)
            {
                fvm_raster_over(&strip, &tile.plane.surface, tile.mark.x + dx - l, tile.mark.y + dy - t);
            }
        }
        return FVM_OK;
    }
    return camera_paint(base, camera.table->first, camera.table->end, &strip, dx - l, dy - t);
}


/* EN: Test whether a translated pane tile overlaps the viewport. Only tiled
 * recordings describe every paint in the moving layer.
 * RU: Проверить пересечение сдвинутой плитки с областью просмотра. Только
 * полная плиточная запись описывает все команды подвижного слоя. */
static bool camera_has_panes(const FVM_MovieCamera &camera, int dx, int dy)
{
    const FVM_MovieRaster &base = *camera.base;
    if (!base.desktop)
    {
        return true;
    }
    for (size_t i = 0; i < base.panes.size(); ++i)
    {
        const PaneTile &tile = *base.panes[i];
        const int x = tile.mark.x + dx;
        const int y = tile.mark.y + dy;
        if (!tile.hidden && x < (int)base.width && y < (int)base.height &&
            x + (int)tile.plane.surface.width > 0 && y + (int)tile.plane.surface.height > 0)
        {
            return true;
        }
    }
    return false;
}


/* EN: Translate the overlapping rectangle, then fill up to four disjoint exposed strips.
 * RU: Скопировать область перекрытия со сдвигом и дорисовать до четырёх открытых полос. */
static FVM_Result shift_camera(FVM_MovieCamera &camera, int dx, int dy)
{
    FVM_RasterSurface &target = camera.table_pixels.surface;
    const int width = (int)target.width, height = (int)target.height;
    const int x = dx - camera.dx, y = dy - camera.dy;
    const int l = (std::max)(0, x), t = (std::max)(0, y);
    const int r = (std::min)(width, width + x), b = (std::min)(height, height + y);
    FVM_Result status;
    if (camera.valid && l < r && t < b)
    {
        // EN: Copy from the trailing edge so the source rows survive an overlapping move.
        // RU: Начинать с заднего края, чтобы сохранить исходные строки при перекрытии.
        const int rows = b - t;
        const int first = y > 0 ? b - 1 : t;
        const int step = y > 0 ? -1 : 1;
        for (int i = 0, row = first; i < rows; ++i, row += step)
        {
            std::memmove(target.pixels + row * target.stride + l * camera_bytes_per_pixel,
                target.pixels + (row - y) * target.stride + (l - x) * camera_bytes_per_pixel,
                (r - l) * camera_bytes_per_pixel);
        }
        status = camera_strip(camera, target, 0, 0, width, t, dx, dy);
        if (status == FVM_OK)
        {
            status = camera_strip(camera, target, 0, b, width, height, dx, dy);
        }
        if (status == FVM_OK)
        {
            status = camera_strip(camera, target, 0, t, l, b, dx, dy);
        }
        if (status == FVM_OK)
        {
            status = camera_strip(camera, target, r, t, width, b, dx, dy);
        }
    }
    else
    {
        status = camera_strip(camera, target, 0, 0, width, height, dx, dy);
    }
    if (status == FVM_OK)
    {
        camera.dx = dx;
        camera.dy = dy;
        camera.valid = true;
    }
    else
    {
        camera.valid = false;
    }
    return status;
}


/* EN: Bound the simple minimap indicator, or keep the full-frame path for effects.
 * RU: Ограничить простой контур миникарты. Для эффектов сохранить полный кадр. */
static bool camera_indicator_bounds(const FVM_MovieRaster &indicator, int rect[4])
{
    for (size_t i = 0; i < indicator.paints.size(); ++i)
    {
        if (indicator.paints[i]->kind != Solid)
        {
            return false;
        }
    }
    const FVM_PathBounds box = measure_paints(indicator).coverage;
    const double edges[] = {std::floor(box.x_min) - 2, std::floor(box.y_min) - 2,
        std::ceil(box.x_max) + 2, std::ceil(box.y_max) + 2};
    for (unsigned i = 0; i < 4; ++i)
    {
        const double limit = i % 2 ? indicator.height : indicator.width;
        rect[i] = (int)(std::max)(0.0, (std::min)(limit, edges[i]));
    }
    return true;
}


/* EN: Restore only the old and new outline area from the fixed layers and replay the new outline.
 * RU: Восстановить из неподвижных слоёв только область старой и новой рамки и нарисовать новую. */
static FVM_Result camera_draw_indicator(const FVM_MovieCamera &camera, const FVM_MovieRaster &indicator,
    FVM_RasterSurface &target, const int recent[4], int damage[4])
{
    const int x = damage[0] = (std::min)(camera.empty_region[0], recent[0]);
    const int y = damage[1] = (std::min)(camera.empty_region[1], recent[1]);
    damage[2] = (std::max)(camera.empty_region[2], recent[2]);
    damage[3] = (std::max)(camera.empty_region[3], recent[3]);
    const unsigned w = (unsigned)(damage[2] - x);
    const unsigned h = (unsigned)(damage[3] - y);
    if (!w || !h)
    {
        return FVM_OK;
    }
    FVM_RasterSurface tile = {target.pixels + y * target.stride + x * camera_bytes_per_pixel, w, h, target.stride};
    const FVM_RasterSurface &stage = camera.stage.surface;
    for (unsigned row = 0; row < h; ++row)
    {
        std::memcpy(tile.pixels + row * tile.stride, stage.pixels + (row + y) * stage.stride +
            x * camera_bytes_per_pixel, w * camera_bytes_per_pixel);
    }
    fvm_raster_over(&tile, &camera.rail.surface, -x, -y);
    const FVM_Result result = replay(&indicator, &tile, -x, -y, 0);
    if (result == FVM_OK && camera.cover.surface.pixels)
    {
        fvm_raster_over(&tile, &camera.cover.surface, -x, -y);
    }
    return result;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_camera_draw(FVM_MovieCamera **cache, const FVM_MovieRaster *base,
    const FVM_MovieRaster *indicator, double x, double y, FVM_RasterSurface *target, int damage[4])
{
    if (damage)
    {
        damage[0] = -1;
    }
    if (!cache || !base || !indicator || !target || !target->pixels || target->width != base->width ||
        target->height != base->height || indicator->width != base->width || indicator->height != base->height ||
        target->stride < (size_t)target->width * camera_bytes_per_pixel)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!*cache)
    {
        if (!fvm_movie_camera_usable(base))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result status = make_camera(*base, cache);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    FVM_MovieCamera &camera = **cache;
    const double dx = std::floor(x) - std::floor(camera.table->left);
    const double dy = std::floor(y) - std::floor(camera.table->top);
    if (camera.base != base || !(std::fabs(dx) <= camera_shift_limit && std::fabs(dy) <= camera_shift_limit))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        const bool has_panes = camera_has_panes(camera, (int)dx, (int)dy);
        int indicator_region[4];
        const bool bounded_empty = !has_panes && camera_indicator_bounds(*indicator, indicator_region);
        if (bounded_empty && camera.bounded_empty && damage)
        {
            const FVM_Result status = camera_draw_indicator(camera, *indicator, *target, indicator_region, damage);
            std::memcpy(camera.empty_region, indicator_region, sizeof(indicator_region));
            camera.bounded_empty = status == FVM_OK;
            return status;
        }
        camera.bounded_empty = false;
        if (!has_panes)
        {
            // The stationary stage supplies the entire exposed area.
            // Неподвижный фон уже содержит всю открытую область.
            camera.valid = false;
        }
        else if (!camera.valid || dx != camera.dx || dy != camera.dy)
        {
            const FVM_Result status = shift_camera(camera, (int)dx, (int)dy);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        if (has_panes && camera.flat)
        {
            copy_desktop_base(camera.table_pixels.surface, target);
        }
        else
        {
            copy_desktop_base(camera.stage.surface, target);
            if (has_panes)
            {
                fvm_raster_over(target, &camera.table_pixels.surface, 0, 0);
            }
        }
        camera_over(target, camera.rail_tiles);
        const FVM_Result status = replay(indicator, target, 0, 0, 0);
        if (status == FVM_OK)
        {
            camera_over(target, camera.cover_tiles);
            if (bounded_empty)
            {
                std::memcpy(camera.empty_region, indicator_region, sizeof(indicator_region));
                camera.bounded_empty = true;
            }
        }
        return status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" void fvm_movie_camera_destroy(FVM_MovieCamera *camera)
{
    delete camera;
}
