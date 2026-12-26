/* Copyright (c) 2026 bhgv
 * EN: Managed MovieClip.setMask associations and shared display/input queries.
 * RU: Управляемые связи MovieClip.setMask и общие запросы отрисовки и ввода.
 */
#ifndef FVM_MOVIECLIP_MASK_HPP
#define FVM_MOVIECLIP_MASK_HPP /* Private script-mask interface. */
#include "../core/runtime.hpp"


/* [GC:] EN: Assign or clear clip's script mask using a same-context MovieClip
 * or an AVM1 target path in args. Return undefined without changing a rejected pair.
 * RU: Назначить или снять маску clip по MovieClip того же контекста либо пути AVM1
 * из args. Вернуть undefined, сохранив прежнюю пару при отклонении. */
FVM_Result fvm_movieclip_set_mask(FVM_Context *context, FVM_Object *clip, unsigned int count, const FVM_Value *args,
    FVM_Value *out, void *);


/* [GC:] EN: Read clip's active mask, or its target when reverse is true.
 * Both endpoints must remain attached. Caller holds the native scene barrier.
 * RU: Прочитать действующую маску clip или её цель при reverse.
 * Оба узла должны оставаться в сцене. Вызывающий удерживает барьер сцены. */
FVM_Result fvm_movieclip_mask_link(FVM_Context *context, FVM_Object *clip, bool reverse, FVM_Object *&other);


/* [GC:] EN: Test the script mask at a stage point. A mask source itself is
 * excluded. Caller retains clip and its scene through geometry reads.
 * RU: Проверить точку сцены по маске скрипта. Сам источник маски исключается.
 * Вызывающий удерживает clip и его сцену на время чтения геометрии. */
FVM_Result fvm_movieclip_script_mask_hit(FVM_Context *context, FVM_Object *clip, double x, double y, bool &inside, bool spatial = false);


/* [GC:] EN: Clear clip's reciprocal mask links after native detachment.
 * RU: Очистить взаимные ссылки маски после нативного отсоединения clip. */
void fvm_movieclip_forget_mask(FVM_Object *clip);
#endif
