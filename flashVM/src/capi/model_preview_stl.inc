/* Copyright (c) 2027 bhgv
 * [GC:] EN: One atomic mesh import path for both STL encodings.
 * RU: Общий атомарный импорт сетки для двух кодировок STL.
 */


/* [GC:] EN/RU: See model_preview_private.hpp. / См. model_preview_private.hpp. */
FVM_Result fvm_preview_import_stl(FVM_Context &context, FVM_BitmapState &bitmap,
    const void *data, size_t size, unsigned long rgb, size_t budget, bool text)
{
#ifdef FVM_MODEL_PREVIEW_MODELIO
    if (!data || !size || (!text && (size <= FVM_PREVIEW_STL_HEADER ||
        (size-FVM_PREVIEW_STL_HEADER)%FVM_PREVIEW_STL_RECORD)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t expected = text ? 0 : (size-FVM_PREVIEW_STL_HEADER)/FVM_PREVIEW_STL_RECORD;
    if (expected > FVM_PREVIEW_FACES || (text && size > FVM_PREVIEW_STL_TEXT_LIMIT))
    {
        return FVM_UNSUPPORTED;
    }
    /* EN: Bound both ModelIO passes before allocation, including the
     * complete normalized points and expanded preview next to the decode.
     * RU: До выделения ограничить оба прохода ModelIO с учётом соседних
     * массивов нормированных позиций и раскрытых углов просмотра. */
    const size_t unit = sizeof(modelio_stl_triangle)+3U*(sizeof(FvmPreviewPoint)+sizeof(FvmPreviewVertex));
    const size_t limit = std::min<size_t>(budget/unit,FVM_PREVIEW_FACES);
    if (!limit || expected > limit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    try
    {
        TriangleOwner decoded;
        size_t count = 0;
        const modelio_stl_status status = modelio_stl_decode(data,size,
            text ? MODELIO_STL_ASCII : MODELIO_STL_BINARY,limit,&decoded.data,&count);
        if (status == MODELIO_STL_LIMIT)
        {
            return limit < FVM_PREVIEW_FACES ? FVM_OUT_OF_MEMORY : FVM_UNSUPPORTED;
        }
        if (status != MODELIO_STL_OK || !count || (!text && count != expected))
        {
            if (status == MODELIO_STL_MEMORY)
            {
                return FVM_OUT_OF_MEMORY;
            }
            return status == MODELIO_STL_UNSUPPORTED ? FVM_UNSUPPORTED : FVM_INVALID_ARGUMENT;
        }
        budget -= count*unit;
        const size_t corners = 3U*count;
        fvm_detail::vector<FvmPreviewPoint> normalized(corners);
        if (!normalize(decoded.data,corners,0,corners,normalized.begin()))
        {
            return FVM_INVALID_ARGUMENT;
        }
        fvm_detail::vector<FvmPreviewVertex> vertices(corners);
        for (size_t i = 0; i < corners; i += 3U)
        {
            const size_t face[3] = {i,i+1,i+2};
            fvm_preview_face(normalized.begin(),face,rgb,vertices.begin()+i);
            const float *normal = vertices[i].normal;
            if (!normal[0] && !normal[1] && !normal[2])
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        fvm_detail::vector<uint16_t> indices, first;
        index_stl(vertices,budget,indices,first);
        fvm_preview_commit_model(context,bitmap,vertices,indices,first);
        return FVM_OK;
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
    (void)text;
    return FVM_UNSUPPORTED;
#endif
}
