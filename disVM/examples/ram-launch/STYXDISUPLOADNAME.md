# styxdisuploadname

[Русский](STYXDISUPLOADNAME.ru.md) · [API](API.md)

Declare `int styxdisuploadname(const char *name)` from `dis_upload.h` and link DisVM’s `styx_client`. Pass a borrowed NUL-terminated basename or `NULL`. The function returns `1` for an ASCII basename of at most 31 bytes that begins with a letter or digit and ends with `.dis`. The remaining permitted characters are letters, digits, dot, underscore and hyphen. It returns `0` otherwise. This checks spelling and performs no I/O. For example, `styxdisuploadname("job.dis")` returns `1`.

[Implementation](../../native/client/dis_upload.c) · [Upload](STYXDISUPLOAD.md)
