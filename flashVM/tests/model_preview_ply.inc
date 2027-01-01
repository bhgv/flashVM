/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise retained PLY geometry through the native preview.
 * RU: Проверить хранение геометрии PLY в нативном просмотрщике.
 */


/* [GC:] EN: Triangulate a notched polygon. Check the gap on both renderers.
 * RU: Разбить многоугольник с вырезом и проверить просвет в обоих рендерерах. */
bool ply_draw(FVM_Context &context, FVM_Object &image, int policy, double expected)
{
    CHECK(fvm_stage3d_set_renderer(&context,policy) == FVM_OK);
    FVM_ExecutionWorkScope work(&context);
    const FvmPreviewCamera camera = {{{1,0,0,0},{0,1,0,0},{0,0,1,0}},28,32,32};
    FVM_Value path;
    CHECK(fvm_avm2::draw_preview_model(image,camera,false,work,path) == FVM_OK);
    CHECK(path.type == FVM_VALUE_NUMBER && path.number == expected);
    const unsigned char *pixels = fvm_bitmap_pixels(&image)->pixels.begin();
    const unsigned char *left = pixels+(32*64+18)*4;
    CHECK(left[0] > 200 && !left[1] && !left[2] && left[3] == 255);
    CHECK(!pixels[(32*64+32)*4+3]);
    CHECK(!std::memcmp(left,pixels+(32*64+46)*4,4));
    return true;
}


/* [GC:] EN: Borrow the rooted image. Include unused vertices, three byte
 * orders, face precedence, individual vertex colors, and atomic rejections.
 * RU: Заимствовать закреплённый растр. Проверить лишнюю вершину, три
 * кодировки, приоритет грани, цвета вершин и атомарность отказов. */
bool ply_test(FVM_Context &context, FVM_Object &image, double gl)
{
    FVM_BitmapState &bitmap = *fvm_bitmap_pixels(&image);
    const size_t budget = 65536U;
    const char prefix[] = "ply\nformat ascii 1.0\nelement vertex 9\n"
        "property float x\nproperty float y\nproperty float z\n"
        "property uchar red\nproperty uchar green\nproperty uchar blue\n"
        "element face 1\nproperty list uchar int vertex_indices\n";
    const char colors[] = "property uchar red\nproperty uchar green\nproperty uchar blue\nproperty uchar alpha\n";
    const char points[] = "end_header\n-2 -2 0 0 255 0\n2 -2 0 0 0 255\n2 2 0 255 0 0\n"
        "1 2 0 0 0 0\n1 -1 0 0 0 0\n-1 -1 0 0 0 0\n-1 2 0 0 0 0\n-2 2 0 0 0 0\n"
        "10000 10000 0 0 0 0\n";
    const std::string colored = std::string(prefix)+colors+points+"8 0 1 2 3 4 5 6 7 255 0 0 ";
    const std::string data = colored+"255\n";
    modelio_ply_mesh *mesh = 0;
    CHECK(modelio_ply_decode(data.data(),data.size(),budget,&mesh) == MODELIO_PLY_OK);
    for (int i = 0; i < 3; ++i)
    {
        void *bytes = 0;
        size_t length = 0;
        CHECK(modelio_ply_encode(mesh,static_cast<modelio_ply_encoding>(i),budget,&bytes,&length) == MODELIO_PLY_OK);
        const FVM_Result result = fvm_preview_import_ply(context,bitmap,bytes,length,0,budget);
        modelio_ply_free_bytes(bytes);
        CHECK(result == FVM_OK);
        CHECK(bitmap.preview_vertices.size() == 18 && bitmap.preview_projection.size() == 8);
        CHECK(ply_draw(context,image,FVM_STAGE3D_CPU,1));
        if (gl)
        {
            CHECK(ply_draw(context,image,FVM_STAGE3D_ALLOW_SOFTWARE_GL,gl));
        }
    }
    modelio_ply_free(mesh);
    const std::string simple = std::string(prefix)+points;
    const std::string tri = simple+"3 0 1 2\n";
    CHECK(fvm_preview_import_ply(context,bitmap,tri.data(),tri.size(),0,budget) == FVM_OK);
    const FvmPreviewVertex *prior = bitmap.preview_vertices.begin();
    for (size_t i = 0; i < 3; ++i)
    {
        const FvmPreviewVertex &v = prior[i];
        CHECK(v.color[v.position[0] < 0 ? 1 : v.position[1] < 0 ? 2 : 0] == 255);
    }
    const uint64_t revision = bitmap.preview_revision;
    const std::string bad[] = {colored+"254\n",simple+"4 0 2 1 7\n",simple+"3 1 1 2\n",
                               simple+"3 1 2 9\n",simple+"4 0 1 2\n"};
    for (size_t j = 0; j < sizeof(bad)/sizeof(*bad); ++j)
    {
        CHECK(fvm_preview_import_ply(context,bitmap,bad[j].data(),bad[j].size(),0,budget) != FVM_OK);
        CHECK(bitmap.preview_revision == revision && prior == bitmap.preview_vertices.begin());
    }
    CHECK(fvm_preview_import_ply(context,bitmap,data.data(),data.size(),0,1) == FVM_OUT_OF_MEMORY);
    CHECK(bitmap.preview_revision == revision && prior == bitmap.preview_vertices.begin());
    return true;
}


