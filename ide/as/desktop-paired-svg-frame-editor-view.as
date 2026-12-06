// Copyright (c) 2026 bhgv
// EN: Bind frame code to the same floating source window as MovieClip code.
// RU: Привязать код кадра к тому же плавающему редактору, что и код MovieClip.


// EN: Display the frame draft and publish the independent window and its scene status.
// RU: Показать черновик кадра и обновить независимое окно и состояние сцены.
showDesktopFrameEditor = function(editor) {
    var bound = _root.bindDesktopClipWindow(editor.frameDraft, desktopFrontWidth, desktopFrontHeight);
    var scene = _root.paintDesktopSVGScenePanel(editor);
    var shown = _root.presentDesktopEditor(false, true);
};
