# Live groups of native Limbo fields

[Русский](STYX-NATIVE-GROUPS.ru.md) · [Single fields](STYX-NATIVE-FIELDS.md) · [Paired tutorial](../../lib/styxrpc/tests/flashvm/AGGREGATE.md)

A Group publishes the original scalar storage of a nested ADT or native array. DisVM reserves one exact file per leaf. Styxnamed sends the shape and those references together. ActionScript receives an Object for the ADT and Array for an array; ordinary property reads and assignments access the original storage.

1. Prepare a paired VFS directory and [initialize Styxfield](styx-field-api/init.md).
2. Use [publishrecord](styx-field-api/publishrecord.md), [publishints](styx-field-api/publishints.md), [publishbigs](styx-field-api/publishbigs.md) or [publishstrings](styx-field-api/publishstrings.md). Pass an unused absolute prefix and request write access if the peer must assign.
3. Send `group.message` using [Port.sendvalue](styx-named-api/sendvalue.md). In ActionScript, `var row = port.recv(); row.profile.detail.offset = 12;` sets the matching native `offset` field. A `big` is read as an exact decimal String by this projection.
4. Keep the group open until the peer acknowledges the last access. Call [Group.close](styx-field-api/group-close.md) to withdraw its leaves.

Native arrays retain their length. ActionScript can add local properties to its projection. The native ADT or array holds only the fields or indices present at publication. Coordinates or values capable of changing together still need application-level synchronization.

Limbo can use the same shape as a [Table projection](styx-named-api/project.md). The paired example checks inline ADTs, replaced references, anchored arrays, empty arrays, exact 64-bit values and rollback.

For an array of references to native records, use [publishrecords](styx-field-api/publishrecords.md). Repeated references share a hybrid Table in the resulting Array. The same live members are accessible through each index.
