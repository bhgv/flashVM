# Revision-bound native compiler service tutorial

[Русский](README.ru.md) · [Complete service contract](../../../COMPILER-SERVICE.md) · [Fully commented source](main.b)

The actual Dis entry opens a canonical logical document, obtains its real
revision, sends an optimized Limbo→Dis build through idecompiler, fetches the
admitted independent artifact, then acknowledges both worker and workspace
shutdown. The snapshot defines an `init` using `sys.m`. The packaged compiler
returns a linked `.dis` image and its `.sbl` map. The tutorial fetches both in
memory and reports success after cleanup.

From an installed enabled package, run in its directory or use absolute paths:

```sh
./disvm --jit --stats --quantum 1 ./compiler-service.dis
./disvm --no-jit --stats --quantum 1 ./compiler-service.dis
```

Expected marker: PASS compiler tutorial: revision=ok artifact=ok shutdown=ok.
Fircompiler=ON must be recorded in NATIVE-MODULES.txt. OFF packages keep the
portable worker but its start returns nil; the tutorial cannot fabricate a build.
The worker's resident waits for the compiler. See the [build panel tutorial](../build-panel/README.md)
for the editor-facing request.

compiler-service-check.dis is separate acceptance code: it builds 24 AS1/2/3/
Limbo artifacts, saves them to the caller cwd through explicit Sys.create, and
checks diagnostics, lifetimes, real workspace failures and stale results. Run it
in an empty scratch directory. check.py is developer tooling, comparing those
bytes/debug with the independent CLI and executing Dis/SWF. It is not required
by the deployed worker. client.c relinks the independent C99 service and tests
24 successes, 32 clean failures, recovery and repeated disposal.

The public worker status is a workspace result; inspect its compiler stage too.
Only admitted success returns debug. Fetch the artifact through the workspace
owner rather than retaining native pointers or confusing a failed newer build
with the previous successful artifact.
