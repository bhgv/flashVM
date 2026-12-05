# styxdisupload

[Русский](STYXDISUPLOAD.ru.md) · [API](API.md)

## Synopsis

```c
#include "dis_upload.h"
int styxdisupload(StyxClient *client, const char *name, uint64_t size,
    StyxDisUploadRead read, void *state);
```

Link the DisVM native `styx_client` target. Borrow `client` on the attached forward Styx lane, a reserved basename `name`, a positive byte count `size`, and the callback context `state`. The client and context must outlive the call. The callback fills at most the given capacity in a borrowed buffer. Return zero on source failure or premature EOF. The function calls it synchronously and sends exactly the requested number of bytes.

The call can block on local input and Styx replies. It owns and closes a fresh write fid. Return values are `1` for confirmed completion, `0` for refusal or incomplete input and `-1` when a write result is uncertain. It does not replay uncertain writes. Keep the session open to retain and run the uploaded image.

The C example also shows the ordinary native launch path. Resolve the matching
request node with `styxmountproviderat`, construct a wait address with
`styxterminallaunchwaitaddress` and submit with `dvm_launch_address_send_process`.
Use an actual caller PID published on the reverse lane and keep that lane
open through completion. Link the DisVM `styx_terminal` target for this path.
The result follows [VFS run](../../runtime/VFS-RUN.md).

[Complete C function](upload.c) · [Implementation](../../native/client/dis_upload.c) · [Name rules](STYXDISUPLOADNAME.md)
