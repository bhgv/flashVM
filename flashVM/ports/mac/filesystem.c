/* macOS filesystem port: POSIX descriptors, stat and directory streams. */
#ifndef _DARWIN_C_SOURCE
#define _DARWIN_C_SOURCE 1 /* Expose O_NOFOLLOW for confined directory traversal. */
#endif
#include "../filesystem_posix.inc"
