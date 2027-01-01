# Decode the documented text escapes; paths are deliberately passed verbatim.
# source is command text. Returns zero for an unknown/trailing escape, otherwise decoded text.
# Supply the documented unescape arguments or interface definition.
unescape(source: string): (int, string)
# Begin the unescape scope described above.
{
    # Keep this local result value for the following checked operation.
    result := "";
    # Iterate within the explicit unescape bounds and stop at its stated condition.
    for (index := 0; index < len source; index++) {
        # Keep this local character value for the following checked operation.
        character := source[index];
        # Check this unescape boundary before consuming or publishing data.
        if (character == '\\') {
            # Advance the local position while preserving the surrounding bound.
            index++;
            # Check this unescape boundary before consuming or publishing data.
            if (index == len source) {
                # Return this checked unescape result to the caller.
                return (0, "");
            # End the current block.
            }
            # Complete this explicit unescape step; the owner protocol remains synchronous.
            character = source[index];
            # Check this unescape boundary before consuming or publishing data.
            if (character == 'n') {
                # Complete this explicit unescape step; the owner protocol remains synchronous.
                character = '\n';
            # Handle the alternative branch of the current checked operation.
            } else if (character == 't') {
                # Complete this explicit unescape step; the owner protocol remains synchronous.
                character = '\t';
            # Handle the alternative branch of the current checked operation.
            } else if (character == 'r') {
                # Complete this explicit unescape step; the owner protocol remains synchronous.
                character = '\r';
            # Handle the alternative branch of the current checked operation.
            } else if (character == 's') {
                # Complete this explicit unescape step; the owner protocol remains synchronous.
                character = ' ';
            # Handle the alternative branch of the current checked operation.
            } else if (character != '\\') {
                # Return this checked unescape result to the caller.
                return (0, "");
            # End the current block.
            }
        # End the current block.
        }
        # Append one decoded Unicode character to the result.
        result[len result] = character;
    # End the current block.
    }
    # Return this checked unescape result to the caller.
    return (1, result);
# End the current block.
}


# Verify lossless UTF-8 import before any document mutation.
# bytes is borrowed; return validity and decoded text, preserving actual replacement characters.
# Supply the documented decode arguments or interface definition.
decode(bytes: array of byte): (int, string)
# Begin the decode scope described above.
{
    # Keep this local text value for the following checked operation.
    text := string bytes;
    # Re-encode for a byte-exact UTF-8 round-trip check.
    roundtrip := array of byte text;
    # Check this decode boundary before consuming or publishing data.
    if (len bytes != len roundtrip) {
        # Return this checked decode result to the caller.
        return (0, "");
    # End the current block.
    }
    # Iterate within the explicit decode bounds and stop at its stated condition.
    for (index := 0; index < len bytes; index++) {
        # Reject a lossy UTF-8 decoding before modifying the document.
        if (bytes[index] != roundtrip[index]) {
            # Return this checked decode result to the caller.
            return (0, "");
        # End the current block.
        }
    # End the current block.
    }
    # Return this checked decode result to the caller.
    return (1, text);
# End the current block.
}


# Read one bounded terminal line, consuming excess input before reporting an error.
# input borrows stdin. Returns 0 at EOF, 1 for a complete command, -1 for invalid/oversized input.
# Supply the documented readline arguments or interface definition.
readline(input: ref Sys->FD): (int, string)
# Begin the readline scope described above.
{
    # Bound terminal storage before accepting input.
    storage := array[MaxLine] of byte;
    # Read one byte without waiting to fill a large terminal buffer.
    single := array[1] of byte;
    # Keep this local used value for the following checked operation.
    used := 0;
    # Keep this local overflow value for the following checked operation.
    overflow := 0;
    # Iterate within the explicit readline bounds and stop at its stated condition.
    for (;;) {
        # Consume actual native bytes and inspect the returned extent.
        count := sys->read(input, single, 1);
        # Distinguish an actual native read failure from EOF.
        if (count < 0) {
            # Report a real failure to the native runtime instead of claiming success.
            raise "fail: terminal input";
        # End the current block.
        }
        # Check this readline boundary before consuming or publishing data.
        if (count == 0 || single[0] == byte '\n') {
            # Check this readline boundary before consuming or publishing data.
            if (overflow) {
                # Return this checked readline result to the caller.
                return (-1, "");
            # End the current block.
            }
            # Check this readline boundary before consuming or publishing data.
            if (count == 0 && used == 0) {
                # Return this checked readline result to the caller.
                return (0, "");
            # End the current block.
            }
            # Check this readline boundary before consuming or publishing data.
            if (used > 0 && storage[used - 1] == byte '\r') {
                # Advance the local position while preserving the surrounding bound.
                used--;
            # End the current block.
            }
            # Keep this local (valid, text) value for the following checked operation.
            (valid, text) := decode(storage[:used]);
            # Check this readline boundary before consuming or publishing data.
            if (!valid) {
                # Return this checked readline result to the caller.
                return (-1, "");
            # End the current block.
            }
            # Return this checked readline result to the caller.
            return (1, text);
        # End the current block.
        }
        # Check this readline boundary before consuming or publishing data.
        if (used == MaxLine) {
            # Remember overflow while continuing to consume the rejected line.
            overflow = 1;
        # Handle the alternative branch of the current checked operation.
        } else {
            # Store the accepted byte at the validated position.
            storage[used] = single[0];
            # Advance only after storing one byte inside the fixed buffer.
            used++;
        # End the current block.
        }
    # End the current block.
    }
# End the current block.
}