/* [GC:] EN: Compare interior pixels under oblique projection. Coverage at
 * the silhouette can differ by one sample between rasterizers.
 * RU: Сверить внутренние пиксели при наклонной проекции. На силуэте
 * растеризаторы могут по-разному округлить одну пробу. */
bool shade_pixels(FVM_Context &context, FVM_Object &image, double gl, bool gradient)
{
    const FVM_BitmapState &bitmap = *fvm_bitmap_pixels(&image);
    Bytes reference;
    for (int pass = 0; pass < (gl ? 2 : 1); ++pass)
    {
        CHECK(fvm_stage3d_set_renderer(&context,pass ? FVM_STAGE3D_ALLOW_SOFTWARE_GL : FVM_STAGE3D_CPU) == FVM_OK);
        FVM_ExecutionWorkScope work(&context);
        const double values[] = {gradient ? 35.0 : 0.0,0,27,32,32};
        FvmPreviewCamera camera;
        FVM_Value path;
        CHECK(fvm_preview::make_camera(values,camera));
        CHECK(fvm_avm2::draw_preview_model(image,camera,false,work,path) == FVM_OK);
        CHECK(path.number == (pass ? gl : 1));
        const unsigned char *pixels = bitmap.pixels.begin();
        if (!pass)
        {
            reference.assign(pixels,pixels+bitmap.pixels.size());
        }
        unsigned int overlap = 0, covered = 0, high = 0, low = 255;
        for (size_t i = 0; i < reference.size(); i += 4)
        {
            if (reference[i+3] || pixels[i+3])
            {
                ++covered;
            }
            if (reference[i+3] && pixels[i+3])
            {
                ++overlap;
                high = std::max<unsigned int>(high,pixels[i]);
                low = std::min<unsigned int>(low,pixels[i]);
                for (unsigned int j = 0; j < 3; ++j)
                {
                    CHECK(std::abs(static_cast<int>(reference[i+j])-pixels[i+j]) <= 1);
                }
            }
        }
        CHECK(overlap > 300 && covered-overlap <= 3 && high-low > (gradient ? 100U : 30U));
        std::printf("%s path %.0f: %u shared pixels, red %u..%u\n",
            gradient ? "PLY" : "GLB",path.number,overlap,low,high);
    }
    return true;
}


/* [GC:] EN: Load normals with reflected GLB instances and non-unit PLY
 * normals combined with an RGB basis. Preserve the native flat host API.
 * RU: Загрузить нормали отражённых экземпляров GLB и неединичные нормали
 * PLY с базисом RGB. Проверить прежнее однотонное API хоста. */
bool shading_test(FVM_Context &context, FVM_Object &image, double gl)
{
    FVM_BitmapState &bitmap = *fvm_bitmap_pixels(&image);
    const size_t budget = 1024U*1024U;
    const Bytes data = fixture(false,false,true);
    CHECK(fvm_bitmap_set_model_glb(&context,&image,&data[0],data.size(),0,0xffffffUL,budget) == FVM_OK);
    CHECK(bitmap.preview_vertices[0].normal[2] == 1);
    CHECK(fvm_preview_import_glb(context,bitmap,&data[0],data.size(),0,0xffffffUL,budget,false,true) == FVM_OK);
    CHECK(bitmap.preview_vertices[0].normal[0] == 1 && bitmap.preview_vertices[1].normal[2] == 1);
    CHECK(bitmap.preview_vertices[6].normal[0] == -1);
    CHECK(shade_pixels(context,image,gl,false));
    const std::string ply = "ply\nformat ascii 1.0\nelement vertex 3\n"
        "property float x\nproperty float y\nproperty float z\n"
        "property float nx\nproperty float ny\nproperty float nz\n"
        "property uchar red\nproperty uchar green\nproperty uchar blue\n"
        "element face 1\nproperty list uchar int vertex_indices\nend_header\n"
        "-1 -1 0 0 0 0 255 0 0\n1 -1 0 0 3 0 0 255 0\n0 1 0 4 0 0 0 0 255\n3 0 1 2\n";
    CHECK(fvm_preview_import_ply(context,bitmap,ply.data(),ply.size(),0,budget) == FVM_OK);
    for (size_t i = 0; i < 3; ++i)
    {
        const FvmPreviewVertex &v = bitmap.preview_vertices[i];
        CHECK(v.normal[v.position[1] > 0 ? 0 : v.position[0] < 0 ? 2 : 1] == 1);
    }
    CHECK(shade_pixels(context,image,gl,true));
    return true;
}
