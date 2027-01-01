/* Copyright (c) 2027 bhgv
 * EN: Live paired IDE test: load a mesh and independent motion through the common chooser,
 * play the clip and observe changing model pixels, then pause and close.
 * RU: Парный тест IDE: открыть сетку и отдельное движение через общий диалог,
 * воспроизвести клип, проверить изменение пикселей модели, поставить паузу.
 */
#include "paired-sdl-as3-input.h"

extern void SDLCALL __real_SDL_RenderPresent(SDL_Renderer *renderer);


/* EN: Hash the inner viewport only. Optionally save the initial viewport for inspection.
 * RU: Хэшировать только внутренний просмотр. При необходимости сохранить исходный кадр. */
static unsigned long viewport(SDL_Renderer *renderer, const char *path)
{
    enum { W = 490, H = 270 };
    static unsigned char pixels[W * H * 3]; /* EN/RU: Owner raster / растр владельца. */
    const SDL_Rect region = {270,190,W,H};
    unsigned long hash = 2166136261U;
    size_t i;
    if (SDL_RenderReadPixels(renderer,&region,SDL_PIXELFORMAT_RGB24,pixels,W*3) != 0)
    {
        return 0;
    }
    for (i=0;i<sizeof(pixels);++i)
    {
        hash = (hash ^ pixels[i])*16777619U;
    }
    if (path)
    {
        SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormatFrom(pixels,W,H,24,W*3,SDL_PIXELFORMAT_RGB24);
        if (surface)
        {
            SDL_SaveBMP(surface,path);
            SDL_FreeSurface(surface);
        }
    }
    return hash;
}


/* EN: Submit the exact rooted path in the viewer's embedded universal chooser.
 * RU: Передать точный абсолютный путь в общий диалог просмотрщика. */
static void choose(const char *path)
{
    click(430,141);
    select_all();
    type_text(path);
    click(740,528);
}


/* EN: Persist optional measurements outside the repository. No diagnostic file
 * is required for test success.
 * RU: Сохранить необязательные измерения вне репозитория. Тест не зависит от файла. */
static void measurement(const char *label, unsigned int a, unsigned int b)
{
    const char *path = getenv("FVM_TEST_ASSET_METRICS");
    FILE *out = path ? fopen(path,"a") : NULL;
    if (out)
    {
        fprintf(out,"%s %u %u\n",label,a,b);
        fclose(out);
    }
}


/* EN: Observe the meter in the shared dialog before the model replaces it.
 * RU: Увидеть индикатор в общем диалоге до замены его моделью. */
static int loading_meter(SDL_Renderer *renderer)
{
    int y;
    for (y=499;y<=511;++y)
    {
        const unsigned int c = pixel(renderer,235,y);
        if (c == 0xc3d3de || c == 0x2269ae)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Advance the scenario at actual displayed frames. Count unique pose updates
 * over an observed playback interval, not synthetic GPU completions.
 * RU: Продвигать сценарий по реальным кадрам. Считать различные позы за
 * интервал воспроизведения, не синтетические завершения GPU. */
static void motion(SDL_Renderer *renderer)
{
    static int step, saw_loading, repeated;
    static unsigned long prior;
    static unsigned int changes, began, load_begin;
    unsigned long now;
    switch (step)
    {
    case 0:
        if (pixel(renderer,342,230) != 0x384862) { return; }
        click(969,93);
        break;
    case 1:
        if (pixel(renderer,950,84) != 0xffd488) { return; }
        click(882,93);
        break;
    case 2:
        if (pixel(renderer,230,141) != 0xf6f9fc) { return; }
        prior = viewport(renderer,0);
        click(248,142);
        break;
    case 3:
        if (pixel(renderer,209,119) != 0xeaf0f6) { return; }
        load_begin = SDL_GetTicks();
        choose(getenv("FVM_TEST_ASSET_MODEL") ? getenv("FVM_TEST_ASSET_MODEL") : "/model.smd");
        break;
    case 4:
        if (pixel(renderer,209,119) == 0xeaf0f6) {
            saw_loading |= loading_meter(renderer);
            return;
        }
        if (pixel(renderer,230,141) != 0xf6f9fc) { return; }
        now = viewport(renderer,getenv("FVM_TEST_ASSET_SHOT"));
        if (!now || now == prior) { return; }
        if (!saw_loading)
        {
            fprintf(stderr,"FAIL no visible loading meter\n");
            exit(1);
        }
        puts("PASS visible loading meter");
        printf("mesh first visible ms=%u\n", SDL_GetTicks()-load_begin);
        measurement("load_ms",SDL_GetTicks()-load_begin,0);
        click(600,142);
        break;
    case 5:
        if (pixel(renderer,209,119) != 0xeaf0f6) { return; }
        choose(getenv("FVM_TEST_ASSET_MOTION") ? getenv("FVM_TEST_ASSET_MOTION") : "/motion.bvh");
        break;
    case 6:
        if (pixel(renderer,209,119) == 0xeaf0f6 || pixel(renderer,230,141) != 0xf6f9fc) { return; }
        prior=viewport(renderer,0);
        began=SDL_GetTicks();
        click(780,142);
        break;
    case 7:
        now=viewport(renderer,0);
        if (now && now!=prior)
        {
            ++changes;
            prior=now;
        }
        if (SDL_GetTicks()-began < 2000 || changes < 3) { return; }
        printf("motion changed=%u elapsed_ms=%u\n",changes,SDL_GetTicks()-began);
        measurement("changed_frames",changes,SDL_GetTicks()-began);
        click(780,142);
        break;
    case 8:
        /* EN: A repeated GLB selection advances to its next animation.
         * RU: При повторном выборе GLB включается следующее движение. */
        if (!repeated && getenv("FVM_TEST_ASSET_NEXT"))
        {
            repeated = 1;
            changes = 0;
            step = 5;
            click(600,142);
            return;
        }
        if (repeated)
        {
            puts("PASS repeated GLB motion selection and playback");
        }
        puts("PASS shared motion file dialog and playback");
        close_native_window(renderer);
        break;
    default:
        return;
    }
    ++step;
}


/* EN: Observe a finished SDL frame on the display owner.
 * RU: Наблюдать готовый SDL-кадр в потоке владельца. */
void SDLCALL __wrap_SDL_RenderPresent(SDL_Renderer *renderer)
{
    motion(renderer);
    __real_SDL_RenderPresent(renderer);
}
