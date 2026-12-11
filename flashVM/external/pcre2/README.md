# PCRE2-16

FlashVM builds the PCRE2 10.49 compiler and matcher into its own static
archive. The CMake target uses the 16-bit library API. The interpreter is
shared by FlashVM's AVM2 interpreter and generated machine code. Match
callouts charge the current FlashVM execution budget.

The [source selection](PROVENANCE.json) lists the upstream commit and archive
checksum. [LICENCE.md](upstream/LICENCE.md) contains the original notices.
The [build](CMakeLists.txt) selects unmodified source files and copies the
upstream generic headers and default character tables into the build directory.
The bundled target disables PCRE2's optional JIT and programs.

FlashVM собирает компилятор и интерпретатор PCRE2 10.49 в свой статический
архив. AVM2 передаёт движку UTF-16 с известной длиной. PCRE2 учитывает работу
поиска в бюджете FlashVM. В [метаданных источника](PROVENANCE.json) указаны
коммит и контрольная сумма архива. [Лицензия](upstream/LICENCE.md) сохранена.

[AVM2 RegExp](../../doc/AVM2_ROADMAP.md) · [AVM2 RegExp по-русски](../../doc/AVM2_ROADMAP.ru.md)
