/* Copyright (c) 2026 bhgv
 * EN: Own the debugger's last completed raster and live MovieClip tree.
 * RU: Владеть последним готовым растром и живым деревом MovieClip отладчика.
 */
#ifndef FVM_PLAYER_DEBUG_SCENE_HPP
#define FVM_PLAYER_DEBUG_SCENE_HPP
#include "debug_clip_tree.hpp"
#include "player_movie_guest.hpp"


/* EN: Commands copied from the editor to the guest owner.
 * RU: Команды, скопированные от редактора владельцу VM. */
enum FVM_DebugSceneCommand
{
    FVM_DEBUG_SCENE_SELECT = 0, /* Highlight an instance without changing the viewport. */
    FVM_DEBUG_SCENE_FOCUS = 1,  /* Isolate a subtree; zero restores the stage. */
    FVM_DEBUG_SCENE_PICK = 2    /* Focus a painted clip under a paused pointer. */
};


/* EN: One mailbox request with no managed references.
 * RU: Один запрос в очереди без управляемых ссылок. */
struct FVM_DebugSceneInput
{
    bool pending;                 /* Request has not yet been consumed. */
    FVM_DebugSceneCommand kind;   /* Select, focus or pick. */
    unsigned long id;             /* Numeric instance selected by the editor. */
    int x, y;                     /* Pixel coordinates for a pick. */
};


/* EN: Pixel bounds of an isolated clip in the stage raster.
 * RU: Границы выбранного клипа в пикселях сцены. */
struct FVM_DebugSceneBox
{
    int x, y;                  /* Top-left pixel. */
    unsigned width, height;   /* Extent, zero for an unpainted clip. */
};


/* EN: Select and present frozen paint without executing a paused VM.
 * RU: Выбирать и показывать зафиксированное изображение без исполнения VM. */
class FVM_PlayerDebugScene
{
    FVM_DebugClipTree tree_;                /* Latest live tree copied on the VM owner. */
    FVM_MovieRaster *raster_;                /* Commands of the last complete frame. */
    FVM_MovieRaster *isolated_;              /* Paint in the focused clip's parent-local space. */
    unsigned long focus_;                   /* Subtree shown alone, zero for the stage. */
    unsigned long selected_;                /* Instance outlined in the stage view. */
    FVM_Affine stage_;                      /* Viewport pixels to stage pixels for guest input. */
    FVM_DebugSceneBox box_;                  /* Last painted selection bounds in the stage raster. */
    FVM_RasterColor background_;            /* Frozen stage background. */
    fvm_detail::vector<unsigned char> probe_; /* Transparent scratch for alpha bounds. */

    /* EN: Measure visible pixels in one isolated clip.
     * RU: Измерить видимые пиксели отдельного клипа. */
    FVM_DebugSceneBox measure(const PairedMovieView &guest, unsigned long id);

    /* EN: Prepare and replace the isolated view on success. / RU: Заменить вид при успешной записи. */
    FVM_Result isolate(PairedMovieView &guest, unsigned long id);

    FVM_PlayerDebugScene(const FVM_PlayerDebugScene &);
    FVM_PlayerDebugScene &operator=(const FVM_PlayerDebugScene &);

  public:

    FVM_PlayerDebugScene();
    ~FVM_PlayerDebugScene();

    /* [GC:] EN: Capture guest's exact frame and scene. With deferred, draw
     * later on this thread. Track motion only in an unfocused whole stage.
     * RU: Записать точный кадр и сцену гостя. При deferred отрисовать позже
     * на этом потоке. Сохранять движение только для целой сцены без выделения. */
    FVM_Result capture(PairedMovieView &guest, bool deferred = false, bool track_motion = false);

    /* [GC:] EN: Refresh the raw tree. Return true when the frozen viewport needs restoring.
     * RU: Обновить нативное дерево. Вернуть true, если нужно восстановить вид сцены. */
    bool stopped(PairedMovieView &guest, bool include_scripts = true);

    /* EN: Draw the selected raster. / RU: Отрисовать выбранный растр. */
    FVM_Result draw(PairedMovieView &guest);

    /* EN: Apply a view request without entering guest actions.
     * RU: Применить команду просмотра без исполнения действий гостя. */
    FVM_Result apply(PairedMovieView &guest, const FVM_DebugSceneInput &input);

    /* EN: Translate an input pixel to the original stage raster.
     * RU: Перевести пиксель указателя в координаты исходной сцены. */
    double stage_x(double x, double y) const { return stage_.xx * x + stage_.xy * y + stage_.x0; }
    double stage_y(double x, double y) const { return stage_.yx * x + stage_.yy * y + stage_.y0; }

    /* EN: Copy scope, box and tree rows for the editor thread.
     * RU: Скопировать область, рамку и дерево в поток редактора. */
    void encode(fvm_detail::vector<char> &bytes) const;
};

#endif
