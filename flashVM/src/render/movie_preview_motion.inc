/* Copyright (c) 2026 bhgv
 * EN: Interpolate detached MovieClip tiles between authored presentation poses.
 * RU: Интерполировать независимые плитки MovieClip между позами таймлайна.
 */
namespace
{


/* EN: Remember one composed tile in painter order. Duplicate identities can
 * replace a tile within the same render and invalidate the entire transition.
 * RU: Сохранить плитку в порядке рисования. Повторный идентификатор может
 * заменить плитку в том же кадре, поэтому такая композиция отклоняется. */
void remember_pose(FVM_PreviewLayers &cache, const Layer &layer, const FVM_Affine &world)
{
    if (!cache.complete || cache.count == layer_limit)
    {
        cache.complete = false;
        return;
    }
    for (unsigned index = 0; index < cache.count; ++index)
    {
        if (cache.current[index].id == layer.id)
        {
            cache.complete = false;
            return;
        }
    }
    const PreviewPose pose = {layer.id, layer.generation, world, &layer};
    cache.current[cache.count++] = pose;
}


/* EN: Compare published entries with the same paint order and unchanged artwork.
 * RU: Сопоставить слои по порядку и точному ключу неизменившегося рисунка. */
bool matches(const PreviewPose &left, const PreviewPose &right)
{
    return left.id == right.id && left.generation == right.generation &&
        (left.world.xx * left.world.yy - left.world.xy * left.world.yx < 0) ==
        (right.world.xx * right.world.yy - right.world.xy * right.world.yx < 0);
}


/* EN: Compare affine samples, ignoring the last bits of repeated trigonometry.
 * RU: Сравнить аффинные отсчёты без шума младших разрядов тригонометрии. */
bool stays(const FVM_Affine &left, const FVM_Affine &right)
{
    return near(left.xx, right.xx) && near(left.xy, right.xy) && near(left.yx, right.yx) &&
        near(left.yy, right.yy) && near(left.x0, right.x0) && near(left.y0, right.y0);
}


/* EN: Take the shortest rotation while blending translation, stretch and
 * shear. Eligible bases have the same reflection and nonzero column lengths.
 * RU: Пройти кратчайший поворот, смешивая перенос, масштаб и скос. У допустимых
 * базисов одинаковое отражение и ненулевая длина столбцов. */
FVM_Affine interpolate(const FVM_Affine &from, const FVM_Affine &to, double t)
{
    if (t <= 0 || stays(from, to))
    {
        return from;
    }
    if (t >= 1)
    {
        return to;
    }
    const double u = 1 - t;
    const double a = std::atan2(from.yx, from.xx), b = std::atan2(to.yx, to.xx);
    const double angle = a + t * std::atan2(std::sin(b - a), std::cos(b - a));
    const double x = u * std::sqrt(from.xx * from.xx + from.yx * from.yx) +
        t * std::sqrt(to.xx * to.xx + to.yx * to.yx);
    const double shear = u * (std::cos(a) * from.xy + std::sin(a) * from.yy) +
        t * (std::cos(b) * to.xy + std::sin(b) * to.yy);
    const double y = u * (-std::sin(a) * from.xy + std::cos(a) * from.yy) +
        t * (-std::sin(b) * to.xy + std::cos(b) * to.yy);
    const double cosine = std::cos(angle), sine = std::sin(angle);
    const FVM_Affine sample = {x * cosine, x * sine, shear * cosine - y * sine,
        shear * sine + y * cosine, u * from.x0 + t * to.x0, u * from.y0 + t * to.y0};
    return sample;
}
}


/* EN/RU: See movie_preview_layers.hpp. / См. movie_preview_layers.hpp. */
void fvm_preview_layers_discard(FVM_PreviewLayers *cache)
{
    if (cache)
    {
        cache->complete = cache->sealed = cache->moving = false;
    }
}


/* EN/RU: See movie_preview_layers.hpp. / См. movie_preview_layers.hpp. */
bool fvm_preview_layers_finish(FVM_PreviewLayers *cache, FVM_RasterColor background)
{
    if (!cache || !cache->complete)
    {
        return false;
    }
    const FVM_RasterColor prior = cache->background;
    cache->background = background;
    cache->sealed = true;
    if (cache->prior_count != cache->count || prior.r != background.r || prior.g != background.g ||
        prior.b != background.b || prior.a != background.a)
    {
        return false;
    }
    bool moving = false;
    for (unsigned index = 0; index < cache->count; ++index)
    {
        if (!matches(cache->previous[index], cache->current[index]))
        {
            return false;
        }
        moving = moving || !stays(cache->previous[index].world, cache->current[index].world);
    }
    return cache->moving = moving;
}


/* EN/RU: See movie_preview_layers.hpp. / См. movie_preview_layers.hpp. */
FVM_Result fvm_preview_layers_sample(const FVM_PreviewLayers &cache, FVM_RasterSurface &target, double fraction)
{
    if (!cache.moving)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_RasterColor fill = cache.background;
    for (unsigned row = 0; row < target.height; ++row)
    {
        unsigned char *pixel = target.pixels + row * target.stride;
        for (unsigned col = 0; col < target.width; ++col, pixel += 4)
        {
            pixel[0] = fill.r;
            pixel[1] = fill.g;
            pixel[2] = fill.b;
            pixel[3] = fill.a;
        }
    }
    for (unsigned index = 0; index < cache.count; ++index)
    {
        const PreviewPose &next = cache.current[index];
        const FVM_Affine pose = interpolate(cache.previous[index].world, next.world, fraction);
        const FVM_Result result = compose(*next.tile, pose, target);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
