/* Copyright (c) 2026 bhgv
 * EN: Isolated AS3 chooser. Only the trusted dialog reads directory entries.
 * RU: Изолированный диалог AS3. Список каталога доступен только доверенному окну.
 */
#define _POSIX_C_SOURCE 200809L
#include "file_chooser_swf.h"
#include "file_transfer.h"
#include "flashvm/avm1_external.h"
#include "flashvm/gc.h"
#include "flashvm/binary_text.h"
#include "flashvm/movieclip.h"
#include "flashvm/raster.h"
#include "flashvm/standard.h"
#include "flashvm/standard_text.h"
#include "flashvm/swf.h"
#include "flashvm/utf8.h"
#include <dirent.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <strings.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <time.h>
#include <unistd.h>

#include "../common/player_impl/device_font.inc"
#include "chooser/file_window.inc"

#define PANEL_WIDTH 820          /* FileWindow width / Ширина окна. */
#define PANEL_HEIGHT 560         /* FileWindow height / Высота окна. */
#define PAGE_ROWS 15U            /* Detailed view / Подробный вид. */
#define MAX_PAGE_ROWS 30U        /* Compact two-column view / Две колонки. */
#define MAX_DEPTH 16U            /* Recursive descent / Глубина обхода. */
#define MASK_CAP 512U            /* Editable name mask / Маска имён. */
#define MAX_MASK_BRANCHES 128U   /* Brace expansion work / Раскрытие скобок. */
#define MAX_ENTRIES 512U        /* Directory snapshot / Снимок каталога. */
#define MAX_SCANNED 2048U       /* Bound hidden/nonmatching work / Предел обхода. */
#define MAX_SELECTION 64U       /* FileReferenceList limit / Предел списка. */
#define PATH_CAP (FVM_DESKTOP_MAX_LOCATION + 1U) /* UTF-8 bytes / Байты UTF-8. */
#define ENTRY_CAP PATH_CAP       /* Relative search result / Относительный путь результата. */
#define DISMISS (-1)            /* No grant / Без доступа. */
#define APPROVE 1               /* User approval / Согласие. */

/* EN: One native entry, named relative to the displayed directory.
 * RU: Одна запись относительно показанного каталога. */
typedef struct FileRow
{
    char name[ENTRY_CAP]; /* UTF-8 relative name / Относительное имя. */
    uint64_t size;        /* Logical bytes / Размер в байтах. */
    time_t modified;     /* Last modification / Время изменения. */
    int folder;           /* Directory / Каталог. */
    int marked;           /* Current selection / Выбор. */
} FileRow;


/* [GC:] EN: The caller owns this object. No value crosses between the two heaps.
 * RU: Объект принадлежит вызывающему. Значения между кучами не переходят. */
