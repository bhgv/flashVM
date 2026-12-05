# styxfileuploadname

[Русский](STYXFILEUPLOADNAME.ru.md) · [API](API.md)

```c
#include "dis_upload.h"

int styxfileuploadname(const char *name);
```

In the native DisVM Styx client library, this function checks a borrowed
NUL-terminated basename for the RAM file upload API. It returns `1` for a name
from one to 255 bytes with valid separators and reserved-name rules, or `0`
for a rejected name including NULL. An accepted name such as `data.bin` can
be presented to [`styxfileupload`](STYXFILEUPLOAD.md). The receiver validates
UTF-8 and checks name availability during upload. This helper performs no
allocation or I/O and transfers no ownership.

[Implementation](../../native/client/dis_upload.c) · [RAM files](RAM-FILES.md)
