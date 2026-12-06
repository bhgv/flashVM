# mkdir

[Русский](MKDIR.ru.md) · [Hosted filesystem](FILESYSTEM.md)

`mkdir [-p] [--] directory ...` creates directories in the shell's current Dis namespace. An absolute path starts at the namespace root. A relative path starts at the shell's working directory. In DesktopIDE the root normally represents the workspace selected when the IDE opened.

The [Limbo command](../libraries/mkdir.b) uses `Sys.create` in `Sys.OREAD` mode with `Sys.DMDIR | 8r777`. The [native adapter](vfs/resource.c) uses the selected directory capability and the host umask. A mounted provider must support directory creation. Existing files, read-only entries and names outside the caller's available VFS fail through the ordinary filesystem checks.

`-p` creates missing parents and accepts existing directories. `--` ends options so a directory can start with `-`. Each failed operand is reported on standard error. The exit status is failure if any operand failed. A created directory remains visible once creation succeeds, including if opening the resulting directory descriptor fails.

Open **Build → Term** in DesktopIDE and enter these commands in a writable workspace.

```sh
mkdir /test
mkdir -p /test/nested/deep
cd /test/nested
pwd
```

`pwd` prints `/test/nested`. The first command fails if `/test` already exists. The `-p` command can be repeated. The [paired desktop check](../../ide/tests/check_paired_toolbar.py) exercises `mkdir` through the installed shell and checks the resulting workspace directories.