struct FVM_FileWindow
{
    FVM_DesktopWindow *view;   /* Borrowed parent / Основное окно. */
    FVM_Runtime *runtime;      /* Private runtime / Отдельная VM. */
    FVM_Context *context;      /* Private heap / Отдельная куча. */
    FVM_Object *root;          /* Pinned stage / Закреплённая сцена. */
    SDL_Window *window;        /* Owned presentation / Окно вывода. */
    SDL_Renderer *renderer;    /* Owner thread / Поток владельца. */
    SDL_Texture *texture;      /* RGBA frame / Кадр RGBA. */
    FVM_RasterSurface surface; /* Owned pixels / Память растра. */
    int started;               /* Owns text input / Запустил ввод. */
    int dirty;                 /* Needs paint / Нужна отрисовка. */
    int state;                 /* Pending or final / Состояние ответа. */
    int multiple;              /* List operation / Запрос списка. */
    int save;                  /* New destination / Новый файл. */
    int russian;               /* Host locale / Язык хоста. */
    const char *authority;     /* Borrowed upload origin / Адрес отправки. */
    const char *heading;       /* Trusted title / Заголовок хоста. */
    const char *action;        /* Trusted button / Кнопка хоста. */
    const char *suggestion;    /* Borrowed basename / Предложенное имя. */
    const FVM_FileFilterSpec *filters; /* Borrowed globs / Шаблоны. */
    unsigned int filter_count; /* Number of filters / Число шаблонов. */
    unsigned int first;        /* First visible row / Начало страницы. */
    long cursor;               /* Selected row, or -1 / Курсор списка или -1. */
    unsigned int next_preview; /* Next visible icon / Следующий видимый значок. */
    unsigned int page_rows;    /* Layout page capacity / Вместимость вида. */
    unsigned int sort;         /* 0 name, 1 type, 2 size, 3 date / Ключ сортировки. */
    int descending;            /* Reverse within file groups / Обратный порядок. */
    int recursive;             /* Descend directories / Искать в подпапках. */
    int edit_mask;              /* Active entry / Поле ввода маски. */
    int middle;                 /* Middle-button pan / Панорамирование СКМ. */
    SDL_FingerID fingers[2];    /* Active contact identities / Идентификаторы. */
    float finger_y[2];          /* Last normalized Y / Последняя Y. */
    float touch_x, touch_y;    /* Single contact origin / Начало контакта. */
    SDL_TouchID touch_device;  /* Source of tracked contacts / Устройство. */
    unsigned int finger_count;  /* Tracked contacts / Число касаний. */
    int touch_pan;              /* Multi-touch gesture / Многопальцевый жест. */
    char mask[MASK_CAP];        /* Name mask / Маска имён. */
    char address_mask[PATH_CAP]; /* Path-relative glob / Маска относительного пути. */
    unsigned int count;        /* Retained entries / Число записей. */
    unsigned int marked;       /* Number selected / Число выбранных. */
    FileRow rows[MAX_ENTRIES]; /* Snapshot / Снимок каталога. */
    char directory[PATH_CAP];  /* Absolute directory / Открытый каталог. */
    char path[PATH_CAP];       /* Displayed path / Поле пути. */
    char note[PATH_CAP];       /* Diagnostic or authority / Сообщение или адрес. */
    char cell_text[64];       /* Borrowed metadata return storage / Буфер ответа метаданных. */
    FVM_FilePaths *paths;   /* Detached on delivery / Передаются при выдаче. */
};

#include "chooser/mask.inc"
#include "chooser/directory.inc"
#include "chooser/bridge.inc"
#include "chooser/preview.inc"


/* [GC:] EN: Stop event routing before releasing the private heap.
 * RU: Снять доставку событий до освобождения отдельной кучи. */
void fvm_file_window_close(FVM_FileWindow *panel)
{
    if (!panel)
    {
        return;
    }
    fvm_desktop_attach_prompt(panel->view, 0);
    if (panel->started)
    {
        SDL_StopTextInput();
    }
    if (panel->context)
    {
        FVM_ExecutionStats stats;
        stats.struct_size = sizeof(stats);
        if (getenv("FLASHVM_DIALOG_STATS") && fvm_execution_get_stats(panel->context, &stats) == FVM_OK)
        {
            fprintf(stderr, "FileWindow native=%lu interpreter=%lu fallback=%lu\n",
                stats.native_entries, stats.interpreter_entries, stats.fallbacks);
        }
        if (panel->root)
        {
            fvm_gc_unpin(panel->context, panel->root);
        }
        fvm_context_destroy(panel->context);
    }
    if (panel->runtime)
    {
        fvm_runtime_destroy(panel->runtime);
    }
    if (panel->texture)
    {
        SDL_DestroyTexture(panel->texture);
    }
    if (panel->renderer)
    {
        SDL_DestroyRenderer(panel->renderer);
    }
    if (panel->window)
    {
        SDL_DestroyWindow(panel->window);
    }
    free(panel->surface.pixels);
    fvm_file_window_free(panel->paths);
    free(panel);
}


/* [GC:] EN: Copy only the execution mode from the caller. No loaders, file grants,
 * network, stage objects or application callbacks are shared.
 * RU: Скопировать только режим исполнения. Загрузчики, разрешения, сеть, объекты
 * сцены и обработчики приложения не передаются. */
