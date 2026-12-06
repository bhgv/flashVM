implement Idesourcedomain;
include "idesourcedomain.m";
include "idemdi.m";


# EN: Return the final basename suffix, folded in ASCII.
# RU: Вернуть последнее расширение имени в нижнем регистре ASCII.
suffix(path: string): string
{
    result := "";
    for (index := len path - 1; index >= 0; index--) {
        if (path[index] == '.') {
            result = path[index:];
            break;
        }
        if (path[index] == '/') {
            break;
        }
    }
    for (index = 0; index < len result; index++) {
        if (result[index] >= 'A' && result[index] <= 'Z') {
            result[index] += 'a' - 'A';
        }
    }
    return result;
}


# EN: Return the tool/navigation family for the borrowed path and graphics flag.
# RU: Вернуть семейство инструментов по расширению и признаку графики.
family(path: string, graphics: int): int
{
    if (graphics) {
        return Idemdi->Graphics;
    }
    extension := suffix(path);
    if (extension == ".as" || extension == ".as1" || extension == ".as2" || extension == ".as3") {
        return Idemdi->ActionScript;
    }
    return Idemdi->Source;
}
