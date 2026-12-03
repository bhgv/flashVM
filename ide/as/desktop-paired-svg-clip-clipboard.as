// Copyright (c) 2026 bhgv
// EN: Match and copy script-bearing library entries in the receiving document.
// RU: Сопоставлять и копировать записи с кодом в принимающем документе.


// EN: Install clip metadata comparison and allocation on the private model.
// RU: Подключить к модели сравнение и выдачу метаданных клипов.
desktopSVGClipClipboard = function(model) {
    // EN: Compare linkage, source and the dimensions of the registration box.
    // RU: Сравнить ID, исходник и размеры рамки регистрации.
    model.sameClipEntry = function(a, b) {
        var left = a[4];
        var right = b[4];
        var matched = !left * !right;
        if (!!left * !!right) {
            matched = !(left[1].length - right[1].length) * !left[1].indexOf(right[1]) *
                !(left[2].length - right[2].length) * !left[2].indexOf(right[2]) *
                !(a[3][2] - b[3][2]) * !(a[3][3] - b[3][3]);
        }
        return matched;
    };


    // EN: Allocate a fresh serial for a copied clip, retaining an unused linkage.
    // RU: Выдать копии новый номер, сохранив свободный ID экспорта.
    model.copyClipInfo = function(library, source) {
        var info = model.newClipInfo(library);
        if (!model.clipLinkIndex(library, source[1])) {
            info[1] = source[1];
        }
        info[2] = source[2];
        return info;
    };
};