static int start_movie(FVM_FileWindow *panel, FVM_Context *caller)
{
    FVM_Config config;
    FVM_ExecutionOptions options;
    FVM_Object *root = 0;
    FVM_Context *context;
    FVM_Result result;
    if (fvm_execution_options_init(&options) != FVM_OK || fvm_execution_get_options(caller, &options) != FVM_OK ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &panel->runtime) != FVM_OK ||
        fvm_context_create(panel->runtime, &panel->context) != FVM_OK)
    {
        return 0;
    }
    context = panel->context;
    if (fvm_execution_set_mode(context, options.mode, 0) != FVM_OK ||
        fvm_load_memory(context, file_window_swf, sizeof(file_window_swf)) != FVM_OK ||
        fvm_standard_install(context) != FVM_OK || prepare_device_font(context, 1) != FVM_OK ||
        fvm_swf_root(context, &root) != FVM_OK || fvm_gc_pin(context, root) != FVM_OK)
    {
        fprintf(stderr, "FileWindow: cannot load SWF or font / Ошибка загрузки SWF или шрифта\n");
        return 0;
    }
    panel->root = root;
    result = fvm_avm1_set_external_host(context, bridge, panel);
    if (result == FVM_OK)
    {
        result = fvm_movieclip_advance(context, root, 1);
    }
    if (result != FVM_OK)
    {
        fprintf(stderr, "FileWindow: first frame / первый кадр (%d)\n", (int)result);
    }
    return result == FVM_OK;
}


/* [GC:] EN: Rasterize the SWF rather than duplicating any controls in the host.
 * RU: Растеризовать SWF без повторения элементов управления в хосте. */
int fvm_file_window_poll(FVM_FileWindow *panel)
{
#ifdef FVM_HAS_IMAGE_CODECS
    if (!panel->state && !panel->dirty && !panel->authority && panel->page_rows == 24U)
    {
        preview_turn(panel);
    }
#endif
    if (!panel->state && panel->dirty)
    {
        unsigned long reclaimed = 0;
        panel->dirty = 0;
        if (fvm_gc_collect(panel->context, &reclaimed) != FVM_OK ||
            fvm_movieclip_render(panel->context, panel->root, &panel->surface) != FVM_OK ||
            SDL_UpdateTexture(panel->texture, 0, panel->surface.pixels, (int)panel->surface.stride) ||
            SDL_RenderCopy(panel->renderer, panel->texture, 0, 0))
        {
            panel->state = DISMISS;
        }
        else
        {
            SDL_RenderPresent(panel->renderer);
        }
    }
    return panel->state;
}


/* EN: Present a separate fixed-size SDL window with a host-owned title.
 * RU: Открыть отдельное окно SDL фиксированного размера с заголовком хоста. */
static int present_panel(FVM_FileWindow *panel, const char *title)
{
    panel->surface.width = PANEL_WIDTH;
    panel->surface.height = PANEL_HEIGHT;
    panel->surface.stride = PANEL_WIDTH * FVM_DESKTOP_RGBA_BYTES;
    panel->surface.pixels = (unsigned char *)calloc(PANEL_HEIGHT, panel->surface.stride);
    panel->window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        PANEL_WIDTH, PANEL_HEIGHT, SDL_WINDOW_HIDDEN);
    if (!panel->surface.pixels || !panel->window)
    {
        return 0;
    }
    panel->renderer = SDL_CreateRenderer(panel->window, -1, SDL_RENDERER_SOFTWARE);
    if (!panel->renderer)
    {
        return 0;
    }
    panel->texture = SDL_CreateTexture(panel->renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING,
        PANEL_WIDTH, PANEL_HEIGHT);
    panel->dirty = 1;
    if (!panel->texture || fvm_file_window_poll(panel))
    {
        return 0;
    }
    fvm_desktop_attach_prompt(panel->view, panel);
    SDL_ShowWindow(panel->window);
    SDL_RaiseWindow(panel->window);
    if (!SDL_IsTextInputActive())
    {
        SDL_StartTextInput();
        panel->started = 1;
    }
    return 1;
}


