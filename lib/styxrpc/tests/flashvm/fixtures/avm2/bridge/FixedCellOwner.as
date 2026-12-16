// Copyright (c) 2026 bhgv
// EN: Hold a wildcard Styx cell and a class-typed cell for a local worker.
// RU: Хранить ячейку Styx типа * и классовую ячейку для локального потока.
package bridge
{
    import flashvm.Ref;

    public final class FixedCellOwner
    {
        public var amount:*; // Source and peer use the same writable backing.
        public var linked:FixedCellOwner; // Class-typed shared slot. / Общий классовый слот.
        public var secondLink:FixedCellOwner; // Second edge to the same instance. / Второе ребро к тому же экземпляру.
        public var note:String; // Counted text containing NUL. / Строка с нулевым байтом.


        // EN: Check the copied value and replace the cell while the Styx session is active.
        // RU: Проверить копию значения и заменить ячейку при активной сессии Styx.
        public static function changeLink(link:Ref):Ref
        {
            var value:FixedCellOwner = link.value as FixedCellOwner;
            if (!value || value.amount !== 7)
            {
                throw "local class cell lost its typed value";
            }
            value.amount = 13;
            if (value.note !== null)
            {
                value.note = value.note.substr(0, 2);
            }
            link.value = value;
            return link;
        }
    }
}
