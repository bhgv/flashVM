/* Copyright (c) 2026 bhgv
 * EN: Opt the two installed IDE hosts into local native crash and thread reports.
 * RU: Подключать два штатных процесса IDE к локальным отчётам о сбоях и потоках.
 */
#ifndef IDE_NATIVE_REPORT_H
#define IDE_NATIVE_REPORT_H /* Private host diagnostics, independent of the VM heaps. */


/* EN: Install process diagnostics before creating VM threads. name and slots
 * are static strings. With no state directory or unsupported host, do nothing.
 * RU: Подключить диагностику до создания потоков VM. name и имена файлов —
 * статические строки. Без каталога отчётов или на иной платформе не действовать. */
void ide_native_report_start(const char *name, const char *fault_slot, const char *threads_slot);


/* EN: Record a fatal signal before an intermediate handler redelivers it.
 * context is the borrowed signal ucontext. Safe in a Linux signal handler.
 * RU: Записать аварийный сигнал до повторной доставки промежуточным обработчиком.
 * context — заимствованный ucontext сигнала. Допустимо в обработчике Linux. */
void ide_native_report_fault(int number, const void *context);

#endif