/* EN/RU: See file_chooser_swf.h. / См. file_chooser_swf.h. */
FVM_FileWindow *fvm_file_window_open(FVM_DesktopWindow *view, FVM_Context *caller,
    int multiple, const char *name, int save, const char *authority,
    const FVM_FileFilterSpec *filters, unsigned int count)
{
    const char *language = getenv("LANG");
    const int ru = language && !strncmp(language, "ru", 2);
    const char *title = authority ? "FlashVM: Confirm upload" : name ?
        (save ? "FlashVM: Save a file" : "FlashVM: Save a download") :
        (multiple ? "FlashVM: Select files" : "FlashVM: Select a file");
    FVM_FileWindow *panel;
    char cwd[PATH_CAP];
    if (name && (strlen(name) > FVM_FILE_NAME_BYTES || !printable(name, strlen(name)) || strpbrk(name, "/\\:")))
    {
        return 0;
    }
    panel = (FVM_FileWindow *)calloc(1, sizeof(*panel));
    if (!panel)
    {
        return 0;
    }
    panel->view = view;
    panel->page_rows = PAGE_ROWS;
    strcpy(panel->mask, "*");
    panel->multiple = multiple;
    panel->save = name && !authority;
    panel->russian = ru;
    panel->authority = authority;
    panel->suggestion = name;
    panel->filters = filters;
    panel->filter_count = count;
    panel->heading = ru ? (authority ? "Подтвердите отправку" : name ?
        (save ? "Сохранить файл" : "Сохранить загрузку") : "Выберите файл") : title;
    panel->action = authority ? (ru ? "Отправить" : "Upload") :
        name ? (ru ? "Сохранить" : "Save") : (ru ? "Открыть" : "Open");
    if (authority)
    {
        /* EN: Bound both labels to the visible confirmation. Never approve on Enter.
         * RU: Ограничить обе подписи видимой областью. Enter не разрешает отправку. */
        if (!name || strlen(authority) > 160U || strlen(name) > 160U || !printable(authority, strlen(authority)))
        {
            free(panel);
            return 0;
        }
        strcpy(panel->path, name);
        sprintf(panel->note, ru ? "Адрес: %s\nФайл: %s" : "Destination: %s\nFile: %s", authority, name);
    }
    else
    {
        browse(panel, getcwd(cwd, sizeof(cwd)) ? cwd : "/");
    }
    if (!start_movie(panel, caller) || !present_panel(panel, title))
    {
        fvm_file_window_close(panel);
        return 0;
    }
    return panel;
}


/* [GC:] EN: Enter the private SWF with two borrowed strings.
 * RU: Передать отдельному SWF две заимствованные строки. */
static FVM_Result command(FVM_FileWindow *panel, const char *key, const char *value)
{
    FVM_Value args[2], out;
    fvm_value_string(args, key);
    fvm_value_string(args + 1, value);
    return fvm_avm1_external_invoke(panel->context, "command", 2, args, &out);
}


/* EN: Require an explicit button or Alt+U for an upload.
 * RU: Для отправки требуется кнопка или Alt+U. */
static FVM_Result key_down(FVM_FileWindow *panel, const SDL_KeyboardEvent *key)
{
    SDL_Keycode code = key->keysym.sym;
    if (code == SDLK_ESCAPE)
    {
        return command(panel, "cancel", "");
    }
    if (panel->authority)
    {
        return !key->repeat && code == SDLK_u && (key->keysym.mod & KMOD_ALT) ?
            command(panel, "accept", "") : FVM_OK;
    }
    if ((code == SDLK_RETURN || code == SDLK_KP_ENTER) && !key->repeat)
    {
        return panel->edit_mask ? command(panel, "focus", "address") : command(panel, "accept", "");
    }
    if (code == SDLK_TAB)
    {
        return command(panel, "focus", panel->edit_mask ? "address" : "mask");
    }
    if (code == SDLK_BACKSPACE)
    {
        return command(panel, "back", "");
    }
    if (code == SDLK_PAGEUP || code == SDLK_PAGEDOWN || code == SDLK_HOME || code == SDLK_END ||
        code == SDLK_LEFT || code == SDLK_UP || code == SDLK_RIGHT || code == SDLK_DOWN)
    {
        const char *move = code == SDLK_PAGEUP ? "33" : code == SDLK_PAGEDOWN ? "34" :
            code == SDLK_END ? "35" : code == SDLK_HOME ? "36" : code == SDLK_LEFT ? "37" :
            code == SDLK_UP ? "38" : code == SDLK_RIGHT ? "39" : "40";
        return command(panel, "cursorKey", move);
    }
    if (key->keysym.mod & KMOD_CTRL)
    {
        if (code == SDLK_l || code == SDLK_f)
        {
            FVM_Result result = command(panel, "focus", code == SDLK_l ? "address" : "mask");
            return result == FVM_OK ? command(panel, "clear", "") : result;
        }
        if (code == SDLK_a)
        {
            return command(panel, panel->edit_mask || !panel->multiple ? "clear" : "all", "");
        }
        if (code == SDLK_v)
        {
            char *text = SDL_GetClipboardText();
            FVM_Result result = FVM_OK;
            if (text && strlen(text) < PATH_CAP && printable(text, strlen(text)))
            {
                result = command(panel, "text", text);
            }
            SDL_free(text);
            return result;
        }
    }
    return FVM_OK;
}


#include "chooser/input.inc"
