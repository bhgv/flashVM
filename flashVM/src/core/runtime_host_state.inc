/* Copyright (c) 2026 bhgv
 * EN: Private runtime-owned compute selections and native worker queues.
 * RU: Закрытые параметры вычислений среды и нативные очереди.
 */
    unsigned int acceleration_backend; /* Immutable detected compute backend / Выбранный backend. */
    unsigned int copy_backend; /* Calibrated copy backend / Выбранное копирование. */
    struct FVM_ComputeState *compute; /* Owned admitted accelerators / Допущенные ускорители. */
    FVM_GCWorkers *gc_workers; /* [GC:] Lazily created queues, joined at teardown / Очереди GC. */
    struct FVM_PreviewJobs *preview_jobs; /* Reaps guests outside display turns / завершает гостей вне такта IDE. */
