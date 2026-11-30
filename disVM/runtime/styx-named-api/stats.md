# Styxnamed.stats

[Русский](stats.ru.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_port.b) · [Diagnostics](../../../lib/styxrpc/DIAGNOSTICS.md)

```limbo
stats: fn(): string;
```

Load and initialize `Styxnamed` in the pair's namespace. With diagnostics
enabled by the named provider, `stats()` opens a temporary control fid
and returns the current registry counters as a single UTF-8 line. The
line includes queue occupancy, pending sends and receives, cell holds
and carrier tickets. The fid belongs to the call, with native retirement
scheduled after use. The call can wait for Styx I/O. Refusal, a missing
service or failed I/O raises a Limbo exception.

```limbo
sys->print("%s", named->stats());
```

[Field meanings](../../../lib/styxrpc/DIAGNOSTICS.md#paired-programs)
