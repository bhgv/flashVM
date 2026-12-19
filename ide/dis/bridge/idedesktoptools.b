# Activate one admitted toolbar release. Windows and Help presentation belong
# to the caller's sole layout process; returned drawer/focus/action are values.
# Never invoke a document command or native UI object from this pure policy call.
toolactivate(windows: array of ref Window, drawer, focus, command: int): (int, int, int)
{
    action := 0;
    if (tools->palette(command)) {
        if (drawer == command) {
            drawer = 0;
        } else {
            drawer = command;
        }
    } else if (command == Help && windows[2] != nil) {
        windows[2].hidden = !windows[2].hidden;
        drawer = 0;
        focus = 3;
        if (windows[2].hidden) {
            focus = 1;
        }
        action = Focus;
    } else {
        drawer = 0;
        action = command;
    }
    return (drawer, focus, action);
}


# EN: Dock or restore all non-parked roots without changing their normal placement.
# RU: Свернуть или восстановить все открытые корни без смены обычного размещения.
workspacevisibility(windows, containers: array of ref Window, hidden: int)
{
    for (index := 0; index < len windows; index++) {
        window := windows[index];
        if (window != nil && window.container == nil && window.hidden != Parked) {
            window.hidden = hidden;
        }
    }
    for (group := 0; group < len containers; group++) {
        root := containers[group];
        if (root != nil && root.hidden != Parked) {
            root.hidden = hidden;
        }
    }
}


# EN: Apply a bounded workspace camera command in the committed viewport coordinates.
# RU: Применить команду камеры стола в координатах подтверждённой области просмотра.
workspacecamera(request: Request, width, height, zoom, pan, scroll: int): (int, int, int, int)
{
    if (request.window == ResetScale) {
        return (Ok, 100, pan*100/zoom, scroll*100/zoom);
    }
    if (request.window == ZoomOut || request.window == ZoomIn) {
        delta := 10;
        if (request.window == ZoomOut) {
            delta = -delta;
        }
        scale := placeclamp(zoom + delta, 10, 180);
        return (Ok, scale, pan*scale/zoom, scroll*scale/zoom);
    }
    if (request.window == ResetPosition) {
        return (Ok, zoom, 0, 0);
    }
    left := request.x;
    top := request.y;
    right := request.caret;
    bottom := request.anchor;
    fieldright := width - Idetools->RightWidth;
    if (request.window != ZoomFrame || left < 80 || top < 0 ||
        right > fieldright || bottom > height || right - left < 16 || bottom - top < 16) {
        return (Invalid, zoom, pan, scroll);
    }
    horizontal := zoom * (fieldright - 96) / (right - left);
    vertical := zoom * (height - 16) / (bottom - top);
    next := placeclamp(horizontal, 10, 180);
    if (vertical < next) {
        next = placeclamp(vertical, 10, 180);
    }
    # Keep the selected table point at the new viewport center.
    # Удержать выбранную точку стола в центре новой области просмотра.
    x := (right + left)/2 - 84 - pan;
    y := (top + bottom)/2 + scroll;
    return (Ok, next, (80 + fieldright)/2 - 84 - x*next/zoom, y*next/zoom - height/2);
}
