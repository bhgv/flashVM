/* Copyright (c) 2026 bhgv
 * EN: Resolve and attach the receiver-authorized FlashVM device before publishing a hosted job.
 * RU: Разрешить и подключить заданное получателем устройство FlashVM до публикации принятой задачи.
 */


/* EN: Outside heap admission, mount the exact visible device on the private handoff's /rpc.
 * Return the registered binding owned by the caller or NULL on failure.
 * RU: Вне допуска к куче смонтировать видимое устройство по /rpc частного handoff.
 * Вернуть вызывающему свою привязку либо NULL при отказе. */
static UnibusBinding *prepare_hosted_display(HostedLaunch *launch)
{
    DVM_LaunchHandoff *handoff = &launch->handoff;
    DVM_Namespace *visible = dvm_launch_program_namespace(handoff);
    DVM_VfsHandle claim = {0};
    DVM_Provider *root = dvm_flashvm_select(visible, launch->display, &claim);
    dvm_namespace_release(visible);
    DVM_Provider *named = dvm_provider_capture(root, DVM_FLASHVM_NAMED_POLL);
    if (!named)
    {
        named = dvm_provider_capture(root, STYXRPC_NAMED_SERVICE);
    }
    DVM_NamespacePlan target;
    int mounted = named && dvm_namespace_plan(handoff->group, "/rpc", &target) &&
        dvm_namespace_mount_provider(handoff->group, &target, root, launch->display) == 1 &&
        dvm_namespace_plan(handoff->group, "/" STYXRPC_NAMED_SERVICE, &target) &&
        dvm_namespace_mount_provider(handoff->group, &target, named, launch->display) == 1;
    UnibusBinding *binding = mounted ? dvm_paired_ui_device(root, &claim) : NULL;
    dvm_vfs_close(&claim);
    dvm_provider_release(named);
    dvm_provider_release(root);
    if (binding && !dvm_launch_handoff_unibus(handoff, binding))
    {
        dvm_paired_ui_end(binding);
        return NULL;
    }
    return binding;
}


/* EN: Launch one job, leaving the registry pin with its adopted owner on success.
 * RU: Запустить одну задачу и при успехе оставить ссылку реестра принятому владельцу. */
static int launch_hosted_program(HostedLaunch *launch)
{
    if (!launch->display)
    {
        return kprotect(start_hosted, launch);
    }
    DVM_VfsWait *wait;
    int released = dvm_vfs_path_enter(&wait);
    if (released < 0)
    {
        return 0;
    }
    UnibusBinding *binding = prepare_hosted_display(launch);
    int cancelled = dvm_vfs_wait_end(wait);
    dvm_runtime_gc_native_enter(released);
    if (!binding)
    {
        fprintf(stderr, "disvm: cannot acquire FlashVM device %s\n", launch->display);
        return 0;
    }
    int started = !cancelled && kprotect(start_hosted, launch);
    if (started)
    {
        unibusrelease(binding);
    }
    else
    {
        dvm_paired_ui_end(binding);
    }
    return started;
}
