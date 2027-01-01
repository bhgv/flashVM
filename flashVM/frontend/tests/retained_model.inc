/* Copyright (c) 2027 bhgv
 * EN: Use real SDL textures to test model presentation independently of EGL.
 * RU: Проверить вывод модели на реальных текстурах SDL без зависимости от EGL.
 */


/* EN: Stand in for a producer that changes one opaque pixel on each pass.
 * RU: Вместо производителя изменять один непрозрачный пиксель при каждом проходе. */
static int stage_pixel(FVM_DesktopWindow *view, unsigned char red)
{
    unsigned char rgba[4] = {0, 0, 0, 255};
    rgba[0] = red;
    view->model_position.x = 0;
    view->model_position.y = 0;
    view->model_position.w = 1;
    view->model_position.h = 1;
    return model_storage(view, &view->model_next, 1, 1, SDL_TEXTUREACCESS_STATIC) &&
        SDL_UpdateTexture(view->model_next, NULL, rgba, 4) == 0;
}


/* EN: Require a draw even when neither padded plane needs a texture update.
 * RU: Требовать вывод даже при отсутствии изменений в слоях с отступами строк. */
static int model_damage(FVM_DesktopWindow *view)
{
    unsigned char rear_bytes[532 * 3] = {0};
    unsigned char front_bytes[532 * 3] = {0};
    FVM_RasterSurface rear, front;
    unsigned i;
    rear.pixels = rear_bytes;
    rear.width = 130;
    rear.height = 3;
    rear.stride = 532;
    front = rear;
    front.pixels = front_bytes;
    uploads = 0;
    sample_present = 1;
    for (i = 1; i <= 100; ++i)
    {
        front_bytes[521] = (unsigned char)i;
        rear_bytes[530] = (unsigned char)i;
        if (!stage_pixel(view, (unsigned char)i) ||
            !fvm_desktop_window_present_model(view, &rear, sizeof(rear_bytes), &front) ||
            view->model_frames != i || sampled_red != (int)i || uploads != 2)
        {
            return 0;
        }
    }
    front_bytes[1] = 255;
    front_bytes[3] = 255;
    if (!stage_pixel(view, 145) ||
        !fvm_desktop_window_present_model(view, &rear, sizeof(rear_bytes), &front) ||
        sampled_red || uploads != 3 || area.x || area.y || area.w != 64 || area.h != 1)
    {
        return 0;
    }
    rear_bytes[532 + 129 * 4] = 106;
    if (!stage_pixel(view, 146) ||
        !fvm_desktop_window_present_model(view, &rear, sizeof(rear_bytes), &front) ||
        uploads != 4 || area.x != 128 || area.w != 2 || area.y != 1 || area.h != 1 ||
        view->last_frame[520 + 129 * 4] != 106)
    {
        return 0;
    }
    front_bytes[3] = 0;
    if (!stage_pixel(view, 147) ||
        fvm_desktop_window_present_model(view, &rear, 8, &front) || uploads != 4)
    {
        return 0;
    }
    fail_update = 1;
    if (fvm_desktop_window_present_model(view, &rear, sizeof(rear_bytes), &front) ||
        view->front_pixels || view->model_visible || uploads != 5)
    {
        return 0;
    }
    fail_update = 0;
    if (!fvm_desktop_window_present_model(view, &rear, sizeof(rear_bytes), &front) ||
        sampled_red != 147 || uploads != 6 || view->model_frames != 103)
    {
        return 0;
    }
    /* EN: Exercise a packed plane and its fast no-change comparison after resize.
     * RU: Проверить быстрое сравнение плотного слоя после смены размера. */
    if (!replace_window_texture(view, 128, 3) || view->front_pixels || view->model_visible)
    {
        return 0;
    }
    rear.width = front.width = 128;
    rear.stride = front.stride = 512;
    return stage_pixel(view, 148) &&
        fvm_desktop_window_present_model(view, &rear, sizeof(rear_bytes), &front) &&
        stage_pixel(view, 149) &&
        fvm_desktop_window_present_model(view, &rear, sizeof(rear_bytes), &front) &&
        uploads == 8 && sampled_red == 149 &&
        fvm_desktop_window_present_delta(view, &rear, sizeof(rear_bytes), 0) &&
        !view->front_pixels && !view->model_visible && sampled_red == 0;
}


/* EN: Release the renderer and reset injected failures on every exit.
 * RU: Всегда освобождать рендерер и сбрасывать имитацию ошибок. */
static int test_model_damage(void)
{
    FVM_DesktopWindow *view = fvm_desktop_window_open("model layers", 130, 3);
    int ok = view && model_damage(view);
    fail_update = sample_present = 0;
    fvm_desktop_window_close(view);
    return ok;
}
