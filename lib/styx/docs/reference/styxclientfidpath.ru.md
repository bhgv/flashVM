# styxclientfidpath

[English](styxclientfidpath.md) · [Declaration](../../client/client.h) · [Implementation](../../client/fid.c)

```c
const char *styxclientfidpath(const StyxFid *fid);
```

Функция заимствует имя пути, сохранённое при обходе, до закрытия `fid` через `styxclientclunk`. У корневого дескриптора путь `.`. Если путь отсутствует или `fid` равен NULL, функция возвращает NULL. Вызов не выделяет память и не обращается к сети.
