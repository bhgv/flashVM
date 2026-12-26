/* Copyright (c) 2026 bhgv
 * EN: Expose spatial matrix, perspective, plane picking and native clip pose queries.
 * RU: Предоставить пространственные матрицы, проекцию, выбор плоскости и запросы позы клипа.
 */
#ifndef FLASHVM_SCENE3D_H
#define FLASHVM_SCENE3D_H
#include "flashvm/affine.h"

/* EN: Number of binary32 entries in a column-major homogeneous matrix.
 * RU: Количество коэффициентов binary32 однородной матрицы по столбцам. */
#define FVM_SCENE3D_MATRIX_ELEMENTS 16

#ifdef __cplusplus
extern "C"
{
#endif


/* EN: Homogeneous transform, four successive columns, translation at indices 12,13,14.
 * RU: Однородное преобразование, четыре столбца подряд, перенос в индексах 12,13,14. */
typedef struct FVM_Scene3DMatrix
{
    float values[FVM_SCENE3D_MATRIX_ELEMENTS]; /* EN: Coefficients. / RU: Коэффициенты. */
} FVM_Scene3DMatrix;


/* EN: Camera coordinates in Stage pixels; the eye lies at (x,y,-focal).
 * RU: Координаты камеры в пикселях сцены; глаз находится в (x,y,-focal). */
typedef struct FVM_Scene3DCamera
{
    double x;     /* EN: Horizontal center. / RU: Горизонтальный центр. */
    double y;     /* EN: Vertical center. / RU: Вертикальный центр. */
    double focal; /* EN: Positive distance in pixels. / RU: Положительное расстояние в пикселях. */
} FVM_Scene3DCamera;


/* EN: Authored perspective settings, independent of the current surface width.
 * RU: Заданные параметры перспективы независимо от текущей ширины поверхности. */
typedef struct FVM_Scene3DProjection
{
    double field_of_view; /* EN: Horizontal degrees in (0,180). / RU: Горизонтальные градусы (0,180). */
    double center_x; /* EN: Center in Stage pixels. / RU: Центр в пикселях сцены. */
    double center_y; /* EN: Center in Stage pixels. / RU: Центр в пикселях сцены. */
} FVM_Scene3DProjection;


/* EN: Convert a finite projection and positive surface width to a camera.
 * The focal length is rounded to binary32 pixels. Invalid or nonrepresentable
 * results leave out unchanged. Context-free; no allocation or callbacks.
 * RU: Преобразовать конечную проекцию и положительную ширину в камеру.
 * Фокусное расстояние округляется до binary32 в пикселях. При неверном
 * или непредставимом результате out прежний. Без контекста и выделения. */
FVM_API FVM_Result fvm_scene3d_projection_to_camera(const FVM_Scene3DProjection *projection,
                                                     double width, FVM_Scene3DCamera *out);


/* EN: Compute the horizontal angle in degrees from positive finite width
 * and focal length. Preserve out if the angle is not in the open interval.
 * RU: Вычислить горизонтальный угол в градусах из положительных конечных
 * ширины и фокуса. Сохранить out, если угол вне открытого интервала. */
FVM_API FVM_Result fvm_scene3d_projection_from_focal(double width, double focal, double *out);


/* EN: Convert a finite 2D affine matrix to a finite homogeneous binary32 transform.
 * Return INVALID_ARGUMENT on invalid pointers or overflow; preserve out on failure.
 * No context, allocation or callback. Caller owns both objects.
 * RU: Преобразовать конечную матрицу 2D в конечную однородную матрицу binary32.
 * INVALID_ARGUMENT при неверном указателе или переполнении; при отказе out неизменен.
 * Контекст, выделение и callback не нужны. Объекты принадлежат вызывающему. */
FVM_API FVM_Result fvm_scene3d_from_affine(const FVM_Affine *affine, FVM_Scene3DMatrix *out);


/* EN: Compose parent times local, verifying finite coefficients. Inputs and out may alias.
 * INVALID_ARGUMENT preserves out. Caller owns all storage; no context, allocation or GC.
 * RU: Вычислить parent * local с проверкой конечности. Допустимо совпадение входов и out.
 * При INVALID_ARGUMENT out прежний. Память вызывающего; нет контекста, выделения или GC. */
FVM_API FVM_Result fvm_scene3d_compose(const FVM_Scene3DMatrix *parent, const FVM_Scene3DMatrix *local,
                                       FVM_Scene3DMatrix *out);


/* EN: Map source-local coordinates into target-local coordinates through their common world.
 * A singular target, invalid pointer or nonfinite coefficient returns INVALID_ARGUMENT.
 * Inputs and out can alias. Error preserves out. Context-free, allocation-free and GC-free.
 * RU: Перевести локальные координаты source в локальные target через общий мир.
 * Вырожденная цель, неверный указатель или бесконечность дают INVALID_ARGUMENT.
 * Допустимо совпадение входов и out. Ошибка сохраняет out. Без контекста, выделения и GC. */
FVM_API FVM_Result fvm_scene3d_relative(const FVM_Scene3DMatrix *source, const FVM_Scene3DMatrix *target,
                                        FVM_Scene3DMatrix *out);


/* EN: Project a local point through world and camera into distinct Stage pixel outputs.
 * Points at/behind the eye, nonfinite results and invalid pointers cause INVALID_ARGUMENT.
 * Both outputs are unchanged on error and may alias the input camera's fields.
 * Context-free and nonblocking. Does not perform clipping against stage edges.
 * RU: Спроецировать локальную точку через world и camera в разные выходные пиксели сцены.
 * Точки в глазу/за ним, нечисловые результаты и неверные указатели дают INVALID_ARGUMENT.
 * Ошибка сохраняет оба выхода; допустимо совпадение с полями камеры.
 * Без контекста и блокировки. Отсечение по краям сцены не выполняется. */
FVM_API FVM_Result fvm_scene3d_project(const FVM_Scene3DMatrix *world, const FVM_Scene3DCamera *camera,
                                       double x, double y, double z, double *out_x, double *out_y);


/* EN: Intersect a Stage ray with the transformed local plane z=0. Return local pixel x,y.
 * Invalid parameters, a collapsed plane or a hidden intersection return INVALID_ARGUMENT.
 * Distinct outputs are unchanged on failure and may alias camera fields.
 * Caller owns storage. No allocation, callback, context or GC.
 * RU: Пересечь луч сцены с преобразованной локальной плоскостью z=0. Вернуть x,y в пикселях.
 * Ошибки параметров, вырождение и скрытое пересечение дают INVALID_ARGUMENT.
 * Разные выходы неизменны при отказе и могут совпадать с полями камеры.
 * Память вызывающего. Нет выделения, callback, контекста или GC. */
FVM_API FVM_Result fvm_scene3d_unproject(const FVM_Scene3DMatrix *world, const FVM_Scene3DCamera *camera,
                                         double x, double y, double *out_x, double *out_y);



/* [GC:] EN: Copy matrix as a numeric spatial pose on a live native clip, or clear
 * it when matrix is null, detaching any previous live Matrix3D on success.
 * Owner thread only; no script callback. Invalid input
 * or allocation failure leaves the prior pose intact. This is a staged geometry
 * API: it does not change the stored affine, legacy raster or input route.
 * RU: Скопировать matrix как числовую пространственную позу нативного клипа,
 * при null удалить её. При успехе отвязать прежнюю живую Matrix3D.
 * Только поток-владелец; callback скрипта отсутствует.
 * При неверном входе или нехватке памяти прежняя поза сохраняется. Этот API
 * геометрии не меняет сохранённую affine, прежний вывод и маршрутизацию ввода. */
FVM_API FVM_Result fvm_scene3d_clip_set_pose(FVM_Context *context, FVM_Object *clip,
                                           const FVM_Scene3DMatrix *matrix);


/* [GC:] EN: Read a copied authored pose. NOT_FOUND means no explicit pose; output
 * remains unchanged on every error. Borrow the owner-local clip for this call.
 * RU: Прочитать копию пространственной позы. NOT_FOUND означает отсутствие позы;
 * при отказе выход прежний. Заимствует локальный для context клип на время вызова. */
FVM_API FVM_Result fvm_scene3d_clip_get_pose(FVM_Context *context, FVM_Object *clip,
                                           FVM_Scene3DMatrix *out);


/* [GC:] EN: Compose the real native parent chain in spatial coordinates, using an
 * authored pose when present and the existing affine matrix otherwise. Include
 * scrollRect content offsets. Write out and has_pose (0 or 1) only on success.
 * Owner thread; affine conversions may call script, so failure can carry its
 * result. Reject invalid/cyclic/overlong graphs. Neither output may overlap.
 * RU: Составить реальную цепочку родителей в пространственных координатах,
 * используя заданную позу или прежнюю affine. Учесть смещения scrollRect.
 * Записать out и has_pose (0 или 1) только при успехе. Поток-владелец; affine
 * может вызвать скрипт, результат его отказа передаётся. Неверные, циклические
 * и слишком длинные цепочки отклоняются. Выходы не должны пересекаться. */
FVM_API FVM_Result fvm_scene3d_clip_world_pose(FVM_Context *context, FVM_Object *clip,
                                             FVM_Scene3DMatrix *out, int *has_pose);


/* [GC:] EN: Select a clip's staged spatial or affine transform atomically.
 * With matrix only, copy the pose and synchronize the six XY affine coefficients
 * (no perspective) for the existing display path. With affine only, apply it
 * and clear the pose. With both null, clear the pose and preserve current affine.
 * Both nonnull is invalid. Detach the previous live Matrix3D on success.
 * No script callback; caller retains input storage.
 * Invalid data or allocation failure leaves both transforms unchanged. Owner thread.
 * RU: Атомарно выбрать поэтапное пространственное или аффинное преобразование
 * клипа. Только matrix: скопировать позу и синхронизировать шесть коэффициентов
 * XY (без перспективы) для прежнего вывода. Только affine: применить её, удалив
 * позу. Оба null: удалить позу, сохранив текущую affine. Оба не null — ошибка.
 * При успехе отвязать прежнюю живую Matrix3D. Нет callback скрипта;
 * входы принадлежат вызывающему. При неверных данных
 * или нехватке памяти обе матрицы неизменны. Только поток-владелец. */
FVM_API FVM_Result fvm_scene3d_clip_set_transform(FVM_Context *context, FVM_Object *clip,
                                                const FVM_Affine *affine,
                                                const FVM_Scene3DMatrix *matrix);


/* [GC:] EN: Copy local matrix/pose, authored scalar state and color atomically.
 * The destination gets an independent matrix, or returns to affine if the
 * source is 2D. Preserve the destination projection and display-list identity.
 * Source getters can run script before the transaction. Self-copy is a no-op.
 * Owner thread; invalid values, getter errors and allocation failure preserve
 * the destination's transform, excluding explicit source callback side effects.
 * RU: Атомарно скопировать локальную матрицу/позу, заданное состояние
 * скалярных свойств и цвет. Цель получает отдельную матрицу либо возвращается
 * к affine при 2D-источнике. Камера и идентичность узла цели сохраняются.
 * Геттеры источника могут вызвать скрипт до транзакции. Копия в себя — no-op.
 * Поток-владелец; неверные значения, ошибки геттеров и нехватка памяти
 * сохраняют Transform цели, кроме явных побочных эффектов callback. */
FVM_API FVM_Result fvm_scene3d_clip_copy_transform(FVM_Context *context, FVM_Object *destination,
                                                  FVM_Object *source);


/* [GC:] EN: Bind the existing context-owned Matrix3D to clip, updating its XY
 * affine fallback. FVM_ERROR means another clip already owns matrix; invalid
 * types, nonfinite coefficients or foreign context return INVALID_ARGUMENT.
 * Rebinding the same matrix to its clip is allowed. On failure nothing changes.
 * Both edges are traced, not pins. Owner thread only; no script callback.
 * RU: Привязать существующую Matrix3D контекста к clip, обновив affine XY.
 * FVM_ERROR — матрица уже принадлежит другому клипу; неверно заданный тип,
 * бесконечность или чужой контекст — INVALID_ARGUMENT. Повторная привязка
 * к своему клипу допустима. При отказе ничего не изменяется. Обе ссылки
 * трассируемые, не pin. Только поток-владелец; нет callback скрипта. */
FVM_API FVM_Result fvm_scene3d_clip_bind_matrix3d(FVM_Context *context, FVM_Object *clip,
                                                FVM_Object *matrix);


/* [GC:] EN: Borrow a clip's unique live Matrix3D, activating a private numeric
 * pose on first access without changing its affine. NOT_FOUND if no pose;
 * out remains unchanged on error. Root/pin before retaining across GC; owner thread.
 * RU: Заимствовать единственную живую Matrix3D клипа, при первом чтении
 * активировать числовую позу без изменения affine. NOT_FOUND при отсутствии;
 * out неизменен при ошибке. Удерживать корень/pin при сохранении через GC;
 * только поток-владелец. */
FVM_API FVM_Result fvm_scene3d_clip_get_matrix3d(FVM_Context *context, FVM_Object *clip,
                                                FVM_Object **out);


/* [GC:] EN: Copy all coefficients into matrix. For an attached matrix, require
 * finite values and atomically update its owner's XY affine, then request redraw.
 * Detached Matrix3D may retain IEEE NaN/Inf. Invalid inputs or allocation failure
 * preserve all coefficients and display state. Caller owns values; owner thread.
 * RU: Копировать все коэффициенты в matrix. Для привязанной матрицы требовать
 * конечные значения, атомарно обновить affine XY владельца и запросить вывод.
 * Отдельная Matrix3D допускает IEEE NaN/Inf. Ошибка входа или выделения
 * сохраняет коэффициенты и состояние сцены. values принадлежит вызывающему;
 * только поток-владелец. */
FVM_API FVM_Result fvm_scene3d_matrix3d_set(FVM_Context *context, FVM_Object *matrix,
                                           const FVM_Scene3DMatrix *values);


/* EN: Select one of the three spatial translation coordinates in pixels.
 * RU: Выбрать одну из трёх координат пространственного переноса в пикселях. */
typedef enum FVM_Scene3DAxis
{
    FVM_SCENE3D_AXIS_X = 0,
    FVM_SCENE3D_AXIS_Y = 1,
    FVM_SCENE3D_AXIS_Z = 2,
    FVM_SCENE3D_AXIS_COUNT = 3
} FVM_Scene3DAxis;


/* [GC:] EN: Read one authored local translation coordinate (binary32 pixels).
 * For a wholly affine local clip, X/Y return NOT_FOUND (out unchanged), Z
 * returns zero without promoting the clip. Owner thread; no script callback.
 * RU: Прочитать координату локального переноса (binary32, пиксели).
 * Для локального 2D-клипа X/Y дают NOT_FOUND (out прежний), Z — ноль
 * без перевода клипа в 3D. Поток-владелец; нет callback скрипта. */
FVM_API FVM_Result fvm_scene3d_clip_get_translation(FVM_Context *context, FVM_Object *clip,
                                                   unsigned int axis, double *out);


/* [GC:] EN: Update one local translation in the existing pose, preserving
 * Matrix3D identity and all other coefficients. If no pose, X/Y return
 * NOT_FOUND to the legacy affine path; Z (including zero) promotes current
 * affine. Inputs must be finite representable binary32 for spatial writes.
 * Atomically publish pose and XY fallback, request redraw on success. A
 * promotion can invoke affine property conversion callbacks before commit.
 * RU: Изменить локальный перенос в текущей позе, сохранив идентичность
 * Matrix3D и остальные коэффициенты. Без позы X/Y дают NOT_FOUND для
 * прежнего affine-пути; Z, в том числе нулевой, переводит текущую affine
 * в 3D. Для пространственной записи нужны конечные числа binary32.
 * Атомарно опубликовать позу и XY, при успехе запросить вывод. При переводе
 * в 3D возможны callback приведения affine до публикации. */
FVM_API FVM_Result fvm_scene3d_clip_set_translation(FVM_Context *context, FVM_Object *clip,
                                                   unsigned int axis, double value);


/* [GC:] EN: Read signed local scale (1 = 100%). An affine-only clip returns
 * NOT_FOUND for X/Y, 1 for Z; out is unchanged on error. No promotion.
 * RU: Прочитать локальный масштаб со знаком (1 = 100%). Для 2D-клипа
 * X/Y дают NOT_FOUND, Z — 1; при ошибке out прежний. Без перевода в 3D. */
FVM_API FVM_Result fvm_scene3d_clip_get_scale(FVM_Context *context, FVM_Object *clip,
                                             unsigned int axis, double *out);


/* [GC:] EN: Set finite binary32 scale, preserving live matrix, other columns
 * and shear directions. Z promotes affine even at 1; X/Y return NOT_FOUND
 * for affine-only clips. Atomic XY and pose update, owner thread.
 * RU: Задать конечный масштаб binary32, сохранив живую матрицу, другие
 * столбцы и направления сдвига осей. Z переводит affine даже при 1;
 * X/Y дают NOT_FOUND для 2D. Атомарное обновление XY и позы; поток-владелец. */
FVM_API FVM_Result fvm_scene3d_clip_set_scale(FVM_Context *context, FVM_Object *clip,
                                             unsigned int axis, double value);


/* [GC:] EN: Read local Euler XYZ degrees in [-180,180]. For affine-only
 * clips X/Y return 0, Z returns NOT_FOUND (legacy 2D rotation).
 * RU: Прочитать локальные углы Эйлера XYZ в градусах [-180,180].
 * Для 2D-клипов X/Y дают 0, Z — NOT_FOUND (прежний поворот 2D). */
FVM_API FVM_Result fvm_scene3d_clip_get_rotation(FVM_Context *context, FVM_Object *clip,
                                                unsigned int axis, double *out);


/* [GC:] EN: Set one finite angle, normalized in degrees; use Rz*Ry*Rx
 * with the retained signed scales and shear. X/Y promote affine even at 0,
 * Z returns NOT_FOUND for affine-only clips. Atomic, owner thread.
 * RU: Задать один конечный угол с нормированием градусов; использовать
 * Rz*Ry*Rx с сохранёнными масштабами со знаком и сдвигом осей. X/Y
 * переводят affine даже при 0, Z даёт NOT_FOUND для 2D. Атомарно,
 * поток-владелец. */
FVM_API FVM_Result fvm_scene3d_clip_set_rotation(FVM_Context *context, FVM_Object *clip,
                                                unsigned int axis, double value);


/* [GC:] EN: Read copied local projection and current positive surface width.
 * Stage/root always have a default; an ordinary clip without explicit settings
 * returns NOT_FOUND. Distinct outputs are unchanged on failure. Owner thread.
 * RU: Прочитать копию локальной проекции и текущую положительную ширину.
 * Stage/корень имеют значения по умолчанию; обычный клип без заданных
 * параметров даёт NOT_FOUND. Раздельные выходы неизменны при отказе. */
FVM_API FVM_Result fvm_scene3d_clip_get_projection(FVM_Context *context, FVM_Object *clip,
                                                   FVM_Scene3DProjection *out, double *width);


/* [GC:] EN: Copy local authored projection; NULL clears ordinary clips and
 * restores the implicit default for Stage/root. Validate before publication
 * and request redraw on success. Caller retains clip; no script callback.
 * RU: Скопировать локальную проекцию; NULL удаляет её у обычного клипа и
 * возвращает неявное значение Stage/корня. Проверить до публикации и при
 * успехе запросить вывод. Вызывающий удерживает клип; без callback скрипта. */
FVM_API FVM_Result fvm_scene3d_clip_set_projection(FVM_Context *context, FVM_Object *clip,
                                                   const FVM_Scene3DProjection *projection);


/* [GC:] EN: Resolve the nearest local projection along the native parent
 * chain, including the clip itself. Return only numeric settings and width;
 * no change of coordinate system, projection, or clipping. NOT_FOUND for
 * a detached chain without camera. Invalid traversal preserves both outputs.
 * RU: Найти ближайшую локальную проекцию по нативной цепочке родителей,
 * включая сам клип. Только числовые параметры и ширина, без смены системы
 * координат, проекции и отсечения. NOT_FOUND для отдельной цепочки без камеры.
 * При неверном обходе оба выхода прежние. */
FVM_API FVM_Result fvm_scene3d_clip_resolve_projection(FVM_Context *context, FVM_Object *clip,
                                                       FVM_Scene3DProjection *out, double *width);



/* [GC:] EN: Snapshot a clip's visual world matrix and nearest camera in stage
 * pixel coordinates. With require_pose=1, NOT_FOUND denotes a wholly affine
 * chain (no guest getters are called on that path). With require_pose=0, also
 * prepare an affine chain for an explicitly three-dimensional point. A detached
 * chain without camera uses the default authored extent and field of view.
 * Both outputs are caller-owned, nonoverlapping and unchanged on failure.
 * No pose promotion, clipping or allocation of a script-visible object.
 * Owner thread; affine coercions may execute guest code during traversal.
 * RU: Скопировать мировую матрицу вывода клипа и ближайшую камеру в пикселях
 * сцены. require_pose=1: NOT_FOUND означает полностью 2D-цепочку (без вызова
 * гостевых геттеров на этом пути). require_pose=0: подготовить также 2D-цепочку
 * для явно трёхмерной точки. Отдельная цепочка без камеры получает значения
 * по умолчанию для заданного размера сцены и угла обзора.
 * Выходы принадлежат вызывающему, не пересекаются и неизменны при отказе.
 * Нет перевода позы в 3D, отсечения или создания видимого скрипту объекта.
 * Поток-владелец; при обходе приведение affine может вызвать гостевой код. */
FVM_API FVM_Result fvm_scene3d_clip_projection_state(FVM_Context *context, FVM_Object *clip,
                                                   int require_pose, FVM_Scene3DMatrix *world,
                                                   FVM_Scene3DCamera *camera);

/* [GC:] EN: Compute the visual source-to-target transform using both live world
 * poses, including scrollRect origins. Write out and source_has_pose (0 or 1)
 * only on success. A singular target, invalid graph or foreign clip fails.
 * Caller owns nonoverlapping outputs, owner thread; affine coercions may call
 * script. The result excludes camera projection, and may describe a 2D tree.
 * RU: Вычислить матрицу вывода из source в target по живым мировым позам, включая
 * начала scrollRect. Записать out и source_has_pose (0 или 1) лишь при успехе.
 * Вырожденная цель, неверное дерево или чужой клип дают отказ. Непересекающиеся
 * выходы принадлежат вызывающему; поток-владелец; affine может вызывать скрипт.
 * Результат исключает проекцию камеры и может описывать дерево 2D. */
FVM_API FVM_Result fvm_scene3d_clip_relative_pose(FVM_Context *context, FVM_Object *source,
                                                FVM_Object *target, FVM_Scene3DMatrix *out,
                                                int *source_has_pose);


/* EN: Prepared projection of the local z=0 plane. Each row is an affine
 * polynomial in local pixels (x coefficient, y coefficient, constant).
 * Stage coordinates are x_numerator/(w+scaled_z), y_numerator/(w+scaled_z).
 * Initialize with fvm_scene3d_plane_prepare; do not modify coefficients.
 * RU: Подготовленная проекция локальной плоскости z=0. Каждая строка —
 * аффинный полином локальных пикселей (коэффициент x, y, константа).
 * Координаты сцены: x_numerator/(w+scaled_z), y_numerator/(w+scaled_z).
 * Инициализировать через fvm_scene3d_plane_prepare; не менять коэффициенты. */
typedef struct FVM_Scene3DPlane
{
    double x_numerator[3]; /* EN: Stage X numerator. / RU: Числитель X сцены. */
    double y_numerator[3]; /* EN: Stage Y numerator. / RU: Числитель Y сцены. */
    double scaled_z[3];    /* EN: Homogeneous Z / focal. / RU: Однородная Z / фокус. */
    double w[3];           /* EN: Homogeneous W. / RU: Однородная W. */
} FVM_Scene3DPlane;


/* EN: Prepare the plane from finite world and camera snapshots. Reject a
 * collapsed projection (including a plane through the eye). A collapsed
 * local Z axis is allowed. Output is unchanged on INVALID_ARGUMENT.
 * RU: Подготовить плоскость по конечным копиям world и camera. Исключить
 * вырожденную проекцию (в т.ч. плоскость через глаз). Сжатая локальная ось
 * Z допустима. При INVALID_ARGUMENT выход неизменен. */
FVM_API FVM_Result fvm_scene3d_plane_prepare(const FVM_Scene3DMatrix *world,
                                               const FVM_Scene3DCamera *camera,
                                               FVM_Scene3DPlane *out);


/* EN: Project local (x,y) on a prepared plane to Stage pixels. Reject
 * nonfinite values and points at/behind or numerically too close to the eye.
 * Distinct outputs are unchanged on error. No context or allocation.
 * RU: Спроецировать локальные (x,y) подготовленной плоскости в пиксели сцены.
 * Исключить бесконечности, точки в глазу/за ним и численно слишком близкие.
 * Разные выходы неизменны при отказе. Нет контекста и выделения. */
FVM_API FVM_Result fvm_scene3d_plane_project(const FVM_Scene3DPlane *plane, double x, double y,
                                               double *out_x, double *out_y);


/* EN: Invert a Stage ray into the prepared local plane. Reject parallel,
 * nonfinite or hidden intersections. Distinct outputs unchanged on error.
 * Context-free; no allocation, callbacks or GC.
 * RU: Пересечь луч сцены с подготовленной локальной плоскостью. Исключить
 * параллельность, нечисловое или скрытое пересечение. При отказе разные
 * выходы неизменны. Нет контекста, выделения, callback или GC. */
FVM_API FVM_Result fvm_scene3d_plane_unproject(const FVM_Scene3DPlane *plane, double x, double y,
                                                 double *out_x, double *out_y);


/* EN: Bound the projection of a closed local rectangle in Stage pixels.
 * A rectangle entirely in front of the eye has extrema at its four corners.
 * NOT_FOUND means every corner is at/behind the eye. INVALID_ARGUMENT
 * denotes malformed input, eye crossing, numerical uncertainty or overflow.
 * This is not viewport clipping or a shape/stroke bound. Degenerate input
 * rectangles are allowed; input and output may alias. Error preserves out.
 * RU: Найти границы проекции замкнутого локального прямоугольника в пикселях
 * сцены. Полностью видимый прямоугольник имеет экстремумы в четырёх углах.
 * NOT_FOUND — все углы на уровне глаза или за ним. INVALID_ARGUMENT —
 * неверный вход, пересечение глаза, численная неопределённость либо переполнение.
 * Это не отсечение экраном и не границы фигуры/обводки. Вырожденные
 * прямоугольники допустимы; вход и выход могут совпадать. При отказе out прежний. */
FVM_API FVM_Result fvm_scene3d_plane_bounds(const FVM_Scene3DPlane *plane,
                                              const FVM_PathBounds *local, FVM_PathBounds *out);


/* [GC:] EN: Test painted native clip geometry at finite Stage pixels using
 * projected local planes where the ancestry has a spatial pose. Preserve
 * the legacy 2D path, apply script/timeline masks and clip viewports.
 * Store 0 or 1 only on success. A collapsed or hidden local plane misses,
 * but separately transformed descendants may still hit. Owner thread;
 * ordinary scene property reads may run script. See the reference for
 * screen-dependent stroke, Scale9 and raster limitations.
 * RU: Проверить геометрию нативного клипа в конечных пикселях сцены,
 * используя проекции локальных плоскостей при пространственной позе предков.
 * Сохранить 2D-путь, учесть маски скрипта/таймлайна и области клипов.
 * Записать 0 или 1 только при успехе. Вырожденная или скрытая плоскость
 * промахивается, но отдельно преобразованные потомки могут попасть.
 * Поток-владелец; чтения свойств могут запускать скрипт. См. ограничения
 * экранозависимой обводки, Scale9 и растеризации в справке. */
FVM_API FVM_Result fvm_scene3d_clip_hit_shape(FVM_Context *context, FVM_Object *clip,
                                               double x, double y, int *out);


/* EN: Project the local z=0 rectangle directly through a finite world/camera,
 * including edge-on or collapsed visible geometry. This forward-only bound
 * does not require invertibility. Visibility and result policy match
 * fvm_scene3d_plane_bounds (including NOT_FOUND for all corners behind).
 * RU: Спроецировать локальный прямоугольник z=0 через конечные world/camera,
 * включая видимую геометрию с ребра или вырожденную. Для прямого запроса
 * обратимость не нужна. Видимость и результаты как у fvm_scene3d_plane_bounds
 * (в т.ч. NOT_FOUND при всех углах за глазом). */
FVM_API FVM_Result fvm_scene3d_project_bounds(const FVM_Scene3DMatrix *world,
                                               const FVM_Scene3DCamera *camera,
                                               const FVM_PathBounds *local, FVM_PathBounds *out);


/* [GC:] EN: Enclose a clip and descendants in Stage pixels, projecting each
 * authored spatial plane's local rectangle separately. stroke=0 excludes
 * width; stroke=1 includes the local stroke envelope. A wholly affine chain
 * retains the existing numeric path. Publish zero bounds and has_geometry=0
 * when empty or wholly hidden. Crossing the eye has no reliable finite
 * unclipped extent and fails. Outputs caller-owned, nonoverlapping, unchanged
 * on error. Owner thread; ordinary scene property reads may call script.
 * RU: Получить границы клипа и потомков в пикселях сцены, проецируя локальные
 * прямоугольники каждой пространственной плоскости отдельно. stroke=0
 * исключает толщину, stroke=1 включает локальный прямоугольник обводки.
 * Полностью 2D-цепочка сохраняет прежний числовой путь. При отсутствии
 * или полном скрытии записать нулевые границы и has_geometry=0.
 * При пересечении глаза надёжного конечного размера без отсечения нет —
 * отказ. Непересекающиеся выходы вызывающего неизменны при ошибке.
 * Поток-владелец; чтения свойств могут вызвать скрипт. */
FVM_API FVM_Result fvm_scene3d_clip_stage_bounds(FVM_Context *context, FVM_Object *clip, int stroke,
                                                 FVM_PathBounds *out, int *has_geometry);

/* EN: A convex rectangle clipped by five half-planes has at most nine vertices.
 * RU: У выпуклого прямоугольника после отсечения пятью полуплоскостями не более девяти вершин. */
#define FVM_SCENE3D_CLIPPED_RECT_MAX_VERTICES 9

typedef struct FVM_Scene3DClipVertex
{
    double local_x, local_y; /* EN: Local plane pixels. / RU: Пиксели локальной плоскости. */
    double stage_x, stage_y; /* EN: Logical Stage pixels. / RU: Пиксели сцены. */
    double depth; /* EN: Homogeneous W + Z/focal. / RU: Однородная глубина W + Z/фокус. */
} FVM_Scene3DClipVertex;


typedef struct FVM_Scene3DClippedRect
{
    unsigned int count; /* EN: Zero for empty geometry. / RU: Ноль для пустой геометрии. */
    FVM_Scene3DClipVertex vertices[FVM_SCENE3D_CLIPPED_RECT_MAX_VERTICES];
} FVM_Scene3DClippedRect;


/* EN: Clip a local z=0 rectangle against depth >= near_depth and a finite
 * Stage viewport before division. near_depth is positive homogeneous depth.
 * Viewport bounds are closed and must have positive width/height. Preserve
 * winding in local coordinates; collapsed output can have fewer than three
 * vertices or zero projected area. Empty is FVM_OK with count=0. Invalid
 * inputs or numerically unsafe intersections preserve out. No allocation.
 * RU: Отсечь локальный прямоугольник z=0 по depth >= near_depth и конечной
 * области сцены до деления. near_depth — положительная однородная глубина.
 * Границы viewport замкнуты, ширина/высота положительны. Сохранить обход
 * в локальных координатах; у вырожденного выхода может быть менее трёх
 * вершин или нулевая площадь проекции. Пусто: FVM_OK, count=0. Неверные
 * параметры или численно ненадёжное пересечение сохраняют out. Без выделения. */
FVM_API FVM_Result fvm_scene3d_clip_rect(const FVM_Scene3DMatrix *world,
                                         const FVM_Scene3DCamera *camera,
                                         const FVM_PathBounds *local,
                                         const FVM_PathBounds *viewport, double near_depth,
                                         FVM_Scene3DClippedRect *out);


/* EN: Test the clip's own painted paths and local viewport, not descendants
 * or external masks. The native input traversal applies masks separately
 * and selects targets in painter order. Same result/owner rules as hit_shape.
 * RU: Проверить собственные контуры клипа и его локальную область, без
 * потомков и внешних масок. Обход ввода применяет маски отдельно и выбирает
 * цели в порядке отрисовки. Результат и владение как у hit_shape. */
FVM_API FVM_Result fvm_scene3d_clip_hit_own_shape(FVM_Context *context, FVM_Object *clip,
                                                   double x, double y, int *out);


/* EN: Convert a finite Stage point to the clip's local z=0 plane. Preserve
 * the legacy double affine calculation for a flat chain. FVM_NOT_FOUND
 * for a hidden, collapsed or numerically undefined inverse; other errors
 * propagate. Outputs are distinct, writable and unchanged on errors.
 * RU: Преобразовать конечную точку сцены в плоскость клипа z=0. Для плоской
 * цепочки сохранить прежний double affine-расчёт. FVM_NOT_FOUND при скрытом,
 * вырожденном или численно ненадёжном обратном луче; прочие ошибки передаются.
 * Разные доступные выходы неизменны при отказе. */
FVM_API FVM_Result fvm_scene3d_clip_stage_to_local(FVM_Context *context, FVM_Object *clip,
                                                   double x, double y, double *out_x, double *out_y);


/* EN: Bound adaptive subdivision and contour clipping work per call.
 * RU: Ограничить работу адаптивного разбиения и отсечения контуров за вызов. */
#define FVM_SCENE3D_PROJECTED_PATH_MAX_WORK 262144UL

/* EN: Project and clip a filled vector path to a new device-space path.
 * Straight edges and clipping use homogeneous inequalities; curves are
 * adaptively flattened before division. viewport is a finite closed
 * rectangle within the FVM_Path coordinate limits; near_depth and tolerance
 * are strictly positive. max_work (1..MAX_WORK) bounds all subdivision and
 * clipping work. Open contours are implicitly closed; preserve their order
 * and winding, so the caller still selects the fill rule. Zero visible
 * area can return an empty path. FVM_UNSUPPORTED on exhausted work or
 * subdivision precision, invalid arguments/numeric failures are errors.
 * On success the caller owns *out and must destroy it; errors preserve out.
 * This is a fill path, not a projected stroke centerline or a texture.
 * RU: Спроецировать и отсечь контуры заливки в новый путь сцены.
 * Прямые и отсечение используют однородные неравенства; кривые адаптивно
 * разбиваются до деления. viewport — конечный замкнутый прямоугольник
 * в пределах координат FVM_Path; near_depth и tolerance положительны.
 * max_work (1..MAX_WORK) ограничивает разбиение и отсечение. Открытые
 * контуры замыкаются; порядок и обход сохраняются для правила заливки.
 * Нулевая видимая площадь может дать пустой путь. FVM_UNSUPPORTED при
 * исчерпании работы/точности разбиения; ошибки параметров/чисел — отказ.
 * При успехе вызывающий владеет *out и освобождает его; при отказе out
 * прежний. Это заливка, не осевая линия пространственной обводки и не текстура. */
FVM_API FVM_Result fvm_scene3d_project_fill_path(const FVM_Scene3DMatrix *world,
                                                 const FVM_Scene3DCamera *camera,
                                                 const FVM_Path *local, const FVM_PathBounds *viewport,
                                                 double near_depth, double tolerance,
                                                 unsigned long max_work, FVM_Path **out);


/* EN: As project_fill_path, but apply the finite post-projection affine
 * transform before clipping, flattening and dividing. Viewport and tolerance
 * are device units, not Stage units. No inverse of the affine is required.
 * Outputs and ownership follow project_fill_path.
 * RU: Аналог project_fill_path с конечным affine после перспективной
 * проекции, но до отсечения, разбиения и деления. Viewport и tolerance —
 * в единицах устройства, а не сцены. Обратная affine не требуется.
 * Выходы и владение — как у project_fill_path. */
FVM_API FVM_Result fvm_scene3d_project_fill_path_device(const FVM_Scene3DMatrix *world,
                                                         const FVM_Scene3DCamera *camera,
                                                         const FVM_Affine *stage_to_device,
                                                         const FVM_Path *local,
                                                         const FVM_PathBounds *viewport,
                                                         double near_depth, double tolerance,
                                                         unsigned long max_work, FVM_Path **out);


/* EN: Project and clip a borrowed open or closed centerline into device pixels.
 * Use the same homogeneous near depth, viewport, curve tolerance and work
 * budget as project_fill_path_device. Only explicit wholly visible closed
 * contours stay closed. Clipped chains are separate MOVE/LINE subpaths; no
 * boundary edges. Success owns *out (possibly empty); errors preserve *out.
 * Context-free; no script or GC. Caller may pad viewport for a later stroke.
 * RU: Проецировать и отсечь заимствованную открытую или замкнутую ось.
 * Глубина, viewport, допуск кривых и бюджет как у project_fill_path_device.
 * Только явно замкнутые полностью видимые контуры остаются замкнутыми.
 * Отсечённые цепочки — отдельные MOVE/LINE; без граничных рёбер.
 * При успехе *out принадлежит вызывающему (может быть пуст), при ошибке
 * неизменен. Нет контекста, скрипта и GC. Viewport можно расширить под обводку. */
FVM_API FVM_Result fvm_scene3d_project_centerline_device(const FVM_Scene3DMatrix *world,
    const FVM_Scene3DCamera *camera, const FVM_Affine *stage_to_device,
    const FVM_Path *local, const FVM_PathBounds *viewport, double near_depth,
    double tolerance, unsigned long max_work, FVM_Path **out);

/* EN: Project and expand a positive-width device pen, padding viewport
 * by its maximum cap/join extent. Uses fixed FlashVM raster policies:
 * near depth 1e-6, projected curve tolerance 1/8, coverage tolerance 1/32,
 * standard bounded work for both operations. Width 1 represents hairline.
 * Selectors and limits as fvm_path_stroke_outline. Device viewport must
 * admit finite padded coordinates. Output owned on success, unchanged on
 * error; no context or script. Fill nonzero, never stroke again.
 * RU: Спроецировать и развернуть экранное перо положительной ширины,
 * расширив viewport на максимальный вылет торца/стыка. Политики FlashVM:
 * near depth 1e-6, допуски 1/8 для проекции и 1/32 для покрытия,
 * стандартные бюджеты обеих операций. Ширина 1 для hairline.
 * Селекторы и пределы как у fvm_path_stroke_outline. Расширенные координаты
 * viewport конечны. При успехе путь собственный, при ошибке out неизменен.
 * Нет контекста и скрипта. Заливать nonzero, не обводить повторно. */
FVM_API FVM_Result fvm_scene3d_screen_stroke_outline_device(const FVM_Scene3DMatrix *world,
    const FVM_Scene3DCamera *camera, const FVM_Affine *stage_to_device,
    const FVM_Path *local, const FVM_PathBounds *viewport, double width,
    unsigned start_cap, unsigned end_cap, unsigned join, double miter_limit, FVM_Path **out);


/* [GC:] EN: Snapshot clip relative to a retained drawing root. Root must be
 * clip or its ancestor; ignore root pose and ancestors but retain root scroll
 * origin, and compose descendant visual poses without inverting the root.
 * Nearest camera within the subtree (including root), otherwise default camera.
 * require_pose=1 returns NOT_FOUND for no descendant spatial pose; 0 also
 * permits flat chains. Outputs unchanged on failure, owner thread; same
 * ownership and callback contract as fvm_scene3d_clip_projection_state.
 * RU: Скопировать позу clip относительно удерживаемого корня рисования.
 * root — clip или предок; исключить его позу и внешних предков, сохранив
 * scroll origin. Композиция поз потомков без обращения матрицы корня.
 * Ближайшая камера в поддереве (включая root), иначе камера по умолчанию.
 * require_pose=1: NOT_FOUND без пространственной позы потомка; 0 допускает 2D.
 * Выходы неизменны при отказе; контракт владения, потока и callback как у
 * fvm_scene3d_clip_projection_state. */
FVM_API FVM_Result fvm_scene3d_clip_subtree_projection_state(FVM_Context *context, FVM_Object *clip,
    FVM_Object *root, int require_pose, FVM_Scene3DMatrix *world, FVM_Scene3DCamera *camera);

#ifdef __cplusplus
}
#endif
#endif
