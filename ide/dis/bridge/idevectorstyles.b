# Copyright (c) 2026 bhgv
# EN: Validate SVG opacity, two-stop gradients and scene paint fields.
# RU: Проверять непрозрачность SVG, двухцветные градиенты и поля оформления.

Gradient: adt {
    id: string; # Local SVG paint server name.
    first: int; # First RGB24 color.
    last: int;  # Last RGB24 color.
};


# EN: Serialize a percent as a standard SVG fractional opacity attribute.
# RU: Записать проценты дробным атрибутом непрозрачности SVG.
sysopacity(name: string, value: int): string
{
    return " "+name+"-opacity=\"0."+string (value/10)+string (value%10)+"\"";
}


# EN: Convert a decimal opacity in [0,1] to percent, setting sticky errors.
# RU: Преобразовать непрозрачность из [0,1] в проценты, сохраняя ошибку.
paintopacity(text: string, r: ref Reader): int
{
    if (text == "0" || text == "1") {
        return (text[0]-'0')*100;
    }
    if (len text < 3 || (text[0] != '0' && text[0] != '1') || text[1] != '.') {
        r.bad = 1;
        return 0;
    }
    value := (text[0]-'0')*100;
    place := 10;
    for (i := 2; i < len text; i++) {
        c := text[i];
        if (c < '0' || c > '9' || (text[0] == '1' && c != '0')) {
            r.bad = 1;
            return 0;
        }
        if (i == 4 && c >= '5') {
            value++;
        }
        value += place*(c-'0');
        place /= 10;
    }
    return value;
}


# EN: Read a two-stop horizontal gradient in the editor's SVG subset.
# RU: Прочитать горизонтальный двухцветный градиент из подмножества SVG.
paintgradient(r: ref Reader): ref Gradient
{
    (label, attrs, short) := tag(r);
    if (label != "linearGradient" || short || len attrs != 2 || attrs[0] != "id" ||
        len attrs[1] < 1 || len attrs[1] > 64) {
        return nil;
    }
    id := attrs[1];
    for (i := 0; i < len id; i++) {
        c := id[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.' || c == ':')) {
            return nil;
        }
    }
    stops := array[2] of int;
    for (i = 0; i < len stops; i++) {
        (label, attrs, short) = tag(r);
        if (label != "stop" || !short || len attrs != 4 ||
            attribute(attrs, "offset", "") != string i) {
            return nil;
        }
        stops[i] = colour(attribute(attrs, "stop-color", ""), r);
    }
    (label, attrs, short) = tag(r);
    if (r.bad || label != "/linearGradient" || len attrs || short) {
        return nil;
    }
    return ref Gradient(id, stops[0], stops[1]);
}


# EN: Read one definitions block with a validated gradient paint server.
# RU: Прочитать блок определений с проверенным градиентом.
paintdefinition(r: ref Reader): ref Gradient
{
    gradient := paintgradient(r);
    (name, attrs, short) := tag(r);
    if (name != "/defs" || len attrs || short) {
        return nil;
    }
    return gradient;
}


# EN: Resolve a fill color or a previously declared local gradient.
# RU: Найти цвет заливки или ранее объявленный локальный градиент.
paintfill(fill: string, gradients: array of ref Gradient, r: ref Reader): (int, int)
{
    if (len fill > 6 && fill[0:5] == "url(#" && fill[len fill-1] == ')') {
        name := fill[5:len fill-1];
        for (i := 0; i < len gradients; i++) {
            if (gradients[i].id == name) {
                return (gradients[i].first, gradients[i].last);
            }
        }
    }
    return (colour(fill, r), -1);
}


# EN: Validate the four decimal paint fields of a scene shape record.
# RU: Проверить четыре десятичных поля оформления записи фигуры.
paintrecord(text: string): int
{
    sys := load Sys Sys->PATH;
    if (sys == nil) {
        return 0;
    }
    parts := sceneitems(sys, text, ",", 4);
    if (parts == nil) {
        return 0;
    }
    for (i := 0; i < len parts; i++) {
        part := parts[i];
        if (i == 3 && part == "-1") {
            continue;
        }
        if (len part < 1 || len part > 8) {
            return 0;
        }
        value := 0;
        for (j := 0; j < len part; j++) {
            if (part[j] < '0' || part[j] > '9') {
                return 0;
            }
            value = value*10+part[j]-'0';
        }
        if ((i == 0 || i == 3) && value > 16rffffff || (i == 1 || i == 2) && value > 100) {
            return 0;
        }
    }
    return 1;
}
