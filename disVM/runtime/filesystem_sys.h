/* Private VM-to-port metadata bridge; no native OS types cross this interface. */
#ifndef DVM_FILESYSTEM_SYS_H
#define DVM_FILESYSTEM_SYS_H
#include "filesystem_port.h"


/* Register the generated Sys.Dir owner map after Sys initialization. */
void dvm_filesystem_initialize(void);


/* [GC:] Check an FD rooted by the caller before reading its descriptor slot. */
struct Sys_FD;
int dvm_filesystem_descriptor(struct Sys_FD *descriptor);


/* Borrow a directory cursor for the current owner call, or return NULL. */
FVM_PortDirectory *dvm_runtime_directory(int descriptor);
#endif
