# Pure left-shelf card geometry and stable-order mapping; no document ownership.
Idethumbnails: module {
    PATH: con "idethumbnails.dis"; # Matching portable card layout.
    # Return vertical spacing, adapting to live owner count and canvas pixels.
    step: fn(count, height: int): int;
    height: fn(wide, high: int): int; # Proportional card plus caption, in pixels.
    extent: fn(sizes: array of int): int; # Full shelf content length, spacing included.
    at: fn(order, sizes: array of int, offset, reorder: int): int; # Resolve a pixel to a rank.
    # Map a visible ordinal to an index in a borrowed stable order, or-1.
    slot: fn(order, present: array of int, rank: int): int;
};
