# Tool-domain classification, separate from membership and source ownership.
Idesourcedomain: module {
    PATH: con "idesourcedomain.dis"; # Matching pure classifier.
    suffix: fn(path: string): string; # ASCII-folded basename extension, including the dot.
    # Return Idemdi Source(Limbo), ActionScript or Graphics from copied values.
    family: fn(path: string, graphics: int): int;
};
