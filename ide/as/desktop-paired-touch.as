// Copyright (c) 2026 bhgv
// EN: Route contact groups over the existing paired pointer channel.
// RU: Передача групп контактов по действующему каналу указателя.


// EN: Map the copied host gesture to a checked document or layout request.
// RU: Преобразовать копию жеста в проверяемый запрос документа или компоновки.
function routeDesktopTouch() {
    var gesture = hostInput.get("code");
    desktopPointerPhase = hostInput.get("phase");
    desktopPointerCode = gesture + 4;
    if (!(gesture - 6)) {
        desktopPointerCode = 11;
    }
    desktopPointerSent = _root.sendDesktopPointer();
}
