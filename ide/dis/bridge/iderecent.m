# Recent saved paths; UI labels never carry file authority.
Iderecent: module
{
    PATH: con "iderecent.dis"; # Matching module resource.
    Limit: con 5;
    Store: con "/.flashvm-recent";
    decode: fn(text: string): array of string;
    encode: fn(paths: array of string): string;
    remember: fn(paths: array of string, path: string): array of string; # Fresh five-entry most-recent-first copy.
    labels: fn(paths: array of string, limit: int): string; # Sanitized short display labels.
};
