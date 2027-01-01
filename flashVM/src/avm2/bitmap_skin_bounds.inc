/* Copyright (c) 2027 bhgv
 * EN: Admit GPU deformation from conservative rest bounds, without evaluating individual vertices.
 * RU: Допуск деформации GPU по консервативным исходным границам без обхода отдельных точек позы.
 */
namespace
{


/* EN: Index small groups of consecutive faces once per upload. An unused point
 * has no group to prove its radius, so that mesh keeps the exact CPU check.
 * RU: Сгруппировать грани один раз при загрузке. Если есть точки вне граней,
 * оставить точную проверку радиуса на CPU. */
void skin_batches(FvmBitmapSkin &skin, size_t referenced)
{
    if (!skin.bones || referenced != skin.points.size())
    {
        return;
    }
    for (size_t first = 0; first < skin.faces.size(); first += FVM_SKIN_BATCH)
    {
        FvmSkinBatch batch = {};
        const size_t end = std::min(first+FVM_SKIN_BATCH,skin.faces.size());
        for (size_t i = first; i < end; ++i)
        {
            for (unsigned int j = 0; j < 3; ++j)
            {
                const FvmSkinPoint &p = skin.points[skin.faces[i].indices[j]];
                for (unsigned int a = 0; a < 3; ++a)
                {
                    if (!(std::fabs(p.rest[a]) <= FVM_SKIN_GL_LIMIT))
                    {
                        skin.batches.clear();
                        return;
                    }
                    if (!batch.mask)
                    {
                        batch.box.low[a] = batch.box.high[a] = p.rest[a];
                    }
                    batch.box.low[a] = std::min(batch.box.low[a],p.rest[a]);
                    batch.box.high[a] = std::max(batch.box.high[a],p.rest[a]);
                }
                for (size_t k = 0; k < p.length; k += 2)
                {
                    batch.mask |= static_cast<uint64_t>(1) << static_cast<unsigned int>(p.links[k]);
                }
            }
        }
        skin.batches.push_back(batch);
    }
}


/* EN: Enclose the affine image of rest under one bone in out. Initialize on first.
 * RU: Добавить образ исходного параллелепипеда rest при одном повороте в out.
 * Первое преобразование задаёт начальные границы. */
void skin_extent(const FvmSkinBox &rest, const double *m, FvmSkinBox &out, bool first)
{
    for (unsigned int axis = 0; axis < 3; ++axis)
    {
        double low = m[12+axis];
        double high = low;
        for (unsigned int k = 0; k < 3; ++k)
        {
            const double a = m[3*axis+k]*(rest.low[k]-m[9+k]);
            const double b = m[3*axis+k]*(rest.high[k]-m[9+k]);
            low += std::min(a,b);
            high += std::max(a,b);
        }
        out.low[axis] = first ? low : std::min(out.low[axis],low);
        out.high[axis] = first ? high : std::max(out.high[axis],high);
    }
}


/* EN: Nonnegative weights keep the blend in the union's convex hull, enlarged for
 * the accepted weight excess and float error. Commit palette and bounds together.
 * RU: Неотрицательные веса оставляют точку в выпуклой оболочке с запасом на
 * округление и допуск суммы весов. Матрицы и границы обновляются вместе. */
bool defer_skin(FvmBitmapSkin &skin, const fvm_detail::vector<SkinTransform> &palette)
{
    if (skin.batches.empty() || !skin.revision)
    {
        return false;
    }
    for (size_t i = 0; i < palette.size(); ++i)
    {
        for (size_t j = 0; j < FVM_SKIN_FIELDS; ++j)
        {
            if (!(std::fabs(palette[i].v[j]) <= FVM_SKIN_GL_LIMIT))
            {
                return false;
            }
        }
    }
    fvm_detail::vector<FvmSkinBox> boxes(skin.batches.size());
    for (size_t i = 0; i < boxes.size(); ++i)
    {
        const FvmSkinBatch &batch = skin.batches[i];
        FvmSkinBox &box = boxes[i];
        bool first = true;
        size_t bone = 0;
        for (uint64_t bits = batch.mask; bits; bits >>= 1, ++bone)
        {
            if (bits & 1U)
            {
                skin_extent(batch.box,palette[bone].v,box,first);
                first = false;
            }
        }
        double squared = 0;
        for (unsigned int a = 0; a < 3; ++a)
        {
            box.low[a] -= FVM_SKIN_BOX_PAD;
            box.high[a] += FVM_SKIN_BOX_PAD;
            squared += std::max(box.low[a]*box.low[a],box.high[a]*box.high[a]);
        }
        if (!(squared <= FVM_PREVIEW_RADIUS*FVM_PREVIEW_RADIUS))
        {
            return false;
        }
    }
    fvm_detail::vector<SkinTransform> copy(palette);
    skin.palette.swap(copy);
    skin.boxes.swap(boxes);
    return true;
}
}
