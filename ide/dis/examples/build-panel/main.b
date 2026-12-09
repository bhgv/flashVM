implement BuildPanelTutorial; # This client runs as ordinary Dis bytecode.
include "sys.m"; # Native console output only; no compiler subprocess.
include "idecore.m"; # The existing editor/document owner.
include "ideworkspace.m"; # The private compiler snapshot owner implementation.
include "fircompiler.m"; # Explicit language, format and native-stage constants.
include "idecompiler.m"; # The reusable sequential channel worker.
include "idebuildpanel.m"; # Bind a compiler service to an existing document.

BuildPanelTutorial: module
{
    init: fn(); # Build one current document and fetch independent result bytes.
};


# Demonstrate the full acknowledged lifecycle without writing or executing output.
# No parameters. Each endpoint remains rooted here until its terminal reply.
# Compilation blocks the native VM owner; this example promises no background UI.
init()
{
    sys := load Sys Sys->PATH; # Resolve the actual console capability.
    core := load Idecore Idecore->PATH; # Resolve the portable editor service.
    workspace := load Ideworkspace Ideworkspace->PATH; # Resolve snapshot ownership.
    compiler := load Idecompiler Idecompiler->PATH; # Resolve channel job policy.
    panel := load Idebuildpanel Idebuildpanel->PATH; # Resolve revision admission.
    if (sys == nil || core == nil || workspace == nil || compiler == nil || panel == nil) {
        raise "fail: build panel tutorial modules"; # Never substitute a mocked compiler.
    }
    document := core->start(); # The caller owns this document, not the panel.
    documents := chan of Idecore->Reply; # Receive actual source-state acknowledgements.
    source := "implement M;\ninclude \"sys.m\";\nM:module{init:fn();};\ninit(){sys:=load Sys Sys->PATH;sys->print(\"hello\\n\");}\n";
    document <-= Idecore->Request(1, core->Open, 0, 0, 0, source, "", documents); # Establish saved source.
    opened := <-documents; # Capture the authoritative editor revision.
    endpoint := panel->start(core, document, workspace, compiler); # Create private worker/workspace owners.
    if (endpoint == nil) { # An OFF runtime reports an absent native capability.
        document <-= Idecore->Request(2, core->Shutdown, opened.revision, 0, 0, "", "", documents); # Retire our document.
        retired := <-documents; # Balance the admitted terminal request before failing.
        if (retired.status != core->Ok) {
            raise "fail: build panel tutorial unavailable shutdown";
        }
        raise "fail: enable Fircompiler for the build panel tutorial";
    }
    answers := chan of Idebuildpanel->Reply; # Consume one response per operation.
    request := Idebuildpanel->Request(42, panel->Build, opened.revision, Fircompiler->Limbo,
                                      Fircompiler->Dis, 1, "example.b", nil, answers); # Build an unsaved named snapshot.
    endpoint <-= request; # Snapshot, compile and recheck the same editor revision.
    built := <-answers; # A native success must also pass panel revision admission.
    ok := opened.status == core->Ok && built.status == panel->Ok && built.compiler == Fircompiler->Ok;
    request.operation = panel->Artifact; # Fetch is separate from ordinary metadata replies.
    endpoint <-= request; # No source/result access bypasses the typed channel.
    artifact := <-answers; # Binary/debug arrays are independently owned copies.
    ok = ok && artifact.status == panel->Ok && len artifact.artifact > 0 && len artifact.debug > 0;
    ok = ok && artifact.target == Fircompiler->Dis && artifact.language == Fircompiler->Limbo &&
        artifact.debugext == ".sbl";
    request.operation = panel->Shutdown; # Retire private compiler owners first.
    endpoint <-= request; # The endpoint becomes terminal after this acknowledgement.
    stopped := <-answers; # Never send another request to the retired endpoint.
    ok = ok && stopped.status == panel->Ok;
    document <-= Idecore->Request(3, core->Shutdown, opened.revision, 0, 0, "", "", documents); # Our editor remains separate.
    retired := <-documents; # Receive its own terminal reply before releasing roots.
    ok = ok && retired.status == core->Ok;
    if (!ok) { # Cleanup has already completed even if compilation failed.
        raise "fail: build panel tutorial result " + built.diagnostic;
    }
    sys->print("PASS build panel tutorial: revision=ok binary=ok debug=ok owners=closed\n"); # Report verified behavior only.
} # Returning releases copied artifacts; no executable file has been published.
