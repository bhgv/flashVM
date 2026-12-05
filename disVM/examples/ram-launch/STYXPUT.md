# styxput

[Русский](STYXPUT.ru.md) · [API](API.md)

Run `styxput [-r | -f] MOUNT FILE NAME` in the packaged Inferno `sh`
on a mounted DisVM connection. `MOUNT` is the absolute mount path and
`FILE` is the input VFS path. With `-f`, `NAME` is a new basename in the
receiver's [RAM directory](RAM-FILES.md) and the command returns after upload.
Without an option, `NAME` is a reserved `.dis` slot and the command returns
after upload. With `-r` the reserved slot is launched and the command waits
for its VFS result. Refusal and unconfirmed writes produce shell errors.

```sh
styxput -r /peer ./job.dis job.dis
styxput -f /peer ./sample.dis sample.dis
```

[Implementation](../../libraries/styxput.b) · [Session setup](README.md)