# Read one bounded UTF-8 source file without touching the document on failure.
# path is a native file path. Returns success and source text, or a diagnostic.
# Supply the documented loadfile arguments or interface definition.
loadfile(path: string): (int, string)
# Begin the loadfile scope described above.
{
    # Keep this local input value for the following checked operation.
    input := sys->open(path, Sys->OREAD);
    # Check this loadfile boundary before consuming or publishing data.
    if (input == nil) {
        # Return this checked loadfile result to the caller.
        return (0, sys->sprint("cannot open: %r"));
    # End the current block.
    }
    # EN: Allocate for this file, not the address space.
    # RU: Выделить буфер по размеру открытого файла.
    (status, info) := sys->fstat(input);
    if (status < 0 || info.length < big 0 || info.length > big (4 * Idecore->MaxCharacters)) {
        return (0, "invalid source extent");
    }
    bytes := array[int info.length] of byte;
    # Keep this local used value for the following checked operation.
    used := 0;
    # Iterate within the explicit loadfile bounds and stop at its stated condition.
    for (;;) {
        # Check this loadfile boundary before consuming or publishing data.
        if (used == len bytes) {
            # Keep this local probe value for the following checked operation.
            probe := array[1] of byte;
            # Consume actual native bytes and inspect the returned extent.
            extra := sys->read(input, probe, 1);
            # Check this loadfile boundary before consuming or publishing data.
            if (extra != 0) {
                # Return this checked loadfile result to the caller.
                return (0, "source exceeds UTF-8 byte limit");
            # End the current block.
            }
            # Finish the current loop only after its condition has been handled.
            break;
        # End the current block.
        }
        # Consume actual native bytes and inspect the returned extent.
        count := sys->read(input, bytes[used:], len bytes - used);
        # Distinguish an actual native read failure from EOF.
        if (count < 0) {
            # Return this checked loadfile result to the caller.
            return (0, "source read failed");
        # End the current block.
        }
        # Check this loadfile boundary before consuming or publishing data.
        if (count == 0) {
            # Finish the current loop only after its condition has been handled.
            break;
        # End the current block.
        }
        # Complete this explicit loadfile step; the owner protocol remains synchronous.
        used += count;
    # End the current block.
    }
    # Release the borrowed language FD owner and close its native file.
    input = nil;
    # Keep this local (valid, text) value for the following checked operation.
    (valid, text) := decode(bytes[:used]);
    # Check this loadfile boundary before consuming or publishing data.
    if (!valid || len text > Idecore->MaxCharacters) {
        # Return this checked loadfile result to the caller.
        return (0, "invalid UTF-8 or document character limit");
    # End the current block.
    }
    # Return this checked loadfile result to the caller.
    return (1, text);
# End the current block.
}


# Write the complete snapshot before asking the owner to acknowledge its saved revision.
# path/text are immutable caller values. Returns success only after every byte was written.
# Supply the documented savefile arguments or interface definition.
savefile(path, text: string): int
# Begin the savefile scope described above.
{
    # Encode the complete snapshot before any destructive create.
    bytes := array of byte text;
    # Keep this local output value for the following checked operation.
    output := sys->create(path, Sys->OWRITE, 8r666);
    # Check this savefile boundary before consuming or publishing data.
    if (output == nil) {
        # Return this checked savefile result to the caller.
        return 0;
    # End the current block.
    }
    # Keep this local written value for the following checked operation.
    written := 0;
    # Iterate within the explicit savefile bounds and stop at its stated condition.
    while (written < len bytes) {
        # Write the unsent snapshot suffix and retain its actual count.
        count := sys->write(output, bytes[written:], len bytes - written);
        # Check this savefile boundary before consuming or publishing data.
        if (count <= 0) {
            # Return this checked savefile result to the caller.
            return 0;
        # End the current block.
        }
        # Complete this explicit savefile step; the owner protocol remains synchronous.
        written += count;
    # End the current block.
    }
    # Close the completed output before acknowledging a saved revision.
    output = nil;
    # Return this checked savefile result to the caller.
    return 1;
# End the current block.
}


