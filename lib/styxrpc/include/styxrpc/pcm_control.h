/* Copyright (c) 2026 bhgv
 * EN: Optional PCM retirement observation through the existing audioctl file.
 * RU: Необязательное наблюдение завершения PCM через существующий audioctl.
 */
#ifndef STYXRPC_PCM_CONTROL_H
#define STYXRPC_PCM_CONTROL_H

#define STYXRPC_PCM_CTL_RETIRE_OFFSET 128U /* Read one byte beyond the canonical text. */
#define STYXRPC_PCM_CTL_RETIRING 0U       /* A clunked deferred file is still retiring. */
#define STYXRPC_PCM_CTL_IDLE 1U           /* No clunked deferred file on this server. */

#endif
