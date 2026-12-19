# Copyright (c) 2026 bhgv
# EN: Copy portable SVG stroke colors and opacity alongside immutable vector geometry.
# RU: Передавать цвета штриха и прозрачность SVG вместе с неизменяемой геометрией.


# EN: Copy one sixteen-character paint record per owner path when any path uses separate paint.
# Records carry stroke RGB, two opacity percentages and the optional second gradient RGB.
# RU: При раздельном оформлении передать шестнадцать символов на каждый контур.
# Запись содержит RGB штриха, два процента прозрачности и необязательный RGB конца градиента.
vectorpaint(codec: Uibridge, shapes: array of ref Idevector->Shape): string
{
    present := 0;
    for (index := 0; index < len shapes && !present; index++) {
        present = len shapes[index].paint == 4;
    }
    if (!present) {
        return "";
    }
    result := "";
    for (cursor := 0; cursor < len shapes; cursor++) {
        shape := shapes[cursor];
        if (len shape.paint == 4) {
            end := "------";
            if (shape.paint[3] >= 0) {
                end = codec->hexword(shape.paint[3])[2:];
            }
            result += codec->hexword(shape.paint[0])[2:] +
                codec->hexword(shape.paint[1])[6:] + codec->hexword(shape.paint[2])[6:] + end;
        } else {
            result += "----------------";
        }
    }
    return result;
}
