// Copyright (c) 2026 bhgv
// EN: Use an imported reference in compiled AS.
// RU: Использовать импортированную ссылку из собранного AS.


// EN: Round-trip a live reference issued by the test host.
// RU: Переслать и принять живую ссылку, выданную тестовым хостом.
function onEnterFrame() {
    if (!importProofDone) {
        var importedCounter = ref issuedCounter;
        var refs = channel.create("ref", 2);
        var forwarded = refs.send(ref importedCounter);
        var snapshot = importedCounter;
        var bindings = []; // Keep the received ref in a writable field.
        bindings.echoed = refs.recv();
        bindings.echoed = 111;
        _root.proofBefore = snapshot;
        _root.proofAfter = importedCounter;
        var closed = refs.close();
        importProofDone = true;
    }
}
