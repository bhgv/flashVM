implement VectorPaneTest;
include "sys.m";
include "uibridge.m";
include "idecore.m";
include "idedeskpane.m";
sys: Sys; # Explicit test failure and output capability.
panes: Idedeskpane; # Real channel-owning implementation.


# No GUI is required to prove independent ownership and revision admission.
VectorPaneTest: module {
    init: fn();
};


# Fail explicitly in every build; the host also rejects missing PASS/FAIL output.
require(ok: int, label: string)
{
    if (!ok) {
        sys->print("FAIL vector pane: %s\n", label);
        control := sys->open("/dev/sysctl", Sys->OWRITE);
        data := array of byte "halt";
        if (control != nil) {
            sys->write(control, data, len data);
        }
        raise "fail: vector pane";
    }
}


# Complete one owning-channel rendezvous. All data is copied and no endpoint escapes.
call(owner: chan of Idedeskpane->Request, op: int, event: ref Uibridge->Message): Idedeskpane->Reply
{
    reply := chan of Idedeskpane->Reply;
    owner <-= Idedeskpane->Request(1, op, "", event, nil, reply);
    return <-reply;
}


# Check two actual spawned vector controllers, stale drafts and acknowledged shutdown.
init()
{
    sys = load Sys Sys->PATH;
    panes = load Idedeskpane Idedeskpane->PATH;
    vectorclipchecks();
    a := panes->start(panes->Vector, "", "");
    b := panes->start(panes->Vector, "", "");
    require(a != nil && b != nil, "independent startup");
    empty := call(b, panes->Snapshot, nil);
    notices := chan[1] of int;
    fallback := panes->startnotified(panes->Vector, "", "", notices, 0);
    legacy := call(fallback, panes->Snapshot, nil);
    require(len legacy.drawing == 56, "zero notification identity keeps synchronous wire contract");
    call(fallback, panes->Shutdown, nil);
    require(empty.revision == 0 && empty.saved == 0 && len empty.drawing == 56 && empty.drawing[48:] == "00000000", "clean serialized vector");
    first := call(a, panes->Draw, ref Uibridge->Message(Uibridge->Request, 0, 1, 0, 100, 100, ""));
    require(first.status == 0 && first.revision == 1 && first.saved == 0, "uncommitted preview is dirty");
    stale := call(a, panes->Draw, ref Uibridge->Message(Uibridge->Request, 0, 2, 0, 200, 200, ""));
    require(stale.status == Idecore->Conflict && stale.drawing == first.drawing, "stale proposal preserves preview");
    require(call(b, panes->Snapshot, nil).drawing == empty.drawing, "other vector owner unchanged");
    first = call(a, panes->Draw, ref Uibridge->Message(Uibridge->Request, 0, 3, 1, 300, 200, ""));
    require(first.status == 0 && first.revision == 1 && first.drawing != empty.drawing, "one committed stroke");
    refused := call(a, panes->Open, nil);
    require(refused.status != 0 && refused.drawing == first.drawing, "dirty Open refusal atomic");
    refused = call(a, panes->Save, nil);
    require(refused.status != 0 && refused.saved == 0 && refused.drawing == first.drawing, "pathless Save cannot mark saved");
    call(a, panes->Input, ref Uibridge->Message(Uibridge->Key, 0, 17, 1, 0, 0, ""));
    undone := call(a, panes->Input, ref Uibridge->Message(Uibridge->Key, 0, 90, 1, 0, 0, ""));
    require(undone.drawing[48:] == empty.drawing[48:] && undone.revision == 2, "Undo through ordinary key channel");
    call(a, panes->Input, ref Uibridge->Message(Uibridge->Key, 0, 17, 0, 0, 0, ""));
    changed := call(a, panes->Input, ref Uibridge->Message(Uibridge->Text, 0, 0, 0, 0, 0, "r2f+"));
    require(changed.body == "Rectangle | Fill:on | Stroke:1 | Brush size:9" &&
            changed.revision == 2, "batched SDL text changes style without source revision");
    malformed := call(a, panes->Draw, ref Uibridge->Message(Uibridge->Text, 0, 1, 2, 100, 100, ""));
    require(malformed.status == Idecore->Invalid && malformed.drawing[48:] == empty.drawing[48:],
            "malformed draw uses shared pane Invalid status and keeps source");
    styled := call(a, panes->VectorControl, ref Uibridge->Message(Uibridge->Request, 0, 1, 2, 0, 0, ""));
    require(styled.revision == 2 && styled.drawing[0:8] == "00020001" && styled.drawing[48:] == "00000000",
            "toolbar tool command changes copied style without editing geometry");
    refused = call(a, panes->VectorControl, ref Uibridge->Message(Uibridge->Request, 0, 15, 1, 0, 0, ""));
    require(refused.status == Idecore->Conflict && refused.drawing == styled.drawing, "stale toolbar revision refused atomically");
    refused = call(a, panes->VectorControl, ref Uibridge->Message(Uibridge->Request, 0, 33, 2, 0, 0, ""));
    require(refused.status == Idecore->Invalid && refused.drawing == styled.drawing, "unknown control cannot issue a command");
    selected := call(a, panes->VectorControl, ref Uibridge->Message(Uibridge->Request, 0, 18, 2, 0, 0, ""));
    require(selected.status == 0 && selected.drawing[0:8] == "00020006" && selected.revision == 2,
            "object arrow is an idle style change");
    selected = call(a, panes->VectorControl, ref Uibridge->Message(Uibridge->Request, 0, 19, 2, 0, 0, ""));
    require(selected.status == 0 && selected.drawing[0:8] == "00020007" && selected.revision == 2,
            "node arrow is a separate idle style change");
    require(call(a, panes->Shutdown, nil).status == 0 && call(b, panes->Shutdown, nil).status == 0,
            "independent acknowledged shutdown");
    sys->print("PASS vector panes: revision, dirty file refusal, isolated owners and shutdown\n");
}

include "idevectorclip_checks.b";
