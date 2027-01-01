# Exchange one request with the document adapter; fields are copied and reply is always consumed.
# number is the expected document revision for mutations; returns the acknowledged projection result.
projectioncall(operation: int, member: string, target, number, permit: int,
               value: ref Idevalue->Value): Ideprojection->Reply
{
    answers := chan of Ideprojection->Reply;
    projectioncommands <-= ref Ideprojection->Request(nextid, 1, operation, member, number, "", permit, 0,
                                                     target, value, answers);
    nextid++;
    return <-answers;
}


# Render a bounded copied value/reference without evaluating receiver code.
# value is borrowed canonical data; table children are explicitly bounded to one snapshot level.
showvalue(value: ref Idevalue->Value)
{
    if (value == nil) {
        sys->print("WATCH invalid\n");
        return;
    }
    case value.kind {
    Idevalue->Text =>
        sys->print("WATCH string\n");
        display(value.text);
    Idevalue->Object or Idevalue->Method =>
        sys->print("WATCH ref %s %d %s\n", value.owner, value.epoch, value.member);
    Idevalue->Real =>
        sys->print("WATCH real %g\n", value.number);
    Idevalue->Table =>
        sys->print("WATCH table %d\n", len value.names);
        for (i := 0; i < len value.names; i++) {
            sys->print("FIELD %s\n", value.names[i]);
            showvalue(value.values[i]);
        }
    * =>
        sys->print("WATCH integer %bd\n", value.integer);
    }
}


# Handle explicit watch/snapshot/mutation commands without parsing or evaluating source code.
# verb/rest are copied command text. Returns nothing; every failure prints a typed projection status.
watchcommand(verb, rest: string)
{
    result: Ideprojection->Reply;
    if (verb == "watchtable") {
        if (rest != "") {
            sys->print("ERROR watchtable takes no arguments\n");
            return;
        }
        result = projectioncall(Ideprojection->ToTable, "", Idevalue->Table, 0, 0, nil);
    } else if (verb == "watch") {
        (member, typename) := splitword(rest);
        target := -1;
        types := valuecodec->types();
        for (i := 0; i < len types; i++) {
            if (types[i].name == typename) {
                target = types[i].kind;
            }
        }
        if (member == "" || target < 0) {
            sys->print("ERROR watch MEMBER TYPE\n");
            return;
        }
        result = projectioncall(Ideprojection->ReadAs, member, target, 0, 0, nil);
    } else if (verb == "callref") {
        (member, suffix) := splitword(rest);
        (valid, expected) := number(suffix);
        if (!valid) {
            sys->print("ERROR callref METHOD EXPECTED_REVISION\n");
            return;
        }
        bound := projectioncall(Ideprojection->ReadAs, member, Idevalue->Method, 0, 0, nil);
        if (bound.status != Ideprojection->Ok) {
            sys->print("PROJECT status=%d revision=%d\n", bound.status, bound.revision);
            return;
        }
        result = projectioncall(Ideprojection->InvokeRef, "", 0, expected, 1, bound.value);
    } else {
        (revisiontext, text) := splitword(rest);
        (valid, expected) := number(revisiontext);
        if (!valid) {
            sys->print("ERROR setref EXPECTED_REVISION TEXT\n");
            return;
        }
        (decoded, payload) := unescape(text);
        if (!decoded) {
            sys->print("ERROR setref invalid escape\n");
            return;
        }
        value := ref Idevalue->Value(Idevalue->Text, big 0, 0.0, payload, "", 0, "", nil, nil);
        result = projectioncall(Ideprojection->WriteValue, "text", 0, expected, 0, value);
    }
    sys->print("PROJECT status=%d revision=%d\n", result.status, result.revision);
    if (result.status == Ideprojection->Ok) {
        showvalue(result.value);
    }
}


# Terminal entry: the actual document/history owner remains in the loaded Dis module.
# Supply the documented module arguments or interface definition.
ConsoleEditor: module
# Begin the module scope described above.
{
    init: fn();                                          # Parameterless entry called by the native Dis runner.
# End the current block.
};


# Send one typed request and consume its acknowledgement before reusing caller state.
# operation/expected/range/text are copied values. Returns the owner's full snapshot.
# Supply the documented call arguments or interface definition.
call(operation, expected, first, last: int, text, replacement: string): Idecore->Reply
# Begin the call scope described above.
{
    # Keep this local reply value for the following checked operation.
    reply := chan of Idecore->Reply;
    # Keep this local request value for the following checked operation.
    request := Idecore->Request(nextid, operation, expected, first, last, text, replacement, reply);
    # Advance correlation only after constructing the complete request.
    nextid++;
    # Rendezvous with the separate document owner.
    commands <-= request;
    # Consume its unique acknowledgement before reusing caller state.
    return <-reply;
# End the current block.
}


