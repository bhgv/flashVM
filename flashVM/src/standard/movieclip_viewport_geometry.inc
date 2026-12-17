/* Copyright (c) 2026 bhgv
 * EN: Apply the private viewport offset to visual transforms and point tests.
 * RU: Учитывать смещение области показа в визуальных преобразованиях и проверках точек.
 */


/* EN: Move the supplied content point to the origin of its projected viewport.
 * RU: Перенести заданную точку содержимого в начало области показа. */
void offset_viewport(FVM_Affine &matrix, double x, double y)
{
    matrix.x0 -= matrix.xx * x + matrix.xy * y;
    matrix.y0 -= matrix.yx * x + matrix.yy * y;
}


/* [GC:] EN: Read the visual local matrix while preserving the authored Transform.matrix.
 * RU: Прочитать матрицу вывода, сохранив исходное значение Transform.matrix. */
FVM_Result visual_matrix(FVM_Context *context, FVM_Object *clip, FVM_Affine &out)
{
    const FVM_Result result = local_matrix(context, clip, out);
    if (result == FVM_OK)
    {
        double rect[4];
        if (fvm_movieclip_viewport::rectangle(*clip->resource_result.object, rect))
        {
            offset_viewport(out, rect[0], rect[1]);
        }
    }
    return result;
}
