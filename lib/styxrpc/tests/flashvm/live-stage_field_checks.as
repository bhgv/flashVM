// Copyright (c) 2026 bhgv
// EN: Require all three ordinary typed channel field paths in the same paired movie.
// RU: Проверить три пути полей обычного типизированного канала в одном парном фильме.
function proveChannelFields(proxy) {
    var fields = _root.proveNativeFields(proxy);
    var owned = _root.proveOwnedFields(proxy);
    var relay = _root.proveRelayedFields(proxy);
    var tuples = _root.proveTupleArray(proxy);
    var released = _root.proveReleasedFields(proxy);
    var proof = fields.indexOf("7|initial|19|1|29|42|2|3|59|59|59|59|61|59|");
    proof = proof * proof;
    var ownedProof = owned.indexOf("true|1|24|changed|11|22|");
    proof = proof + ownedProof * ownedProof;
    var relayProof = relay.indexOf("true|1|23|changed|11|22|1|");
    var valid = false;
    if (tuples) {
        if (released) {
            valid = !(proof + relayProof * relayProof);
        }
    }
    return valid;
}