# Split one command word while preserving interior spaces in the remaining text.
# source is borrowed immutable text. Returns word and its unconsumed suffix.
# Supply the documented splitword arguments or interface definition.
splitword(source: string): (string, string)
# Begin the splitword scope described above.
{
    # Keep this local first value for the following checked operation.
    first := 0;
    # Iterate within the explicit splitword bounds and stop at its stated condition.
    while (first < len source && source[first] == ' ') {
        # Advance the local position while preserving the surrounding bound.
        first++;
    # End the current block.
    }
    # Keep this local last value for the following checked operation.
    last := first;
    # Iterate within the explicit splitword bounds and stop at its stated condition.
    while (last < len source && source[last] != ' ') {
        # Advance the local position while preserving the surrounding bound.
        last++;
    # End the current block.
    }
    # Keep this local word value for the following checked operation.
    word := source[first:last];
    # Iterate within the explicit splitword bounds and stop at its stated condition.
    while (last < len source && source[last] == ' ') {
        # Advance the local position while preserving the surrounding bound.
        last++;
    # End the current block.
    }
    # Return this checked splitword result to the caller.
    return (word, source[last:]);
# End the current block.
}


# Parse a bounded nonnegative character offset without integer overflow.
# token contains ASCII decimal digits. Returns validity and the parsed value.
# Supply the documented number arguments or interface definition.
number(token: string): (int, int)
# Begin the number scope described above.
{
    # Keep this local value value for the following checked operation.
    value := 0;
    # Check this number boundary before consuming or publishing data.
    if (len token == 0) {
        # Return this checked number result to the caller.
        return (0, 0);
    # End the current block.
    }
    # Iterate within the explicit number bounds and stop at its stated condition.
    for (index := 0; index < len token; index++) {
        # Keep this local digit value for the following checked operation.
        digit := token[index] - '0';
        # Check this number boundary before consuming or publishing data.
        if (digit < 0 || digit > 9 || value > (Idecore->MaxCharacters - digit) / 10) {
            # Return this checked number result to the caller.
            return (0, 0);
        # End the current block.
        }
        # Complete this explicit number step; the owner protocol remains synchronous.
        value = value * 10 + digit;
    # End the current block.
    }
    # Return this checked number result to the caller.
    return (1, value);
# End the current block.
}


# Display complete source using bounded writes rather than the native formatter's message limit.
# text is immutable document data. Returns after the terminal has received every chunk.
# Supply the documented display arguments or interface definition.
display(text: string)
# Begin the display scope described above.
{
    # Show this bounded result or prompt on real standard output.
    sys->print("TEXT %d\n", len text);
    # Iterate within the explicit display bounds and stop at its stated condition.
    for (first := 0; first < len text; first += 512) {
        # Keep this local last value for the following checked operation.
        last := first + 512;
        # Check this display boundary before consuming or publishing data.
        if (last > len text) {
            # Complete this explicit display step; the owner protocol remains synchronous.
            last = len text;
        # End the current block.
        }
        # Show this bounded result or prompt on real standard output.
        # Render controls visibly while preserving the immutable source snapshot.
        shown := text[first:last];
        # Keep line breaks and tabs meaningful; other controls become one visible Unicode character.
        for (index := 0; index < len shown; index++) {
            # Read one Unicode value, not a UTF-8 byte.
            character := shown[index];
            # Do not pass hidden C0 controls to the terminal renderer.
            if (character < 32 && character != '\n' && character != '\t') {
                # A copy-on-write string update leaves the document snapshot unchanged.
                shown[index] = 16r2400 + character;
            # DEL has its own conventional control-picture codepoint.
            } else if (character == 127) {
                # Preserve one displayed character for the original source character.
                shown[index] = 16r2421;
            # End the control-character mapping.
            }
        # End this bounded display chunk.
        }
        # Output the sanitized display without modifying source bytes or history.
        sys->print("%s", shown);
    # End the current block.
    }
    # Show this bounded result or prompt on real standard output.
    sys->print("\nEND\n");
# End the current block.
}


# Exchange one declaration-index message and consume its copied response.
# owner/operation/prefix/items borrow caller values. Returns the acknowledged generation result.
catalog(owner: chan of Idecomplete->Request, operation: int, prefix: string,
        items: array of ref Idecomplete->Item): Idecomplete->Reply
{ # Keep index ownership and publication entirely in its Dis process.
    reply := chan of Idecomplete->Reply; # Retain one private response rendezvous.
    request := Idecomplete->Request(nextid, operation, 1, prefix, Idecomplete->MaxResults, items, reply); # Fully initialize the value.
    nextid++; # Advance correlation without sharing a mutable request.
    owner <-= request; # Send the request through the normal blocking channel.
    return <-reply; # Consume the acknowledgement before dropping the rendezvous.
} # The returned candidates are independent copies owned by the caller.


