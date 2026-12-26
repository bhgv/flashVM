// Copyright (c) 2026 bhgv
// EN: Read help assets through the paired DisVM session.
// RU: Читать ресурсы справки через парную сессию DisVM.

desktopReferenceIndexes = [];
desktopReferenceSearch = false;
desktopReferenceQueries = false;
desktopCodeMetadataLoaded = false;
desktopCodeVersion = "";
desktopCodeExtensionRoots = "";
desktopCodeExtensionMembers = "";
desktopCodeLegacyNames = "";
desktopHelpLocations = false;


// EN: A missing, invalid or unmounted file is an empty resource.
// RU: Отсутствующий, повреждённый или несмонтированный файл даёт пустой ресурс.
desktopHelpText = function(path) {
    var text = "";
    if (hostInput.readHelpFile) {
        // EN/RU: A fixed-volume example avoids inflating the global path index.
        // Известный том примеров не увеличивает общий указатель.
        if (!path.indexOf("examples/edit/")) {
            path = "example-source/" + path;
        } else {
            if (!desktopHelpLocations) {
                desktopHelpLocations = [];
                var manifest = hostInput.readHelpFile("locations.tsv");
                if (manifest) {
                    var lines = manifest.split("\n");
                    var at = 0;
                    while (Math.max(0, lines.length - at)) {
                        var fields = lines[at].split("\t");
                        if (!(fields.length - 2)) {
                            desktopHelpLocations["@" + fields[0]] = fields[1];
                        }
                        at = at + 1;
                    }
                }
            }
            var topic = desktopHelpLocations["@" + path];
            if (topic) {
                path = topic + "/" + path;
            }
        }
        var loaded = hostInput.readHelpFile(path);
        if (loaded) {
            text = loaded;
        }
    }
    return text;
};


desktopHelpUnavailable = function(ru) {
    return ["Help files are unavailable.", "Файлы справки недоступны."][ru];
};


// EN: Decode the common external UTF-8 table format.
// RU: Декодировать общий формат файлов таблиц UTF-8.
desktopHelpRows = function(path) {
    var lines = _root.desktopHelpText(path).split("\n");
    var records = [];
    var at = 0;
    while (Math.max(0, lines.length - at)) {
        if (lines[at]) {
            var added = records.push(lines[at].split("\t"));
        }
        at = at + 1;
    }
    return records;
};


// EN: Keep classification names and the package version next to the declarations.
// RU: Хранить классификацию имён и версию поставки вместе с объявлениями.
loadDesktopCodeMetadata = function() {
    if (!desktopCodeMetadataLoaded) {
        var fields = _root.desktopHelpText("catalog/avm1-meta.txt").split("\n");
        if (!(fields.length - 3)) {
            desktopCodeExtensionRoots = fields[0];
            desktopCodeExtensionMembers = fields[1];
            desktopCodeLegacyNames = fields[2];
        }
        desktopCodeVersion = _root.desktopHelpText("version.txt").split("\n")[0];
        desktopCodeMetadataLoaded = true;
    }
};


// EN: Decode the drawing rows generated from the SVG beside the Markdown.
// RU: Декодировать строки рисунка, подготовленные из SVG рядом с Markdown.
desktopHelpFigure = function(directory, filename) {
    var text = _root.desktopHelpText(directory + filename + ".draw");
    var end = text.indexOf("\n");
    var figure = false;
    if (end + 1) {
        var size = text.substr(0, end).split("\t");
        if (!(size.length - 2) * Math.max(0, size[0] * 1) * Math.max(0, size[1] * 1)) {
            figure = [size[0] * 1, size[1] * 1, text.substr(end + 1)];
        }
    }
    return figure;
};
