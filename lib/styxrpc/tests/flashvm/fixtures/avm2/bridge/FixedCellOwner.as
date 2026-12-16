// Copyright (c) 2026 bhgv
// EN: Declare the wildcard field exported as a live cell to DisVM.
// RU: Объявить поле типа *, передаваемое DisVM как живая ячейка.
package bridge
{
    public final class FixedCellOwner
    {
        public var amount:*; // Source and peer use the same writable backing.
    }
}
