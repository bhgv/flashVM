# modelio_glb_probe

[English](modelio_glb_probe.md) · [GLB](GLB.ru.md) · [Заголовок](../include/modelio/glb.h) · [Исходник](../src/glb.c)

```c
#include <modelio/glb.h>
modelio_glb_status modelio_glb_probe(const void *data, size_t size,
    modelio_glb_info *out);
```

- data/size: ненулевой указатель и точный размер полных стабильных доступных байтов GLB, не префикс. Длина uint32, только версия 2.
- out: отдельный ненулевой результат. При успехе json_offset/json_size указывают данные JSON, bin_offset/bin_size — BIN с дополнением; has_bin отличает отсутствие от пустого BIN, unknown_chunks считает игнорируемые типы. Смещения действуют, пока вход жив и неизменен. Без выделений, передачи владения, I/O. При ошибке результат неизменен.
- ARGUMENT: нет указателя; MALFORMED: сигнатура, длина, выравнивание, порядок или дублирование известных чанков, неверный JSON/Unicode; UNSUPPORTED: иная версия GLB; LIMIT: размер формата или глубина JSON выше MODELIO_GLB_JSON_DEPTH (128). Семантику glTF не проверяет.

[Пример](../examples/glb_roundtrip/README.ru.md) · [Тест](../tests/glb_test.c).
