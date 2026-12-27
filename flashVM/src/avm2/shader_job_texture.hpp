/* Copyright (c) 2026 bhgv
 * [GC:] EN: Native-owned finite snapshots of managed ShaderInput objects.
 * RU: Нативные конечные снимки управляемых объектов ShaderInput.
 */
#ifndef FVM_AVM2_SHADER_JOB_TEXTURE_HPP
#define FVM_AVM2_SHADER_JOB_TEXTURE_HPP
#include "byte_array.hpp"
#include "flashvm/pbj_info.h"
#include "flashvm/pbj_sample_plan.h"
#include "../standard/bitmap_state.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Capture one declared texture into owned cells; use the optional
 * primary BitmapData override for filter execution. remaining is charged
 * only on success. No managed reference survives in cells/view.
 * RU: Снять объявленную текстуру в собственные ячейки; необязательный
 * основной BitmapData используется для фильтра. remaining уменьшается
 * только при успехе. В cells/view не сохраняются управляемые ссылки. */
FVM_Result capture_shader_texture(FVM_Object &data, const FVM_PbjParameterInfo &param,
    FVM_ExecutionWorkScope &work, size_t &remaining, fvm_detail::vector<float> &cells,
    FVM_PbjTextureView &view, const FVM_BitmapState *override_bitmap = 0);


/* EN: One detached snapshot per declared texture. No AS value or borrowed
 * BitmapData/ByteArray memory is retained during grid execution.
 * RU: Один отдельный снимок на объявленную текстуру. Во время сетки
 * не удерживаются AS-значения или заимствованная память BitmapData/ByteArray. */
class ShaderTextures
{
    struct Binding
    {
        fvm_detail::vector<float> cells;
        FVM_PbjTextureView view;

        Binding();
    };

    fvm_detail::vector<Binding> bindings_;
    FVM_PbjTextureBorder border_;
    unsigned short indices_[256]; /* EN: 1-based binding or zero; RU: индекс с 1 либо ноль. */

    ShaderTextures(const ShaderTextures &);
    ShaderTextures &operator=(const ShaderTextures &);


  public:

    ShaderTextures();


    /* [GC:] EN: Snapshot every declared texture before running the grid.
     * On success decrease limit by admitted descriptor and cell storage.
     * RU: Сделать снимки всех объявленных текстур до исполнения сетки.
     * При успехе уменьшить limit на допущенные дескрипторы и ячейки. */
    FVM_Result prepare(FVM_Object &data, const FVM_Pbj *program,
        const FVM_PbjFloatPlan *plan, FVM_ExecutionWorkScope &work, size_t &limit,
        const FVM_BitmapState *first_bitmap = 0);


    /* EN: C-plan callback; never invokes ActionScript.
     * RU: Функция C-плана; никогда не вызывает ActionScript. */
    static FVM_Result sample(void *opaque, unsigned int image_index,
        FVM_PbjTextureFilter filter, float x, float y, float *result, size_t count);
};
}
#endif
