/* Copyright (c) 2026 bhgv
 * EN: Apply an interface call to the existing native Ref extension.
 * RU: Применить интерфейсный вызов к существующему нативному расширению Ref.
 */
package bridge {
    import flashvm.Ref;

    public class CellChange implements ICellChange {
        // EN: Write through the lease, preserving the identity of the cell.
        // RU: Записать через аренду, сохраняя идентичность ячейки.
        public function increase(cell:Ref, delta:Number):Ref {
            cell.value = cell.value + delta;
            return cell;
        }
    }
}
