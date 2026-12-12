// Copyright (c) 2026 bhgv
// EN: Keep the worker's third alias in a package slot.
// RU: Хранить третью ссылку потока в слоте пакета.
package bridge
{
    import flashvm.Ref;

    public var bridgeLease:Ref; // Assigned by StaticCellRelay before the worker starts.
}
