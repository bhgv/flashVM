/* Copyright (c) 2026 bhgv
 * EN: Check the real AS3 desktop rail with native pointer input and raster output.
 * RU: Проверить настоящую панель IDE на AS3 через ввод указателя и растровый вывод.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/mouse.h"
#include "flashvm/raster.h"
#include "flashvm/standard_text.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>


namespace
{
using namespace avm2_test;

/* EN: DesktopSkin places the rail on the right of a 1000 × 600 stage.
 * RU: DesktopSkin размещает панель справа на сцене 1000 × 600. */
const unsigned int Width = 1000;
const unsigned int Height = 600;
const unsigned int RailX = 948;  /* Left edge of a button / Левый край кнопки. */
const unsigned int FilesY = 8;   /* Button top in pixels / Верх кнопки в пикселях. */
const unsigned int BuildY = 335;
const unsigned int HelpY = 366;
const unsigned int Normal = 0x252b2e; /* Tool face below the glare / Заливка ниже блика. */
const unsigned int Hover = 0x39464d;  /* Pointer inside / Указатель внутри. */
const unsigned int Active = 0xffca6d; /* Selected tool / Выбранная кнопка. */
const unsigned int Shelf = 0x4a4f51;  /* Hidden Help reveals the rail / Фон под скрытой Help. */
const unsigned int Popup = 0x252b2e;  /* Flyout pointer / Указатель меню. */


/* EN: Eight horizontal bands as painted by DesktopSkin.desk.
 * RU: Восемь горизонтальных полос из DesktopSkin.desk. */
unsigned int desktop(unsigned int y)
{
    return 0x535a5c + 0x040404 * (y / (Height / 8));
}


/* EN: Read a borrowed path into an owned byte vector.
 * RU: Прочитать файл по заимствованному пути в собственный массив байтов. */
Bytes read(const char *path)
{
    std::ifstream input(path, std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    return Bytes(start, std::istreambuf_iterator<char>());
}


/* EN: Return one RGB sample in the rendered raster, at coordinates in pixels.
 * RU: Вернуть RGB-пиксель растра по координатам в пикселях. */
unsigned int pixel(const Bytes &raster, unsigned int x, unsigned int y)
{
    const size_t offset = 4U * (Width * y + x);
    return (static_cast<unsigned int>(raster[offset]) << 16) |
        (static_cast<unsigned int>(raster[offset + 1]) << 8) | raster[offset + 2];
}


/* EN: Drive the host pointer through a complete click at stage coordinates.
 * RU: Выполнить полный щелчок указателем хоста в координатах сцены. */
bool click(FVM_Context *context, unsigned int x, unsigned int y)
{
    return fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, x, y) == FVM_OK &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, x, y) == FVM_OK &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, x, y) == FVM_OK;
}


/* EN: Check three button fill colors, one popup pixel and visible label ink.
 * RU: Проверить три заливки кнопок, пиксель меню и нарисованную подпись. */
bool inspect(FVM_Context *context, FVM_Object *root, unsigned int files, unsigned int build,
             unsigned int help, unsigned int popup_y, unsigned int popup)
{
    Bytes raster(Width * Height * 4U);
    FVM_RasterSurface surface = {&raster[0], Width, Height, Width * 4U};
    if (fvm_movieclip_render(context, root, &surface) != FVM_OK)
    {
        return false;
    }
    const unsigned int matches[] = {pixel(raster, RailX + 36, FilesY + 21),
        pixel(raster, RailX + 36, BuildY + 21), pixel(raster, RailX + 36, HelpY + 21),
        pixel(raster, RailX - 13, popup_y)};
    if (matches[0] != files || matches[1] != build || matches[2] != help || matches[3] != popup)
    {
        std::fprintf(stderr, "AS3 rail samples: %06x %06x %06x %06x at menu y=%u\n",
            matches[0], matches[1], matches[2], matches[3], popup_y);
        return false;
    }
    /* EN: Require contrasting glyph ink, excluding the highlight and border.
     * RU: Искать контрастные пиксели глифов, исключая блик и рамку. */
    for (unsigned int y = FilesY + 6; y < FilesY + 21; ++y)
    {
        for (unsigned int x = RailX + 6; x < RailX + 38; ++x)
        {
            const unsigned int red = pixel(raster, x, y) >> 16;
            if (files == Active ? red < 80 : red > 200)
            {
                return true;
            }
        }
    }
    std::fprintf(stderr, "AS3 Files caption did not paint\n");
    return false;
}


/* EN: Check hover, menu switching, same-button toggle and outside dismissal in one engine.
 * RU: Проверить наведение, смену меню, повторный щелчок и закрытие по фону в одном движке. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &movie, const Bytes &font)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace trace;
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_standard_text_register_font(context, "device", &font[0], font.size(), 0) == FVM_OK &&
        first_frame(movie, trace, context) == FVM_OK &&
        trace.lines.size() == 1 && trace.lines[0] == "Dis IDE AS3 view ready";
    /* EN: Visit Help before RightShelf.show hides the duplicate desktop button.
     * RU: Открыть Help до того, как RightShelf.show скроет дубликат на столе. */
    const unsigned int x = RailX + 19;
    const unsigned int files = FilesY + 13, build = BuildY + 13, help = HelpY + 13;
    const bool passed = ready &&
        inspect(context, trace.root, Normal, Normal, Normal, help, desktop(help)) &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, x, help) == FVM_OK &&
        inspect(context, trace.root, Normal, Normal, Hover, help, desktop(help)) &&
        click(context, x, help) &&
        inspect(context, trace.root, Normal, Normal, Shelf, help, Popup) &&
        click(context, x, files) &&
        inspect(context, trace.root, Active, Normal, Shelf, files, Popup) &&
        inspect(context, trace.root, Active, Normal, Shelf, help, desktop(help)) &&
        click(context, x, build) &&
        inspect(context, trace.root, Normal, Active, Shelf, build, Popup) &&
        inspect(context, trace.root, Normal, Active, Shelf, files, desktop(files)) &&
        click(context, x, build) &&
        inspect(context, trace.root, Normal, Hover, Shelf, build, desktop(build)) &&
        click(context, x, files) &&
        inspect(context, trace.root, Active, Normal, Shelf, files, Popup) &&
        click(context, 340, 575) &&
        inspect(context, trace.root, Normal, Normal, Shelf, files, desktop(files));
    fvm_context_destroy(context);
    if (!passed)
    {
        std::fprintf(stderr, "AS3 desktop toolbar check failed in mode %d\n", mode);
    }
    return passed;
}
}


/* EN: Verify an authored desktop SWF and its device font in both engines.
 * RU: Проверить SWF рабочего стола и его системный шрифт в обоих движках. */
int main(int argc, char **argv)
{
    if (argc != 3)
    {
        return argc == 1 ? 77 : EXIT_FAILURE;
    }
    const Bytes movie = read(argv[1]);
    const Bytes font = read(argv[2]);
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (movie.empty() || font.empty() || fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool interpreted = verify(runtime, FVM_EXECUTION_INTERPRETER, movie, font);
    const bool compiled = verify(runtime, FVM_EXECUTION_JIT, movie, font);
    fvm_runtime_destroy(runtime);
    return interpreted && compiled ? EXIT_SUCCESS : EXIT_FAILURE;
}
