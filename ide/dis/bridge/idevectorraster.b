# Copyright (c) 2026 bhgv
# EN: Preserve raster leaves in the exposure's painter order and serialize their placements.
# RU: Сохранять растры по порядку отрисовки экспозиции и передавать их размещения.


# EN: Build one projected quad using the image's existing registration.
# RU: Построить рамку в координатах кадра из имеющейся привязки изображения.
scrubraster(sys: Sys, asset: ref ScrubAsset, slot: int, matrix: SvgMatrix): ref Shape
{
    quad := array[] of {Node(Move, 0, 0, 0, 0, 0, 0),
        Node(Segment, asset.width, 0, 0, 0, 0, 0),
        Node(Segment, asset.width, asset.height, 0, 0, 0, 0),
        Node(Segment, 0, asset.height, 0, 0, 0, 0),
        Node(Close, 0, 0, 0, 0, 0, 0)};
    art := ref Shape(0, 0, 1, quad, nil, 0, nil, "", nil, nil);
    art = scrubtransform(art, matrix, "");
    affine := sys->sprint("%.10g %.10g %.10g %.10g %.10g %.10g",
        matrix.a, matrix.b, matrix.c, matrix.d, matrix.x, matrix.y);
    art.raster = ref Raster(slot, asset.format, asset.bitmap, asset.width, asset.height, affine);
    return art;
}


# EN: Write only authored embedded bytes and the projected affine transform to the SVG cover.
# RU: Записать в обложку SVG исходный встроенный растр и его преобразование.
rasterimage(raster: ref Raster): string
{
    return "  <image width=\"" + string raster.width + "\" height=\"" + string raster.height +
        "\" transform=\"matrix(" + raster.matrix + ")\" href=\"data:image/" + raster.format +
        ";base64," + raster.bytes + "\"/>\n";
}


# EN: Wrap a complete vector stream with raster definitions and indexed placements.
# RU: Добавить к полному потоку контуров растровые определения и позиции по индексам.
rasterparts(doc: ref Document, parts: array of string): array of string
{
    images := array[SceneSlots] of ref Raster;
    placements := "";
    for (i := 0; i < len doc.shapes; i++) {
        raster := doc.shapes[i].raster;
        if (raster != nil) {
            images[raster.slot-1] = raster;
            placements += "p|" + string i + "|" + string raster.slot + "|" + raster.matrix + "\n";
        }
    }
    if (placements == "") {
        return parts;
    }
    defs := 0;
    for (i = 0; i < len images; i++) {
        defs += images[i] != nil;
    }
    codec := load Uibridge Uibridge->PATH;
    count := 0;
    for (i = 0; i < len parts; i++) {
        count += len parts[i];
    }
    packet := array[len parts+2+defs] of string;
    packet[0] = "r" + codec->hexword(count);
    packet[1:] = parts;
    at := len parts+1;
    for (i = 0; i < len images; i++) {
        image := images[i];
        if (image != nil) {
            packet[at++] = "d|" + string image.slot + "|" + string image.width + "|" +
                string image.height + "|" + image.bytes + "\n";
        }
    }
    packet[at] = placements;
    return packet;
}
