# Copyright (c) 2026 bhgv
# EN: Compile a minimal implementation behind the public Catalogue interface.
# RU: Собрать простую реализацию открытого интерфейса Catalogue.
implement Catalogue; # Select the interface retained in the image.
include "catalogue.m"; # Only the provider build reads this source file.


# EN: Return input plus the module's Step constant.
# RU: Вернуть input с добавлением константы Step этого модуля.
add(input: int): int
{
    return input + Step; # Both the local and the mounted implementation add 42.
}
