# Development note: removed file-adapter rules

[Русский](DEFERRED_FILE_POLICY.ru.md) · [Roadmap](AIR_COMPATIBILITY_ROADMAP.md)

2026-12-26. Author's direction for the standalone application engine: remove the former browser-style file-access restrictions now. Record them for possible discussion only after the roadmap is implemented and tested. There is no commitment to restore them. DisVM and its VFS may remain the sole access and connectivity authority in paired deployments.

Removed from the Linux player (SWF and explicit GTK adapters):

- Required physical mouse/key input before browse, download or save, and before repeated uploads.
- Nonempty source and matching source restrictions on local load/save and descriptor capture.
- Separate approval window before upload and same-origin/cross-domain checks in FileReference HTTP transfers.

Original implementation reference: [0.2563](https://github.com/bhgv/flashVM/commit/df90dd9bd79c12cc8cc297ef309063044c7a6eb3), especially frontend/linux/file_chooser_requests.inc, file_chooser_transfer.inc, file_transfer.c, file_save_worker.c and frontend/common/http_redirect.c. The old prompt widgets are not called by the file service.

Distinct from authorization: ordinary FileReference path selection and cancellation; OS filesystem permissions; managed receiver/selection identity; file length/snapshot consistency; publication without replacing an existing entry; bounded buffers, name/table sizes, supported HTTP transports, redirect behavior and UI listing (including the current symlink and non-regular file handling). These remain current implementation behavior, not a decision to impose those rules on Dis/VFS. See [current file window](LINUX_SWF_FILE_WINDOW.md). Do not apply a browser authorization policy to the Dis backend. Other network/media APIs have not been revised by this file-adapter change.

The source field is still carried for ordinary URL resolution and provenance. The native HTTP file-adapter mode is internal, not an ActionScript-controlled option. Standalone applications run with the process's OS rights. Do not treat this configuration as a browser sandbox.
