# styxput

[Русский](STYXPUT.ru.md) · [API](API.md)

Run `styxput [-r] MOUNT FILE.dis NAME.dis` in the packaged Inferno `sh` on a mounted DisVM connection. `MOUNT` is the absolute mount path, `FILE.dis` is the input VFS path and `NAME.dis` is the owner’s reserved name. Without `-r` the command returns after upload. With `-r` it waits for the VFS launch status. Failure is reported as a shell error, with a separate message on an unconfirmed upload.

```sh
styxput -r /peer ./job.dis job.dis
```

[Implementation](../../libraries/styxput.b) · [Session setup](README.md)
