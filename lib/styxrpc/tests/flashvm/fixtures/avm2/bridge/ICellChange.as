/* Copyright (c) 2026 bhgv
 * EN: Type a mutation that retains a live FlashVM reference.
 * RU: Типизировать операцию, сохраняющую живую ссылку FlashVM.
 */
package bridge {
    import flashvm.Ref;

    public interface ICellChange {
        // EN: Update the original cell and return its lease.
        // RU: Обновить исходную ячейку и вернуть её аренду.
        function increase(cell:Ref, delta:Number):Ref;
    }
}
