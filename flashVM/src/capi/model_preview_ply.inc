/* Copyright (c) 2027 bhgv
 * [GC:] EN: Indexed PLY preview. Reuse ModelIO's bounded planar triangulator.
 * RU: Индексированный просмотр PLY через ограниченную триангуляцию ModelIO.
 */
#ifdef FVM_MODEL_PREVIEW_MODELIO
namespace
{
struct PlyOwner
{
    modelio_ply_mesh *mesh;             /* Owned PLY arrays / Массивы PLY. */
    modelio_obj_triangle *triangles;    /* Owned ear indices / Индексы треугольников. */


    /* [GC:] EN/RU: Begin without allocations. / Начать без памяти. */
    PlyOwner() : mesh(0), triangles(0)
    {
    }


    /* [GC:] EN/RU: Release on all exits. / Освободить при любом выходе. */
    ~PlyOwner()
    {
        modelio_obj_triangles_free(triangles);
        modelio_ply_free(mesh);
    }

  private:
    PlyOwner(const PlyOwner &);
    PlyOwner &operator=(const PlyOwner &);
};


/* EN: Account for each retained PLY array before allocating scratch.
 * RU: Вычесть все массивы PLY из бюджета до выделения рабочих буферов. */
bool ply_storage(const modelio_ply_mesh &m, size_t &budget)
{
    return take(budget,1,sizeof(m)) && take(budget,m.vertex_count,sizeof(*m.vertices)) &&
        take(budget,m.face_count,sizeof(*m.faces)) && take(budget,m.edge_count,sizeof(*m.edges)) &&
        take(budget,m.index_count,sizeof(*m.indices)) &&
        (!m.corner_uv || take(budget,m.index_count,2*sizeof(*m.corner_uv)));
}


/* [GC:] EN: Borrow PLY indices in source order. The temporary view and
 * triangulator scratch die before the display arrays are allocated.
 * RU: Передать индексы PLY в исходном порядке. Временное представление и
 * буферы триангуляции освобождаются до выделения массивов отрисовки. */
FVM_Result ply_triangles(PlyOwner &owner, size_t count, size_t budget)
{
    const modelio_ply_mesh &m = *owner.mesh;
    if (!take(budget,m.vertex_count,sizeof(modelio_obj_position)) ||
        !take(budget,m.index_count,sizeof(modelio_obj_corner)) ||
        !take(budget,m.face_count,sizeof(modelio_obj_face)) || !budget)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<modelio_obj_position> positions(m.vertex_count);
    fvm_detail::vector<modelio_obj_corner> corners(m.index_count);
    fvm_detail::vector<modelio_obj_face> faces(m.face_count);
    for (size_t i = 0; i < m.vertex_count; ++i)
    {
        const float *v = m.vertices[i].position;
        std::copy(v,v+3,positions[i].xyzw);
        positions[i].components = 3;
    }
    for (size_t i = 0; i < m.index_count; ++i)
    {
        corners[i].position = m.indices[i];
        corners[i].texcoord = corners[i].normal = MODELIO_OBJ_NO_INDEX;
    }
    for (size_t i = 0; i < m.face_count; ++i)
    {
        faces[i].first_corner = m.faces[i].first_index;
        faces[i].corner_count = m.faces[i].index_count;
    }
    modelio_obj_mesh view = modelio_obj_mesh();
    view.positions = positions.begin();
    view.position_count = m.vertex_count;
    view.corners = corners.begin();
    view.corner_count = m.index_count;
    view.faces = faces.begin();
    view.face_count = m.face_count;
    size_t actual = 0;
    const modelio_obj_status status = modelio_obj_triangulate(&view,budget,4194304U,
        &owner.triangles,&actual);
    if (status == MODELIO_OBJ_LIMIT || status == MODELIO_OBJ_MEMORY)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (status == MODELIO_OBJ_UNSUPPORTED)
    {
        return FVM_UNSUPPORTED;
    }
    return status == MODELIO_OBJ_OK && actual == count ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Keep opaque vertex attributes unless explicitly overridden by a
 * face. A zero normal leaves the computed geometric normal in place.
 * RU: Сохранить непрозрачные атрибуты вершин, если их не переопределила
 * грань. Нулевая нормаль оставляет вычисленную геометрическую нормаль. */
bool ply_attributes(const modelio_ply_mesh &m, size_t face, const size_t *ids, FvmPreviewVertex *out)
{
    for (size_t i = 0; i < 3; ++i)
    {
        const modelio_ply_vertex &vertex = m.vertices[ids[i]];
        if (m.attributes & (MODELIO_PLY_FACE_RGB | MODELIO_PLY_RGB))
        {
            const unsigned char *color = (m.attributes & MODELIO_PLY_FACE_RGB) ?
                m.faces[face].rgba : vertex.rgba;
            if (color[3] != 255)
            {
                return false;
            }
            std::copy(color,color+3,out[i].color);
        }
        if (m.attributes & (MODELIO_PLY_FACE_NORMALS | MODELIO_PLY_NORMALS))
        {
            const float *n = (m.attributes & MODELIO_PLY_FACE_NORMALS) ?
                m.faces[face].normal : vertex.normal;
            const double length = std::sqrt(static_cast<double>(n[0])*n[0]+
                static_cast<double>(n[1])*n[1]+static_cast<double>(n[2])*n[2]);
            if (length > 0)
            {
                for (size_t j = 0; j < 3; ++j)
                {
                    out[i].normal[j] = static_cast<float>(n[j]/length);
                }
            }
        }
    }
    return true;
}


/* [GC:] EN: Publish only complete geometry. Project shared vertices once,
 * preserving flat colors and normals at material and crease boundaries.
 * RU: Публиковать только готовую сетку. Проецировать общие вершины один
 * раз, сохраняя цвет и нормаль каждой грани на стыках. */
FVM_Result ply_model(FVM_Context &context, FVM_BitmapState &bitmap, PlyOwner &owner,
    unsigned long rgb, size_t budget)
{
    const modelio_ply_mesh &m = *owner.mesh;
    if (!m.face_count || m.vertex_count > FVM_PREVIEW_POINTS || m.face_count > FVM_PREVIEW_FACES ||
        m.index_count < 3*m.face_count || m.index_count-2*m.face_count > FVM_PREVIEW_FACES)
    {
        return FVM_UNSUPPORTED;
    }
    const size_t count = m.index_count-2*m.face_count;
    const size_t corners = 3*count, unique = std::min(corners,m.vertex_count);
    if (!ply_storage(m,budget))
    {
        return FVM_OUT_OF_MEMORY;
    }
    const FVM_Result status = ply_triangles(owner,count,budget);
    if (status != FVM_OK)
    {
        return status;
    }
    if (!take(budget,count,sizeof(*owner.triangles)) ||
        !take(budget,m.vertex_count,sizeof(FvmPreviewPoint)+sizeof(uint32_t)) ||
        !take(budget,corners,sizeof(FvmPreviewVertex)+sizeof(uint32_t)) ||
        !take(budget,unique,sizeof(FvmPreviewProjected)+sizeof(uint32_t)))
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<FvmPreviewPoint> points(m.vertex_count);
    if (!normalize(m.vertices,m.vertex_count,m.indices,m.index_count,points.begin()))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<FvmPreviewVertex> vertices(corners);
    fvm_detail::vector<uint32_t> map(m.vertex_count), indices(corners), first;
    std::fill(map.begin(),map.end(),FVM_PREVIEW_EMPTY_POINT);
    first.reserve(unique);
    for (size_t i = 0; i < count; ++i)
    {
        const modelio_obj_triangle &triangle = owner.triangles[i];
        size_t ids[3];
        for (size_t j = 0; j < 3; ++j)
        {
            ids[j] = m.indices[triangle.corner[j]];
            uint32_t &slot = map[ids[j]];
            if (slot == FVM_PREVIEW_EMPTY_POINT)
            {
                slot = static_cast<uint32_t>(first.size());
                first.push_back(static_cast<uint32_t>(3*i+j));
            }
            indices[3*i+j] = slot;
        }
        fvm_preview_face(points.begin(),ids,rgb,vertices.begin()+3*i);
        const float *normal = vertices[3*i].normal;
        if (!normal[0] && !normal[1] && !normal[2])
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!ply_attributes(m,triangle.face,ids,vertices.begin()+3*i))
        {
            return FVM_UNSUPPORTED;
        }
    }
    fvm_preview_commit_model(context,bitmap,vertices,indices,first);
    return FVM_OK;
}
}
#endif


/* [GC:] EN/RU: See model_preview_private.hpp. / См. model_preview_private.hpp. */
FVM_Result fvm_preview_import_ply(FVM_Context &context, FVM_BitmapState &bitmap,
    const void *data, size_t size, unsigned long rgb, size_t budget)
{
#ifdef FVM_MODEL_PREVIEW_MODELIO
    try
    {
        PlyOwner owner;
        const modelio_ply_status status = modelio_ply_decode(data,size,budget,&owner.mesh);
        if (status == MODELIO_PLY_MEMORY || status == MODELIO_PLY_LIMIT)
        {
            return FVM_OUT_OF_MEMORY;
        }
        if (status != MODELIO_PLY_OK)
        {
            return status == MODELIO_PLY_UNSUPPORTED ? FVM_UNSUPPORTED : FVM_INVALID_ARGUMENT;
        }
        return ply_model(context,bitmap,owner,rgb,budget);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
#else
    (void)context;
    (void)bitmap;
    (void)data;
    (void)size;
    (void)rgb;
    (void)budget;
    return FVM_UNSUPPORTED;
#endif
}