# Print plain metadata; failed owner operations preserve their returned document snapshot.
# state is copied from a real acknowledgement. Returns no value.
# Supply the documented report arguments or interface definition.
report(state: Idecore->Reply)
# Begin the report scope described above.
{
    # Show this bounded result or prompt on real standard output.
    sys->print("STATUS %d revision=%d saved=%d chars=%d\n", state.status,
               # Complete this explicit report step; the owner protocol remains synchronous.
               state.revision, state.saved, len state.text);
# End the current block.
}


# Send one read-only resource request and consume its private acknowledgement.
# operation/path are copied inputs. Returns the correlated file-window response.
filecall(operation: int, path: string): Idefiles->Reply
{
    # Isolate the result from concurrent document/completion response channels.
    reply := chan of Idefiles->Reply;
    # Read only the first sixteen bytes; Shutdown ignores these window fields.
    request := Idefiles->Request(nextid, operation, path, big 0, Sys->SEEKSTART, 16, reply);
    # Reserve a distinct correlation identity before rendezvous.
    nextid++;
    # The Dis owner performs all file positioning and reading.
    filecommands <-= request;
    # Consume the result before reusing caller-owned values.
    return <-reply;
}


# Display a read-only resource size and first sixteen bytes in hexadecimal.
# path is a literal native path with spaces preserved. No document state is changed.
inspect(path: string)
{
    # Request a bounded binary window instead of decoding arbitrary bytes as source.
    result := filecall(files->Read, path);
    # Keep file errors separate from editor/history status.
    if (result.status != files->Ok) {
        # Report plain fixed diagnostic text supplied by the file owner.
        sys->print("ERROR inspect: %s\n", result.message);
        # Preserve the current document and its saved revision.
        return;
    }
    # big offsets preserve the file's measured extent without narrowing to int.
    sys->print("RESOURCE size=%bd offset=%bd bytes=%d\n", result.size, result.position, len result.bytes);
    # Emit bounded byte values, including embedded NUL, without terminal control effects.
    for (index := 0; index < len result.bytes; index++) {
        # Convert the byte to its unsigned hexadecimal representation.
        sys->print("%2.2x ", int result.bytes[index]);
    }
    # Terminate the binary preview without changing its underlying bytes.
    sys->print("\n");
}


# Exchange one correlated directory message. operation/cursor/path are borrowed
# until the reply is consumed; returned arrays belong to this frontend.
directorycall(operation: int, cursor: big, path: string): Idefiles->DirectoryReply # Consume one correlated response before the next request.
{ # Begin this local scope/interface.
    answers := chan of Idefiles->DirectoryReply; # Keep this value local; no native handle is exported.
    identity := nextid; # Keep this value local; no native handle is exported.
    nextid++; # Advance the bounded count or copied presentation value.
    directorycommands <-= Idefiles->DirectoryRequest(identity, operation, cursor, path, answers); # Transfer a typed request/reply through the blocking channel.
    result := <-answers; # Keep this value local; no native handle is exported.
    if (result.id != identity) { # Choose behavior from the actual validated result.
        raise "fail: directory reply correlation"; # Complete this checked declaration, expression or ownership step.
    } # Finish this scope and its temporary values.
    return result; # Return the independently owned result or finish this helper.
} # Finish this scope and its temporary values.


# Display one copied metadata record without allowing filename control sequences.
# record is borrowed; output uses bounded chunks so long UTF-8 names are complete.
# This affects terminal presentation only, never the native name or document.
directoryrecord(record: Sys->Dir) # Complete this checked declaration, expression or ownership step.
{ # Begin this local scope/interface.
    kind := "file"; # Keep this value local; no native handle is exported.
    if ((record.mode & Sys->DMDIR) != 0) { # Choose behavior from the actual validated result.
        kind = "directory"; # Complete this checked declaration, expression or ownership step.
    } # Finish this scope and its temporary values.
    sys->print("ENTRY %s size=%bd name=\"", kind, record.length); # Present bounded plain text through actual Sys output.
    for (first := 0; first < len record.name; first += 128) { # Repeat only within this explicit test or output bound.
        last := first + 128; # Keep this value local; no native handle is exported.
        if (last > len record.name) { # Choose behavior from the actual validated result.
            last = len record.name; # Complete this checked declaration, expression or ownership step.
        } # Finish this scope and its temporary values.
        shown := ""; # Keep this value local; no native handle is exported.
        for (index := first; index < last; index++) { # Repeat only within this explicit test or output bound.
            rune := record.name[index]; # Keep this value local; no native handle is exported.
            if (rune < 32 || (rune >= 127 && rune < 160)) { # Choose behavior from the actual validated result.
                shown += sys->sprint("\\u%4.4x", rune); # Advance the bounded count or copied presentation value.
            } else if (rune == '\\' || rune == '"') { # Choose behavior from the actual validated result.
                shown += "\\" + record.name[index:index+1]; # Advance the bounded count or copied presentation value.
            } else { # Choose behavior from the actual validated result.
                shown += record.name[index:index+1]; # Advance the bounded count or copied presentation value.
            } # Finish this scope and its temporary values.
        } # Finish this scope and its temporary values.
        sys->print("%s", shown); # Present bounded plain text through actual Sys output.
    } # Finish this scope and its temporary values.
    sys->print("\"\n"); # Present bounded plain text through actual Sys output.
} # Finish this scope and its temporary values.


