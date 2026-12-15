// Copyright (c) 2026 bhgv
// EN: Export a package function discoverable through ApplicationDomain reflection.
// RU: Экспортировать функцию пакета, доступную через рефлексию ApplicationDomain.
package demo
{
    // EN: Return the input with a fixed offset so a reflected call can be verified.
    // RU: Вернуть вход со смещением, чтобы проверить вызов через рефлексию.
    public function peerExport(value:int):int
    {
        return value + 4;
    }
}
