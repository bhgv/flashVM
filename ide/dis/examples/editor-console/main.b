# Execute the frontend as a real Dis module.
implement ConsoleEditor;
# Use the supported native I/O interface.
include "sys.m";
# Use the existing document/history channel protocol.
include "idecore.m";
include "idevalue.m";
include "ideprojection.m";
include "idedocprojection.m";
# Load the existing declaration-index protocol.
include "idecomplete.m";
# Use compiler-owned initial AS/Limbo declaration catalogs and call tips.
include "idebuiltins.m";
# Inspect compiled resources through an independent typed Dis file service.
include "idefiles.m";

sys: Sys;                                                # Loaded native I/O module for this frontend.
core: Idecore;                                           # Loaded document service; owns all edits and history.
commands: chan of Idecore->Request;                      # Blocking request endpoint owned by the document process.
completion: Idecomplete;                                 # Loaded channel-owned completion implementation.
builtins: Idebuiltins;                                   # Loaded declaration/call-tip provider.
ascommands: chan of Idecomplete->Request;                # Independent AS catalog owner.
limbocommands: chan of Idecomplete->Request;              # Independent Limbo catalog owner.
files: Idefiles;                                         # Loaded read-only resource inspector.
filecommands: chan of Idefiles->Request;                  # File-window owner request endpoint.
directorycommands: chan of Idefiles->DirectoryRequest; # Private directory service endpoint.
directorycursor := big 0; # Active endpoint-local cursor; zero means no directory.
nextid := 1;                                             # Monotonic correlation ID for synchronous requests.
valuecodec: Idevalue; # Loaded reflected copy/conversion library.
docprojection: Idedocprojection; # Adapter to this editor's actual document, not a demonstration object.
projectioncommands: chan of ref Ideprojection->Request; # Borrowed until adapter Release before document shutdown.
MaxLine: con 4096;                                       # Maximum accepted command extent in UTF-8 bytes.


# EN: Share the same console globals and independent document service.
# RU: Использовать общие переменные консоли и отдельный сервис документов.
include "examples/editor-console/commands.b";
include "examples/editor-console/files.b";


