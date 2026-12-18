/* Copyright (c) 2026 bhgv
 * EN: Drive a Player 9 text editor through composition on the native and SDL paths.
 * RU: Проверить композицию в текстовом поле Player 9 через нативный ввод и SDL.
 */
#include "player9_movie.hpp"
#include "flashvm/input.h"
#include "flashvm/jit.h"
#include "flashvm/keyboard.h"
#include "flashvm/standard_text.h"
#include <cstdlib>
#include <fstream>
#include <iterator>
#ifdef FVM_TEST_SDL_COMPOSITION
#include <SDL.h>
extern "C"
{
#include "../../frontend/common/window.h"
}
#endif

namespace
{
using namespace avm2_test;

const char Reading[] = "kana kana kana kana kana kana kana kana"; /* A full SDL extended reading. */
const char Candidate[] = "仮名"; /* UTF-8 candidate replacing a two-unit selection. */

#ifdef FVM_TEST_SDL_COMPOSITION
#if SDL_VERSION_ATLEAST(2, 0, 22)
const char *const SdlReading = Reading;
#else
const char *const SdlReading = "kana";
#endif
#endif

/* EN: Check complete and cancelled compositions, including a stale commit.
 * RU: Проверить завершённую и отменённую композицию, включая устаревшее подтверждение. */
FVM_Result native_input(Movie &movie)
{
    struct Packet
    {
        FVM_TextCompositionPhase phase; /* Native composition transition. */
        const char *text; /* Reading or candidate in UTF-8. */
    };
    const Packet before_focus[] = {
        {FVM_TEXT_COMPOSITION_UPDATE, "ka"}, {FVM_TEXT_COMPOSITION_UPDATE, Reading},
        {FVM_TEXT_COMPOSITION_COMMIT, Candidate}, {FVM_TEXT_COMPOSITION_COMMIT, "duplicate"},
        {FVM_TEXT_COMPOSITION_UPDATE, "cancelled"}, {FVM_TEXT_COMPOSITION_CANCEL, ""},
        {FVM_TEXT_COMPOSITION_COMMIT, "cancelled"}, {FVM_TEXT_COMPOSITION_UPDATE, "stale"}
    };
    for (size_t i = 0; i < sizeof(before_focus) / sizeof(*before_focus); ++i)
    {
        const Packet &packet = before_focus[i];
        const FVM_Result result = fvm_input_dispatch_composition(movie.context, packet.phase, packet.text,
            std::strlen(packet.text));
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_Object *focus = 0;
    if (fvm_input_get_keyboard_focus(movie.context, &focus) != FVM_OK || !focus ||
        fvm_input_set_keyboard_focus(movie.context, 0) != FVM_OK ||
        fvm_input_set_keyboard_focus(movie.context, focus) != FVM_OK)
    {
        return FVM_ERROR;
    }
    const Packet after_focus[] = {
        {FVM_TEXT_COMPOSITION_UPDATE, "stale update"}, {FVM_TEXT_COMPOSITION_COMMIT, "stale"},
        {FVM_TEXT_COMPOSITION_UPDATE, "veto"},
        {FVM_TEXT_COMPOSITION_COMMIT, "reject"}, {FVM_TEXT_COMPOSITION_UPDATE, "move"},
        {FVM_TEXT_COMPOSITION_COMMIT, "lost"}
    };
    for (size_t i = 0; i < sizeof(after_focus) / sizeof(*after_focus); ++i)
    {
        const Packet &packet = after_focus[i];
        const FVM_Result result = fvm_input_dispatch_composition(movie.context, packet.phase, packet.text,
            std::strlen(packet.text));
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return fvm_input_dispatch_text(movie.context, "x", 1);
}


#ifdef FVM_TEST_SDL_COMPOSITION
/* EN: Queue an ordinary or extended editing packet without relying on physical devices.
 * RU: Поставить обычный или расширенный пакет редактирования без физического ввода. */
bool push_text(Uint32 kind, const char *text)
{
    SDL_Event event = {};
    event.type = kind;
    const size_t size = std::strlen(text);
#if SDL_VERSION_ATLEAST(2, 0, 22)
    if (kind == SDL_TEXTEDITING && size >= sizeof(event.edit.text))
    {
        event.type = SDL_TEXTEDITING_EXT;
        event.editExt.text = SDL_strdup(text);
        if (event.editExt.text && SDL_PushEvent(&event) == 1)
        {
            return true;
        }
        SDL_free(event.editExt.text);
        return false;
    }
#endif
    char *destination = kind == SDL_TEXTEDITING ? event.edit.text : event.text.text;
    if (size >= sizeof(event.edit.text))
    {
        return false;
    }
    std::memcpy(destination, text, size + 1);
    return SDL_PushEvent(&event) == 1;
}


/* EN: Queue an OS focus transition between text packets.
 * RU: Поставить переход фокуса ОС между текстовыми пакетами. */
bool push_focus(Uint8 type)
{
    SDL_Event event = {};
    event.type = SDL_WINDOWEVENT;
    event.window.event = type;
    return SDL_PushEvent(&event) == 1;
}


/* EN: Queue Return while composing to check that it leaves the committed selection intact.
 * RU: Поставить Return во время композиции и проверить сохранение выделения. */
bool push_return()
{
    SDL_Event event = {};
    event.type = SDL_KEYDOWN;
    event.key.state = SDL_PRESSED;
    event.key.keysym.sym = SDLK_RETURN;
    event.key.keysym.scancode = SDL_SCANCODE_RETURN;
    return SDL_PushEvent(&event) == 1;
}


/* EN: Drain the real SDL adapter and then dispatch its FIFO on the movie owner.
 * RU: Прочитать события реальным адаптером SDL и доставить очередь владельцу фильма. */
FVM_Result pump(FVM_DesktopWindow *view, Movie &movie)
{
    return fvm_desktop_window_events(view, 0) ?
        fvm_desktop_window_pump_clip_input(view, movie.context, movie.output.root, 0, 0) : FVM_ERROR;
}


/* EN: Exercise composition, batch ordering and native window focus loss in SDL.
 * RU: Проверить композицию, порядок пакетов и потерю фокуса окна в SDL. */
FVM_Result sdl_input(Movie &movie)
{
    FVM_DesktopWindow *view = fvm_desktop_window_open("SWF 9 text input", 64, 32);
    if (!view)
    {
        return FVM_ERROR;
    }
    SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
    FVM_Result result = pump(view, movie);
    if (result == FVM_OK && push_text(SDL_TEXTEDITING, "ka") && push_text(SDL_TEXTEDITING, SdlReading) &&
        push_text(SDL_TEXTEDITING, "") && push_return() && push_text(SDL_TEXTINPUT, Candidate) &&
        push_text(SDL_TEXTEDITING, "cancelled") && push_text(SDL_TEXTEDITING, ""))
    {
        result = pump(view, movie);
    }
    else
    {
        result = FVM_ERROR;
    }
    if (result == FVM_OK && push_text(SDL_TEXTEDITING, "stale"))
    {
        result = pump(view, movie);
    }
    if (result == FVM_OK && push_focus(SDL_WINDOWEVENT_FOCUS_LOST) && push_text(SDL_TEXTINPUT, "stale") &&
        push_focus(SDL_WINDOWEVENT_FOCUS_GAINED) && push_text(SDL_TEXTEDITING, "veto") &&
        push_text(SDL_TEXTINPUT, "reject") && push_text(SDL_TEXTEDITING, "move") &&
        push_text(SDL_TEXTINPUT, "lost") && push_text(SDL_TEXTINPUT, "x"))
    {
        result = pump(view, movie);
    }
    else
    {
        result = FVM_ERROR;
    }
    fvm_desktop_window_close(view);
    return result;
}
#endif


/* EN: Play one fixture in one VM mode and check the full sequence and its execution tier.
 * RU: Выполнить один фильм в одном режиме VM и сверить порядок и движок исполнения. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, const Bytes &font, bool sdl)
{
    Movie movie;
    FVM_Result result = movie.load(runtime, mode, image, "text-composition.swf");
    if (result == FVM_OK)
    {
        result = fvm_standard_text_register_font(movie.context, "swf9-test", &font[0], font.size(), 0);
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    if (result == FVM_OK)
    {
#ifdef FVM_TEST_SDL_COMPOSITION
        result = sdl ? sdl_input(movie) : native_input(movie);
#else
        result = sdl ? FVM_INVALID_ARGUMENT : native_input(movie);
#endif
    }
    const char *reading = Reading;
#ifdef FVM_TEST_SDL_COMPOSITION
    if (sdl)
    {
        reading = SdlReading;
    }
#endif
    const std::string first = std::string("reading ") + reading + " true false";
    const char *const traces[] = {first.c_str(),
        "candidate first 仮名 true true A🙂B", "edit first A仮名B 3", "reading veto true false",
        "candidate first reject true true A仮名B", "reading move true false",
        "candidate second x true true Z", "edit second Zx 2"};
    return movie.match(mode, traces, sizeof(traces) / sizeof(*traces), result);
}
}


/* EN: Play the requested movie in every available tier.
 * RU: Выполнить заданный фильм во всех доступных движках. */
int main(int argc, char **argv)
{
    const bool sdl = argc == 4 && !std::strcmp(argv[3], "--sdl");
    if (argc != 3 && !sdl)
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[1], std::ios::binary);
    const std::istreambuf_iterator<char> begin(input);
    const Bytes image(begin, (std::istreambuf_iterator<char>()));
    std::ifstream font_input(argv[2], std::ios::binary);
    const std::istreambuf_iterator<char> font_begin(font_input);
    const Bytes font(font_begin, (std::istreambuf_iterator<char>()));
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (image.empty() || font.empty() || fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool interpreted = verify(runtime, FVM_EXECUTION_INTERPRETER, image, font, sdl);
    const bool compiled = !fvm_jit_available() || verify(runtime, FVM_EXECUTION_JIT, image, font, sdl);
    fvm_runtime_destroy(runtime);
    return interpreted && compiled ? EXIT_SUCCESS : EXIT_FAILURE;
}