# Execute one read-only browser command. verb/path are copied terminal input.
# Keep one cursor, transfer at most one batch per command and preserve the document.
# A failed replacement open leaves the previous cursor available for dirnext.
directorycommand(verb, path: string) # Complete this checked declaration, expression or ownership step.
{ # Begin this local scope/interface.
    if (verb == "stat") { # Choose behavior from the actual validated result.
        result := directorycall(files->StatPath, big 0, path); # Consume one correlated response before the next request.
        if (result.status != files->Ok) { # Choose behavior from the actual validated result.
            sys->print("ERROR stat: %s\n", result.message); # Present bounded plain text through actual Sys output.
            return; # Return the independently owned result or finish this helper.
        } # Finish this scope and its temporary values.
        directoryrecord(result.metadata); # Complete this checked declaration, expression or ownership step.
        return; # Return the independently owned result or finish this helper.
    } # Finish this scope and its temporary values.
    if (verb == "dir") { # Choose behavior from the actual validated result.
        opened := directorycall(files->OpenDir, big 0, path); # Consume one correlated response before the next request.
        if (opened.status != files->Ok) { # Choose behavior from the actual validated result.
            sys->print("ERROR dir: %s\n", opened.message); # Present bounded plain text through actual Sys output.
            return; # Return the independently owned result or finish this helper.
        } # Finish this scope and its temporary values.
        if (directorycursor != big 0) { # Choose behavior from the actual validated result.
            closed := directorycall(files->CloseDir, directorycursor, ""); # Consume one correlated response before the next request.
            if (closed.status != files->Ok) { # Choose behavior from the actual validated result.
                raise "fail: previous directory cursor retirement"; # Complete this checked declaration, expression or ownership step.
            } # Finish this scope and its temporary values.
        } # Finish this scope and its temporary values.
        directorycursor = opened.cursor; # Complete this checked declaration, expression or ownership step.
        sys->print("DIRECTORY cursor=%bd\n", directorycursor); # Present bounded plain text through actual Sys output.
    } # Finish this scope and its temporary values.
    if (verb == "dirclose") { # Choose behavior from the actual validated result.
        if (directorycursor != big 0) { # Choose behavior from the actual validated result.
            closed := directorycall(files->CloseDir, directorycursor, ""); # Consume one correlated response before the next request.
            if (closed.status != files->Ok) { # Choose behavior from the actual validated result.
                raise "fail: directory close acknowledgement"; # Complete this checked declaration, expression or ownership step.
            } # Finish this scope and its temporary values.
            directorycursor = big 0; # Complete this checked declaration, expression or ownership step.
        } # Finish this scope and its temporary values.
        sys->print("DIRECTORY CLOSED\n"); # Present bounded plain text through actual Sys output.
        return; # Return the independently owned result or finish this helper.
    } # Finish this scope and its temporary values.
    if (directorycursor == big 0) { # Choose behavior from the actual validated result.
        sys->print("ERROR dirnext: no open directory\n"); # Present bounded plain text through actual Sys output.
        return; # Return the independently owned result or finish this helper.
    } # Finish this scope and its temporary values.
    result := directorycall(files->NextDir, directorycursor, ""); # Consume one correlated response before the next request.
    if (result.status == files->End) { # Choose behavior from the actual validated result.
        sys->print("DIRECTORY END\n"); # Present bounded plain text through actual Sys output.
        return; # Return the independently owned result or finish this helper.
    } # Finish this scope and its temporary values.
    if (result.status != files->Ok) { # Choose behavior from the actual validated result.
        directorycursor = big 0; # Complete this checked declaration, expression or ownership step.
        sys->print("ERROR dirnext: %s\n", result.message); # Present bounded plain text through actual Sys output.
        return; # Return the independently owned result or finish this helper.
    } # Finish this scope and its temporary values.
    sys->print("DIRECTORY BATCH %d\n", len result.entries); # Present bounded plain text through actual Sys output.
    for (index := 0; index < len result.entries; index++) { # Repeat only within this explicit test or output bound.
        directoryrecord(result.entries[index]); # Complete this checked declaration, expression or ownership step.
    } # Finish this scope and its temporary values.
} # Finish this scope and its temporary values.
