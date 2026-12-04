/* Copyright (c) 2026 bhgv
 * EN: Align stroke anchors and widths to the target pixel grid.
 * RU: Привязка опорных точек и толщины штриха к сетке целевого растра.
 */


/* EN: Snap the owned device-space stroke path and its realized width. The
 * caller uses the resulting path only after the operation succeeds.
 * RU: Привязать собственный экранный путь и его рассчитанную толщину.
 * Вызывающий код использует результат после успешной операции. */
FVM_Result hint_stroke(FVM_Path *path, double &width)
{
    const double pixels = std::floor(width + FVM_STROKE_HINT_WIDTH_BIAS);
    width = pixels > 1 ? pixels : 1;
    const double center = std::fmod(width, 2.0) / 2;
    const size_t count = fvm_path_count(path);
    for (size_t i = 0; i < count; ++i)
    {
        FVM_PathCommand command;
        FVM_Result result = fvm_path_get(path, i, &command);
        if (result != FVM_OK)
        {
            return result;
        }
        if (command.verb == FVM_PATH_CLOSE)
        {
            continue;
        }
        const unsigned anchor = command.verb == FVM_PATH_CUBIC ? 2 : command.verb == FVM_PATH_QUADRATIC ? 1 : 0;
        const double x = std::floor(command.x[anchor] + (0.5 - center)) + center;
        const double y = std::floor(command.y[anchor] + (0.5 - center)) + center;
        result = fvm_path_set_point(path, i, anchor, x, y);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