# Own terminal input while a separate Dis process owns all document state.
# No parameters. Shutdown is acknowledged before normal return or unsaved-EOF failure.
# Supply the documented init arguments or interface definition.
init()
# Begin the init scope described above.
{
    # Resolve the actual module; no native replacement of document behavior is used.
    sys = load Sys Sys->PATH;
    # Resolve the actual module; no native replacement of document behavior is used.
    core = load Idecore Idecore->PATH;
    # Check this init boundary before consuming or publishing data.
    if (sys == nil || core == nil) {
        # Report a real failure to the native runtime instead of claiming success.
        raise "fail: console editor modules";
    # End the current block.
    }
    # Keep this local input value for the following checked operation.
    # Load actual completion and initial declaration providers.
    completion = load Idecomplete Idecomplete->PATH;
    # The provider describes language APIs, not unconditional native service availability.
    builtins = load Idebuiltins Idebuiltins->PATH;
    # Fail before publishing any catalog if its implementation cannot be linked.
    if (completion == nil || builtins == nil) {
        # A native replacement of this service is not accepted.
        raise "fail: completion modules";
    }
    # Give AS its independent channel owner.
    ascommands = completion->start();
    # Give Limbo a separate generation and namespace.
    limbocommands = completion->start();
    # Publish genuine initial AS declarations by value.
    asitems := builtins->actionscript();
    projectionitems := builtins->projection();
    combined := array[len asitems + len projectionitems] of ref Idecomplete->Item;
    combined[0:] = asitems;
    combined[len asitems:] = projectionitems;
    # Optional Projection.* names describe the explicitly loaded AS client library, not native globals.
    asready := catalog(ascommands, completion->Publish, "", combined);
    # Publish genuine language/Sys declaration metadata separately.
    limboready := catalog(limbocommands, completion->Publish, "", builtins->limbo());
    # Keep an incomplete index from masquerading as working completion.
    if (asready.status != completion->Ok || limboready.status != completion->Ok) {
        # The runtime will visibly fail the incomplete startup.
        raise "fail: completion catalogs";
    }
    # Resolve the actual read-only resource inspection implementation.
    files = load Idefiles Idefiles->PATH;
    # A missing implementation must fail before publishing its endpoint.
    if (files == nil) {
        # Do not substitute native editor policy.
        raise "fail: file-window module";
    }
    # Start a separate Dis process owning bounded file-window requests.
    filecommands = files->start(sys);
    directorycommands = files->startdirs(sys); # Directory state has an independent serialized owner.
    # Keep the borrowed standard-input descriptor alive throughout the command loop.
    input := sys->fildes(0);
    # Check this init boundary before consuming or publishing data.
    if (input == nil) {
        # Report a real failure to the native runtime instead of claiming success.
        raise "fail: console stdin";
    # End the current block.
    }
    # Complete this explicit init step; the owner protocol remains synchronous.
    commands = core->start();
    # Send core->Open and retain the returned complete snapshot.
    state := call(core->Open, 0, 0, 0, "", "");
    valuecodec = load Idevalue Idevalue->PATH;
    docprojection = load Idedocprojection Idedocprojection->PATH;
    if (valuecodec == nil || docprojection == nil) {
        raise "fail: live document projection modules";
    }
    projectioncommands = docprojection->start(core, valuecodec, commands, 1, "console-document");
    if (projectioncommands == nil) {
        raise "fail: live document projection endpoint";
    }
    # Show this bounded result or prompt on real standard output.
    sys->print("Dis IDE console: real document/history service; type help.\n");
    # Record unsaved EOF separately from an explicit forced quit.
    eofdirty := 0;
    # Iterate within the explicit init bounds and stop at its stated condition.
    for (;;) {
        # Show this bounded result or prompt on real standard output.
        sys->print("IDE> ");
        # Keep this local (ready, line) value for the following checked operation.
        (ready, line) := readline(input);
        # Treat terminal EOF separately from a valid empty command.
        if (ready == 0) {
            # Detect whether EOF would discard unacknowledged edits.
            eofdirty = state.revision != state.saved;
            # Finish the current loop only after its condition has been handled.
            break;
        # End the current block.
        }
        # Check this init boundary before consuming or publishing data.
        if (ready < 0) {
            # Show this bounded result or prompt on real standard output.
            sys->print("ERROR command exceeds limit or contains invalid UTF-8\n");
            # Keep the current document and accept the next command.
            continue;
        # End the current block.
        }
        # Keep this local (verb, rest) value for the following checked operation.
        (verb, rest) := splitword(line);
        # Select the requested command; state changes still go through the owner.
        if (verb == "") {
            # Keep the current document and accept the next command.
            continue;
        # End the current block.
        }
        # Select the requested command; state changes still go through the owner.
        if (verb == "quit" || verb == "quit!") {
            # Select the requested command; state changes still go through the owner.
            if (verb == "quit" && state.revision != state.saved) {
                # Show this bounded result or prompt on real standard output.
                sys->print("DIRTY: save or use quit! to discard\n");
                # Keep the current document and accept the next command.
                continue;
            # End the current block.
            }
            # Finish the current loop only after its condition has been handled.
            break;
        # End the current block.
        }
        # Select the requested command; state changes still go through the owner.
        if (verb == "help") {
            # Complete this explicit init step; the owner protocol remains synchronous.
            help();
        # Handle the alternative branch of the current checked operation.
        } else if (verb == "watch" || verb == "watchtable" || verb == "callref" || verb == "setref") {
            watchcommand(verb, rest);
            state = call(core->Snapshot, 0, 0, 0, "", "");
        } else if (verb == "dir" || verb == "dirnext" || verb == "dirclose" || verb == "stat") {
            directorycommand(verb, rest); # Native I/O stays behind typed Dis requests and OS ports.
        } else if (verb == "inspect") {
            # Inspect literal bytes without loading them into the editable source document.
            inspect(rest);
        } else if (verb == "complete" || verb == "hint") {
            # Parse language separately from its case-sensitive qualified prefix.
            (language, query) := splitword(rest);
            # Query the real Dis completion owner without editing the document.
            complete(language, query, verb == "hint");
        } else if (verb == "show") {
            # Send core->Snapshot and retain the returned complete snapshot.
            state = call(core->Snapshot, 0, 0, 0, "", "");
            # Complete this explicit init step; the owner protocol remains synchronous.
            display(state.text);
        # Handle the alternative branch of the current checked operation.
        } else if (verb == "status") {
            # Complete this explicit init step; the owner protocol remains synchronous.
            report(state);
        # Handle the alternative branch of the current checked operation.
        } else if (verb == "undo" || verb == "redo") {
            # Keep this local operation value for the following checked operation.
            operation := core->Undo;
            # Select the requested command; state changes still go through the owner.
            if (verb == "redo") {
                # Complete this explicit init step; the owner protocol remains synchronous.
                operation = core->Redo;
            # End the current block.
            }
            # Send operation and retain the returned complete snapshot.
            state = call(operation, state.revision, 0, 0, "", "");
            # Complete this explicit init step; the owner protocol remains synchronous.
            report(state);
        # Handle the alternative branch of the current checked operation.
        } else if (verb == "load" || verb == "load!") {
            # Select the requested command; state changes still go through the owner.
            if (verb == "load" && state.revision != state.saved) {
                # Show this bounded result or prompt on real standard output.
                sys->print("DIRTY: save first or use load! to replace\n");
                # Keep the current document and accept the next command.
                continue;
            # End the current block.
            }
            # Keep this local (ok, text) value for the following checked operation.
            (ok, text) := loadfile(rest);
            # Check this init boundary before consuming or publishing data.
            if (!ok) {
                # Show this bounded result or prompt on real standard output.
                sys->print("ERROR %s\n", text);
                # Keep the current document and accept the next command.
                continue;
            # End the current block.
            }
            # Send core->Replace and retain the returned complete snapshot.
            state = call(core->Replace, state.revision, 0, len state.text, text, "");
            # Check this init boundary before consuming or publishing data.
            if (state.status == core->Ok) {
                # Send core->MarkSaved and retain the returned complete snapshot.
                state = call(core->MarkSaved, state.revision, 0, 0, "", "");
            # End the current block.
            }
            # Complete this explicit init step; the owner protocol remains synchronous.
            report(state);
        # Handle the alternative branch of the current checked operation.
        } else if (verb == "save") {
            # Retain the exact immutable source revision being saved.
            snapshot := state;
            # Check this init boundary before consuming or publishing data.
            if (!savefile(rest, snapshot.text)) {
                # Show this bounded result or prompt on real standard output.
                sys->print("ERROR save failed; document stays dirty\n");
                # Keep the current document and accept the next command.
                continue;
            # End the current block.
            }
            # Send core->MarkSaved and retain the returned complete snapshot.
            state = call(core->MarkSaved, snapshot.revision, 0, 0, "", "");
            # Complete this explicit init step; the owner protocol remains synchronous.
            report(state);
        # Handle the alternative branch of the current checked operation.
        } else if (verb == "delete") {
            # Keep this local (starttext, suffix) value for the following checked operation.
            (starttext, suffix) := splitword(rest);
            # Keep this local (endtext, extra) value for the following checked operation.
            (endtext, extra) := splitword(suffix);
            # Keep this local (startok, start) value for the following checked operation.
            (startok, start) := number(starttext);
            # Keep this local (endok, end) value for the following checked operation.
            (endok, end) := number(endtext);
            # Check this init boundary before consuming or publishing data.
            if (!startok || !endok || extra != "") {
                # Show this bounded result or prompt on real standard output.
                sys->print("ERROR delete START END\n");
                # Keep the current document and accept the next command.
                continue;
            # End the current block.
            }
            # Send core->Replace and retain the returned complete snapshot.
            state = call(core->Replace, state.revision, start, end, "", "");
            # Complete this explicit init step; the owner protocol remains synchronous.
            report(state);
        # Handle the alternative branch of the current checked operation.
        } else if (verb == "replaceall") {
            # Keep this local separator value for the following checked operation.
            separator := 0;
            # Iterate within the explicit init bounds and stop at its stated condition.
            while (separator < len rest && rest[separator] != '|') {
                # Advance the local position while preserving the surrounding bound.
                separator++;
            # End the current block.
            }
            # Check this init boundary before consuming or publishing data.
            if (separator == len rest) {
                # Show this bounded result or prompt on real standard output.
                sys->print("ERROR replaceall OLD|NEW\n");
                # Keep the current document and accept the next command.
                continue;
            # End the current block.
            }
            # Keep this local (leftok, needle) value for the following checked operation.
            (leftok, needle) := unescape(rest[:separator]);
            # Keep this local (rightok, replacement) value for the following checked operation.
            (rightok, replacement) := unescape(rest[separator + 1:]);
            # Check this init boundary before consuming or publishing data.
            if (!leftok || !rightok) {
                # Show this bounded result or prompt on real standard output.
                sys->print("ERROR invalid text escape\n");
                # Keep the current document and accept the next command.
                continue;
            # End the current block.
            }
            # Send core->ReplaceAll and retain the returned complete snapshot.
            state = call(core->ReplaceAll, state.revision, 0, len state.text, needle, replacement);
            # Complete this explicit init step; the owner protocol remains synchronous.
            report(state);
        # Handle the alternative branch of the current checked operation.
        } else {
            # Keep this local offset value for the following checked operation.
            offset := 0;
            # Select the requested command; state changes still go through the owner.
            if (verb == "insert") {
                # Keep this local (position, suffix) value for the following checked operation.
                (position, suffix) := splitword(rest);
                # Keep this local (valid, parsed) value for the following checked operation.
                (valid, parsed) := number(position);
                # Check this init boundary before consuming or publishing data.
                if (!valid) {
                    # Show this bounded result or prompt on real standard output.
                    sys->print("ERROR insert OFFSET TEXT\n");
                    # Keep the current document and accept the next command.
                    continue;
                # End the current block.
                }
                # Complete this explicit init step; the owner protocol remains synchronous.
                offset = parsed;
                # Complete this explicit init step; the owner protocol remains synchronous.
                rest = suffix;
            # End the current block.
            }
            # Keep this local (valid, text) value for the following checked operation.
            (valid, text) := unescape(rest);
            # Check this init boundary before consuming or publishing data.
            if (!valid) {
                # Show this bounded result or prompt on real standard output.
                sys->print("ERROR invalid text escape\n");
                # Keep the current document and accept the next command.
                continue;
            # End the current block.
            }
            # Select the requested command; state changes still go through the owner.
            if (verb == "set") {
                # Send core->Replace and retain the returned complete snapshot.
                state = call(core->Replace, state.revision, 0, len state.text, text, "");
            # Handle the alternative branch of the current checked operation.
            } else if (verb == "append") {
                # Send core->Replace and retain the returned complete snapshot.
                state = call(core->Replace, state.revision, len state.text, len state.text, text + "\n", "");
            # Handle the alternative branch of the current checked operation.
            } else if (verb == "insert") {
                # Send core->Replace and retain the returned complete snapshot.
                state = call(core->Replace, state.revision, offset, offset, text, "");
            # Handle the alternative branch of the current checked operation.
            } else if (verb == "find") {
                # Send core->Find and retain the returned complete snapshot.
                state = call(core->Find, state.revision, 0, len state.text, text, "");
                # Check this init boundary before consuming or publishing data.
                if (state.status == core->Ok) {
                    # Show this bounded result or prompt on real standard output.
                    sys->print("FOUND offset=%d line=%d column=%d\n", state.offset, state.line, state.column);
                # Handle the alternative branch of the current checked operation.
                } else {
                    # Show this bounded result or prompt on real standard output.
                    sys->print("NOT_FOUND\n");
                # End the current block.
                }
            # Handle the alternative branch of the current checked operation.
            } else {
                # Show this bounded result or prompt on real standard output.
                sys->print("ERROR unknown command; type help\n");
                # Keep the current document and accept the next command.
                continue;
            # End the current block.
            }
            # Complete this explicit init step; the owner protocol remains synchronous.
            report(state);
        # End the current block.
        }
    # End the current block.
    }
    # Send core->Shutdown and retain the returned complete snapshot.
    # Acknowledge both index owners before ending the application.
    asstopped := catalog(ascommands, completion->Shutdown, "", nil);
    # The second owner has its own reply rendezvous and lifecycle.
    limbostopped := catalog(limbocommands, completion->Shutdown, "", nil);
    # Do not claim clean exit if an index refused terminal shutdown.
    if (asstopped.status != completion->Ok || limbostopped.status != completion->Ok) {
        # Expose lifecycle errors to the native application caller.
        raise "fail: completion shutdown";
    }
    # Drain the file owner acknowledgement before terminating the application.
    filestopped := filecall(files->Shutdown, "");
    # A terminal request must not leave a blocked file-service process behind.
    if (filestopped.status != files->Ok) {
        # Expose a real lifecycle failure instead of claiming a completed shutdown.
        raise "fail: file-window shutdown";
    }
    directorystopped := directorycall(files->Shutdown, big 0, "");
    if (directorystopped.status != files->Ok) {
        raise "fail: directory owner shutdown";
    }
    directorycursor = big 0;
    retired := projectioncall(Ideprojection->Release, "", 0, 0, 0, nil);
    if (retired.status != Ideprojection->Ok) {
        raise "fail: document projection shutdown";
    }
    state = call(core->Shutdown, state.revision, 0, 0, "", "");
    # Check this init boundary before consuming or publishing data.
    if (eofdirty) {
        # Report a real failure to the native runtime instead of claiming success.
        raise "fail: EOF with unsaved document";
    # End the current block.
    }
    # Show this bounded result or prompt on real standard output.
    sys->print("BYE document owner stopped\n");
# End the current block.
}
