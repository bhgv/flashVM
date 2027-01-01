/* Copyright (c) 2026 bhgv
 * [GC:] EN: Expose native bitmap and geometry storage to AS3 and its display tree.
 * RU: Предоставить AS3 и дереву сцены нативные изображения и геометрию.
 */
#ifndef FVM_AVM2_BITMAP_HPP
#define FVM_AVM2_BITMAP_HPP
#include "names.hpp"
#include <stdint.h>

namespace fvm_avm2
{
class Activation; /* Rooted operands and normal AS3 coercion. */
class Script;     /* Active movie and execution work scope. */
struct ByteArray; /* Owner-local input buffer. */


/* EN: Classify a local BitmapData, Point or Rectangle. Return AnyType for other values.
 * RU: Распознать локальный BitmapData, Point или Rectangle. Для других значений вернуть AnyType. */
Type bitmap_value_type(FVM_Context *context, const FVM_Value &value);


/* EN: Read a supported asset property from a same-context receiver.
 * RU: Прочитать поддерживаемое свойство ресурса своего контекста. */
FVM_Result read_bitmap_value(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out);


/* EN: Return the instance or class method arity on the supported asset type, or NO_METHOD.
 * RU: Вернуть число параметров метода экземпляра или класса ресурса либо NO_METHOD. */
size_t bitmap_arity(Type type, const FVM_Value &name, bool class_side = false);


/* [GC:] EN: Clip rectangle to bitmap under script's work budget. An input
 * buffer writes from its current cursor. With null input, out receives new bytes.
 * The caller roots bitmap, rectangle and the input's owning object.
 * RU: Обрезать rectangle по bitmap с учётом бюджета script. При наличии input
 * прочитать данные от его курсора. При null записать новый буфер в out.
 * Вызывающий удерживает bitmap, rectangle и объект-владелец input. */
FVM_Result bitmap_pixels_bytes(Script &script, FVM_Object &bitmap, FVM_Object &rectangle,
                               ByteArray *input, FVM_Value &out);


/* [GC:] EN: Fill the rounded rectangle on the rooted bitmap with ARGB color.
 * Store undefined in out and request presentation after a successful fill.
 * RU: Залить округлённый rectangle цветом ARGB на удерживаемом bitmap.
 * При успешной заливке вернуть undefined в out и запросить показ кадра. */
FVM_Result bitmap_fill_rectangle(FVM_Object &bitmap, FVM_Object &rectangle, uint32_t color, FVM_Value &out);


/* [GC:] EN: Compare live rooted bitmaps under the movie work budget. Return a
 * dimension code, zero for equality, or a new transparent difference bitmap.
 * RU: Сравнить удерживаемые изображения с учётом бюджета фильма. Вернуть
 * код несовпадения размеров, ноль при равенстве или новое прозрачное изображение. */
FVM_Result compare_bitmaps(Script &script, FVM_Object &left, FVM_Object &right, FVM_Value &out);


/* [GC:] EN: Test the rooted receiver against a Point, Rectangle, Bitmap or BitmapData.
 * The supplied arguments already follow the hitTest signature. Charge scans to script.
 * RU: Проверить удерживаемый растр против Point, Rectangle, Bitmap или BitmapData.
 * Аргументы уже приведены по сигнатуре hitTest. Учесть обход пикселей в script. */
FVM_Result bitmap_hit_test(Script &script, FVM_Object &target, size_t count, const FVM_Value *args, FVM_Value &out);


/* [GC:] EN: Apply a typed dissolve to target using count rooted converted arguments.
 * Return the continuation seed and request redraw. A negative count raises TypeError.
 * RU: Выполнить растворение target по count удерживаемым приведённым аргументам.
 * Вернуть состояние продолжения и запросить перерисовку. Отрицательный счётчик выдаёт TypeError. */
FVM_Result dissolve_bitmap(FVM_Object &target, size_t count, const FVM_Value *args, FVM_Value &out);


/* EN: Round a native straight RGBA pixel through Flash Player's premultiplied bytes.
 * RU: Округлить прямой пиксель RGBA через байты с альфа-умножением Flash Player. */
void bitmap_flash_rgb(unsigned char *pixel);


/* [GC:] EN: Apply a rooted color operation to the covered pixels and request
 * presentation when it writes. The caller has converted the two arguments.
 * RU: Применить цветовое преобразование к покрытым пикселям и запросить
 * отрисовку при записи. Вызывающий уже привёл оба аргумента. */
FVM_Result transform_bitmap_colors(Script &script, FVM_Object &bitmap, FVM_Object &rectangle,
                                   FVM_Object &transform, FVM_Value &out);


/* [GC:] EN: Adapt a rooted AS3 Matrix to the shared native bitmap API. Pass null through.
 * RU: Подготовить удерживаемую Matrix AS3 для общего API изображений. Null проходит как есть. */
FVM_Result bitmap_matrix(FVM_Context *context, FVM_Value &matrix);


/* EN: Check whether name accesses the rendering state of an AS3 Bitmap node.
 * RU: Проверить, относится ли name к состоянию отрисовки узла Bitmap AS3. */
bool bitmap_display_property(const FVM_Value &name);


/* EN: Read Bitmap's source, snapping or smoothing without borrowing pixel memory.
 * RU: Прочитать источник, привязку к пикселям или сглаживание Bitmap без заимствования буфера. */
FVM_Result read_bitmap_display(FVM_Object &clip, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Return a canonical string PixelSnapping constant for the checked class key.
 * RU: Вернуть каноническую строковую константу PixelSnapping по проверенному ключу. */
FVM_Result read_pixel_snapping(FVM_Context *context, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Adapt typed asset calls without duplicating pixel algorithms.
 * RU: Связать типизированные вызовы ресурсов без дублирования алгоритмов изображений. */
class BitmapOperation
{
    Activation &frame_; /* Live AS3 receiver, operands and pending exceptions. */


    /* [GC:] EN: Projected triangle records from rooted array, RGBA and depth on
     * an isolated device. Return actual backend in out or zero without pixel changes.
     * RU: Спроецированные треугольники из удерживаемого array, цвет и глубина
     * отдельного устройства. В out вернуть путь либо ноль без изменения пикселей. */
    FVM_Result draw_mesh(FVM_Object &target, const FVM_Value &array, FVM_Value &out);

    /* [GC:] EN: Read a dense numeric row without getters. Zero length means refusal.
     * RU: Прочитать сплошную числовую строку без геттеров. Нулевая длина означает отказ. */
    FVM_Result model_row(const FVM_Value &array, unsigned long index, double *fields,
        unsigned long capacity, unsigned long &length);

    /* [GC:] EN: Read rooted joint and frame rows plus a goal and optional sample pair from argc values. Solve on the
     * owner and return the new joints in out, or false with target unchanged.
     * RU: Прочитать суставы, кадры и цель из argc значений в потоке владельца. В out выдать
     * позиции суставов или false без изменения модели target. */
    FVM_Result solve_rig(FVM_Object &target, const FVM_Value *values, size_t argc, FVM_Value &out);


    /* [GC:] EN: Replace private geometry only after all rooted inputs pass validation.
     * arrays is 1 for a new palette, 2 for static geometry or 4 with weights and palette.
     * RU: Проверить все входные корни. arrays равно 1 для новой позы, 2 для статической
     * сетки и 4 для сетки с весами и преобразованиями костей. */
    FVM_Result set_model(FVM_Object &target, const FVM_Value *values, FVM_Value &out, unsigned int arrays);

    /* [GC:] EN: Read a counted SMD triangle section and bone count from values
     * starting at UTF-16 offset on the owner thread. Return center, radius and face count in out,
     * or false without replacing the existing skin.
     * RU: Прочитать секцию треугольников SMD и число костей из values в потоке
     * владельца с позиции offset в UTF-16. Возвратить центр, радиус и число граней либо false без замены. */
    FVM_Result set_smd(FVM_Object &target, const FVM_Value *values, double offset, FVM_Value &out);

    /* [GC:] EN: Render the camera on target, return actual path in out. cpu_wire allows native fallback.
     * RU: Вывести модель target камерой camera, записать путь в out. cpu_wire разрешает каркас CPU. */
    FVM_Result draw_model(FVM_Object &target, const FVM_Value &camera, bool wire, FVM_Value &out,
        bool cpu_wire = false, bool present = false);


    /* [GC:] EN: Convert one rooted Array into a channel table for the given RGBA channel.
     * Null generates identity entries. Return any script or work failure before pixel writes.
     * RU: Преобразовать удерживаемый Array в таблицу указанного канала RGBA.
     * Для null заполнить тождественные значения. Передать ошибки до записи пикселей. */
    FVM_Result read_palette(const FVM_Value &array, unsigned int channel, uint32_t *table);


    /* [GC:] EN: Remap a clipped snapshot into target. Borrow count converted args
     * rooted by method(), and return undefined in out. Propagate conversion and budget failures.
     * RU: Отобразить таблицами обрезанный снимок в target. Заимствовать count
     * приведённых args, удерживаемых method(), и вернуть undefined в out. Передать ошибки. */
    FVM_Result palette_map(FVM_Object &target, size_t count, const FVM_Value *args, FVM_Value &out);

  public:


    /* EN: Borrow the active frame. / RU: Заимствовать активный кадр. */
    explicit BitmapOperation(Activation &frame) : frame_(frame)
    {
    }


    /* [GC:] EN: Allocate one native Bitmap, BitmapData, Point or Rectangle from a checked signature.
     * RU: Создать Bitmap, BitmapData, Point или Rectangle по проверенной сигнатуре. */
    FVM_Result construct(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Apply a typed operation to a rooted bitmap or geometry value.
     * On the class side use the retained native geometry factory in the same context.
     * RU: Выполнить типизированную операцию у удерживаемого изображения или геометрии.
     * Для статического метода использовать удерживаемую фабрику геометрии этого контекста. */
    FVM_Result method(FVM_Object &object, Type type, const FVM_Value &name, size_t count, const FVM_Value *args,
                       FVM_Value &out, bool class_side = false);


    /* [GC:] EN: Coerce and write a checked asset or Bitmap display property.
     * RU: Привести и записать проверенное свойство ресурса или Bitmap. */
    FVM_Result write(FVM_Object &object, const FVM_Value &name, const FVM_Value &value);
};


/* [GC:] EN: Build and style a Bitmap node using the current movie library and converted args.
 * RU: Создать и оформить узел Bitmap из текущего словаря фильма и приведённых args. */
FVM_Result new_bitmap_display(class Script &script, const FVM_Value *args, FVM_Value &out);


/* [GC:] EN: Construct a Bitmap in library from rooted args, including loader-created BitmapData.
 * RU: Создать Bitmap в library из удерживаемых args, включая BitmapData загрузчика. */
FVM_Result new_bitmap_display(FVM_Context *context, FVM_Object *library, const FVM_Value *args, FVM_Value &out);


/* [GC:] EN: Publish a converted rendering property on the retained Bitmap clip.
 * RU: Опубликовать приведённое свойство отрисовки в удерживаемом клипе Bitmap. */
FVM_Result write_bitmap_display(FVM_Object &clip, const FVM_Value &name, const FVM_Value &value);
}
#endif