# Show a bounded builtin prefix list or exact-name parameter help.
# language selects AS/Limbo; rest holds prefix, or symbol plus zero-based argument. Returns nothing.
complete(language, rest: string, hint: int)
{ # This frontend formats metadata; it does not parse source or invent declarations.
    owner: chan of Idecomplete->Request; # Select exactly one language namespace.
    if (language == "as") { # AS system objects, methods, keywords and operators use their catalog.
        owner = ascommands; # Retain the real AS service endpoint.
    } else if (language == "limbo") { # Limbo declarations use a separate admitted generation.
        owner = limbocommands; # Keep prefixes from different languages independent.
    } else { # Unknown names must not silently select a different language.
        sys->print("ERROR language must be as or limbo\n"); # Explain the rejected command.
        return; # No owner request was issued.
    } # The selected owner now determines all returned records.
    symbol := rest; # A completion prefix may contain qualified-name separators.
    argument := 0; # Call tips use a zero-based active argument.
    if (hint) { # Exact-name help additionally requires its argument position.
        (name, suffix) := splitword(rest); # Preserve the exact qualified symbol.
        (indextext, extra) := splitword(suffix); # Reject trailing command data.
        (valid, index) := number(indextext); # Parse without overflowing a VM integer.
        if (!valid || extra != "") { # Invalid input cannot generate a misleading call tip.
            sys->print("ERROR hint LANGUAGE NAME ARGUMENT\n"); # State the accepted shape.
            return; # Preserve both catalog generations.
        } # The argument index is now a bounded integer.
        symbol = name; # Query the exact-name prefix before overload selection.
        argument = index; # Select the requested parameter in every exact overload.
    } # Prefix queries do not need an argument index.
    response := catalog(owner, completion->Query, symbol, nil); # Receive bounded copied metadata.
    if (response.status != completion->Ok) { # A rejected query must not be shown as successful completion.
        sys->print("ERROR completion status=%d\n", response.status); # Report the real owner status.
        return; # Never inspect rejected candidate data.
    } # Candidate records now belong exclusively to this response.
    if (!hint) { # Plain completion reports the ordered prefix candidates.
        sys->print("COMPLETIONS %d\n", len response.items); # Make empty results explicit.
        for (index := 0; index < len response.items; index++) { # Respect the owner's bounded result count.
            item := response.items[index]; # Borrow one copied declaration for formatting.
            sys->print("CANDIDATE %s %s\n", item.name, item.signature); # Show insertion spelling and signature.
            sys->print("  %s\n", item.documentation); # Show plain short help without markup execution.
        } # No catalog object is mutated by displaying it.
    } else { # Exact overload help uses the declaration provider's existing policy.
        tips := builtins->help(response.items, symbol, argument); # Return copied active-parameter help.
        sys->print("HINTS %d\n", len tips); # Distinguish absent symbols from an admitted overload.
        for (index := 0; index < len tips; index++) { # Handle every matching overload independently.
            tip := tips[index]; # Borrow the returned immutable display value.
            sys->print("SIGNATURE %s\n", tip.signature); # Display its actual callable signature.
            sys->print("  %s\n", tip.summary); # Display the callable's short documentation.
            if (tip.parameter != nil) { # Out-of-range arguments have no active parameter.
                parameter := tip.parameter; # Borrow that copied argument descriptor.
                sys->print("PARAMETER %d %s:%s %s\n", tip.active, parameter.name, parameter.type_name, parameter.summary); # Show names/types/help.
            } # Never dereference a missing active-parameter descriptor.
        } # Every displayed overload still comes from admitted declaration records.
    } # The owner will remain alive until explicit terminal shutdown.
} # Document text and its saved revision are unchanged by completion.


# List commands and units for this runnable console frontend.
# No parameters or return value; document/history logic stays in idecore.dis.
# Supply the documented help arguments or interface definition.
help()
# Begin the help scope described above.
{
    # Show this bounded result or prompt on real standard output.
    sys->print("help; show; status; set TEXT; append TEXT; insert OFFSET TEXT; delete START END\n");
    # Show this bounded result or prompt on real standard output.
    sys->print("find TEXT; replaceall OLD|NEW; undo; redo; load PATH; load! PATH; save PATH\n");
    # Show this bounded result or prompt on real standard output.
    sys->print("inspect PATH (read-only binary resource header)\n");
    sys->print("dir PATH; dirnext; dirclose; stat PATH (read-only directory batches/metadata)\n");
    sys->print("watch MEMBER TYPE; watchtable; callref METHOD EXPECTED_REVISION; setref EXPECTED_REVISION TEXT\n");
    # List language-aware catalog and parameter help.
    sys->print("complete LANGUAGE PREFIX; hint LANGUAGE NAME ARGUMENT (LANGUAGE: as or limbo)\n");
    # Explain dirty-state and offset semantics before edits.
    sys->print("quit (clean only); quit! (discard). Offsets count Unicode characters.\n");
    # Show this bounded result or prompt on real standard output.
    sys->print("Text escapes: \\n \\t \\r \\s \\\\. Paths are literal. Save replaces the named file.\n");
# End the current block.
}
