# Group.close

[Русский](group-close.ru.md) · [Declaration](../../module/styxfield.m) · [Implementation](../../limbo/styxfield_groups.b)

```limbo
group.close()
```

Withdraw every published leaf of an initialized non-nil [Group](../STYX-NATIVE-GROUPS.md) and clear its message. The call has no return value and waits for withdrawal. Multiple sequential calls on the same Group are safe. A peer retaining a descriptor to a withdrawn node can no longer read or write that node. Keep the group open until the last peer confirms completion, and serialize close with other operations on the group.

```limbo
proof := port.recv(); # The peer confirms that it has finished writing.
group.close();
```
