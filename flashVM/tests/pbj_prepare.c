/* Copyright (c) 2026 bhgv
 * EN: Check transactional preparation refusal at every native PBJ pass.
 * RU: Проверить транзакционный отказ подготовки во всех нативных проходах PBJ.
 */
#include "flashvm/pbj_number_plan.h"
#include "flashvm/pbj_info.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PREPARE_PASSES 6 /* EN: Enumerated pass count. / RU: Число перечисленных проходов. */

static const unsigned char code[] = { /* EN: Original float2 program with input padding. / RU: Своя программа float2 с дополнением входа. */
    FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
    FVM_PBJ_OP_PARAMETER, 1, 2, 0, 0, 15, 'i', 'n', 0,
    FVM_PBJ_OP_PARAMETER, 2, 2, 1, 0, 12, 'o', 'u', 't', 0,
    0x1d, 1, 0, 0xc1, 0, 0, 0x10, 0,
    0x1d, 1, 0, 0xc1, 0, 0, 0x10, 0
};


/* EN: Log one pass sequence and optionally refuse a particular visit.
 * RU: Записать последовательность проходов и при необходимости отказать на посещении. */
typedef struct PrepareProbe {
    size_t calls[PREPARE_PASSES]; /* EN: Count of visits per pass. / RU: Число посещений каждого прохода. */
    size_t last[PREPARE_PASSES];  /* EN: Previous offset/index. / RU: Предыдущее смещение/номер. */
    size_t fail_at;               /* EN: Visit number to refuse, starting at zero. / RU: Номер отказа от нуля. */
    int fail_stage;              /* EN: Pass to refuse, -1 disables. / RU: Проход для отказа, -1 выключает. */
    int previous_stage;          /* EN: Last pass, initially -1. / RU: Последний проход, сначала -1. */
    FVM_Result failure;          /* EN: Exact refusal code. / RU: Точный код отказа. */
} PrepareProbe;


/* EN: Terminate on invariant failure, with a specific test label.
 * RU: Завершить тест при нарушении условия с конкретной меткой. */
static void expect(int condition, const char *label)
{
    if (!condition) {
        fprintf(stderr, "PBJ prepare: %s\n", label);
        exit(EXIT_FAILURE);
    }
}


/* EN: Initialize independent progress; optional fail_stage and index select refusal.
 * RU: Инициализировать независимый прогресс; fail_stage и номер задают отказ. */
static void init(PrepareProbe *probe, int fail_stage, size_t index, FVM_Result result)
{
    memset(probe, 0, sizeof(*probe));
    probe->fail_stage = fail_stage;
    probe->fail_at = index;
    probe->previous_stage = -1;
    probe->failure = result;
}


/* EN: Validate monotonically increasing progress and pass-specific totals.
 * Return the requested exact refusal, or OK. No VM ownership is involved.
 * RU: Проверить возрастающий прогресс и размер каждого прохода.
 * Вернуть указанный точный отказ либо OK. Владения VM нет. */
static FVM_Result probe_poll(void *opaque, FVM_PbjPrepareStage stage, size_t completed, size_t total)
{
    PrepareProbe *probe = (PrepareProbe *)opaque;
    int pass = (int)stage;
    size_t index;
    expect(pass >= 0 && pass < PREPARE_PASSES, "valid stage");
    expect(pass >= probe->previous_stage && completed < total, "ordered passes and bounded progress");
    index = probe->calls[pass]++;
    if (pass <= FVM_PBJ_PREPARE_FILL) {
        expect(total == sizeof(code), "scan extent is bytes");
        expect(index == 0 ? completed == 0 : completed > probe->last[pass], "scan offsets");
    } else {
        expect(total == (pass == FVM_PBJ_PREPARE_COMPILE ? 5U : 2U) && completed == index,
            "compile/padding indices and totals");
    }
    probe->previous_stage = pass;
    probe->last[pass] = completed;
    return pass == probe->fail_stage && index == probe->fail_at ? probe->failure : FVM_OK;
}


/* EN: Refuse the first and last visit of both scans, leaving all caller
 * outputs intact, including a real existing program. Compare a clean retry.
 * RU: Отклонить первое и последнее посещение обоих разборов, оставляя
 * результаты вызывающего прежними, включая живую программу. Сравнить повтор. */
static void decoder(FVM_Pbj *existing)
{
    PrepareProbe probe;
    FVM_Pbj *candidate;
    FVM_PbjOpenIssue issue;
    size_t offset, at;
    int stage;
    for (stage = FVM_PBJ_PREPARE_COUNT; stage <= FVM_PBJ_PREPARE_FILL; ++stage) {
        for (at = 0; at <= 4; at += 4) {
            init(&probe, stage, at, FVM_INVALID_ARGUMENT);
            candidate = existing;
            issue = FVM_PBJ_OPEN_TRUNCATED;
            offset = 123;
            expect(fvm_pbj_open_diagnostic_poll(code, sizeof(code), &candidate, &offset, &issue,
                probe_poll, &probe) == FVM_INVALID_ARGUMENT && candidate == existing &&
                issue == FVM_PBJ_OPEN_TRUNCATED && offset == 123 && probe.calls[stage] == at + 1,
                "refusal leaves all decoder outputs intact");
            expect(probe.previous_stage == stage, "no later pass after refusal");
        }
    }
    init(&probe, -1, 0, FVM_OK);
    candidate = NULL;
    expect(fvm_pbj_open_diagnostic_poll(code, sizeof(code), &candidate, NULL, NULL,
        probe_poll, &probe) == FVM_OK && candidate && probe.calls[0] == 5 && probe.calls[1] == 5 &&
        fvm_pbj_record_count(candidate) == 5, "decoded all records twice");
    fvm_pbj_close(candidate);
}


/* EN: Refuse each compilation/padding stage at both ends; a retry produces
 * the same exact finite result as the old unpolled entry.
 * RU: Отклонить каждый проход компиляции/дополнения в начале и конце;
 * повтор даёт точный конечный результат прежнего входа без опроса. */
static void compiler(FVM_Pbj *source)
{
    FVM_PbjFloatPlan *original = NULL;
    FVM_PbjFloatPlan *candidate;
    FVM_PbjFloatInfo info, before;
    PrepareProbe probe;
    int stage;
    size_t at, last;
    const double input[] = {1.25, -2.0};
    float result[2];
    expect(fvm_pbj_number_plan_create_profile(source, 0, &original, &info) == FVM_OK,
        "unpolled reference plan");
    for (stage = FVM_PBJ_PREPARE_COMPILE; stage <= FVM_PBJ_PREPARE_BACKWARD; ++stage) {
        last = stage == FVM_PBJ_PREPARE_COMPILE ? 4 : 1;
        for (at = 0; at <= last; at += last) {
            init(&probe, stage, at, FVM_OUT_OF_MEMORY);
            candidate = original;
            memset(&info, 0x5a, sizeof(info));
            memcpy(&before, &info, sizeof(info));
            expect(fvm_pbj_number_plan_create_profile_poll(source, 0, &candidate, &info,
                probe_poll, &probe) == FVM_OUT_OF_MEMORY && candidate == original &&
                !memcmp(&before, &info, sizeof(info)) && probe.previous_stage == stage &&
                probe.calls[stage] == at + 1, "refusal preserves plan and info");
        }
    }
    init(&probe, -1, 0, FVM_OK);
    candidate = NULL;
    expect(fvm_pbj_number_plan_create_profile_poll(source, 0, &candidate, &info,
        probe_poll, &probe) == FVM_OK && info.input_count == 2 && info.output_count == 2 &&
        info.operation_count == 2 && probe.calls[2] == 5 &&
        probe.calls[3] == 2 && probe.calls[4] == 2 && probe.calls[5] == 2,
        "all compile/padding passes complete");
    expect(fvm_pbj_number_plan_run(candidate, input, 2, NULL, NULL, result, 2) == FVM_OK &&
        result[0] == 1.25f && result[1] == -2.0f, "polled plan result");
    expect(fvm_pbj_number_plan_run(original, input, 2, NULL, NULL, result, 2) == FVM_OK &&
        result[0] == 1.25f && result[1] == -2.0f, "old plan unaffected by refusals");
    fvm_pbj_float_plan_destroy(candidate);
    fvm_pbj_float_plan_destroy(original);
}


/* EN: Refuse compilation after two nested branch snapshots are live.
 * RU: Отказать в компиляции после создания двух вложенных снимков ветвей. */
static FVM_Result refuse_nested(void *opaque, FVM_PbjPrepareStage stage, size_t completed, size_t total)
{
    size_t *visits = (size_t *)opaque;
    if (stage == FVM_PBJ_PREPARE_COMPILE) {
        expect(completed < total, "nested compile range");
        ++*visits;
        if (completed == 5) {
            return FVM_ERROR;
        }
    }
    return FVM_OK;
}


/* EN: Dispose of open nested IF state on refusal, then compile the same
 * program without a poll and execute successfully. ASan checks reclamation.
 * RU: Освободить открытые вложенные IF при отказе, затем собрать ту же
 * программу без опроса и успешно исполнить. ASan проверяет освобождение. */
static void nested(void)
{
    const unsigned char branch[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 1, 8, 0, 0x80, 8, 'c', 0,
        FVM_PBJ_OP_PARAMETER, 2, 1, 1, 0, 8, 'o', 0,
        FVM_PBJ_OP_IF, 0, 0, 0, 0, 0x80, 0, 0,
        FVM_PBJ_OP_IF, 0, 0, 0, 0, 0x80, 0, 0,
        FVM_PBJ_OP_LOAD, 1, 0, 0x80, 0x3f, 0x80, 0, 0,
        FVM_PBJ_OP_ENDIF, 0, 0, 0, 0, 0, 0, 0,
        FVM_PBJ_OP_ENDIF, 0, 0, 0, 0, 0, 0, 0
    };
    const double input = 1;
    float output = 0;
    FVM_Pbj *program = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    size_t visits = 0;
    expect(fvm_pbj_open(branch, sizeof(branch), &program, NULL) == FVM_OK, "open nested IF");
    expect(fvm_pbj_number_plan_create_profile_poll(program, FVM_PBJ_NUMBER_ZERO_OUTPUT,
        &plan, &info, refuse_nested, &visits) == FVM_ERROR && !plan && visits == 6,
        "refuse with two owned branch frames");
    expect(fvm_pbj_number_plan_create_profile(program, FVM_PBJ_NUMBER_ZERO_OUTPUT, &plan, &info) == FVM_OK &&
        fvm_pbj_number_plan_run(plan, &input, 1, NULL, NULL, &output, 1) == FVM_OK &&
        output == 1, "retry nested IF after refusal");
    fvm_pbj_float_plan_destroy(plan);
    fvm_pbj_close(program);
}


/* EN: Refuse the final fill record, after the private summary has changed.
 * opaque points to its byte offset. Other visits continue.
 * RU: Отказать на последней записи заполнения после изменения частной
 * сводки. opaque указывает на её байтовое смещение. Другие посещения идут. */
static FVM_Result refuse_summary(void *opaque, FVM_PbjPrepareStage stage, size_t completed, size_t total)
{
    size_t stop = *(const size_t *)opaque;
    expect(completed < total, "summary preparation progress");
    return stage == FVM_PBJ_PREPARE_FILL && completed == stop ? FVM_ERROR : FVM_OK;
}


/* EN: Confirm constant-time query semantics, first bank failure retention,
 * output order rather than register order, and immutable summary ownership.
 * RU: Проверить семантику запросов за постоянное время, сохранение первого
 * отказа банка, порядок выходов, а не регистров, и неизменяемость сводки. */
static void summaries(FVM_Pbj *existing)
{
    unsigned char source[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 2, 1, 9, 0, 8, 'f', 'i', 'r', 's', 't', 0,
        FVM_PBJ_OP_PARAMETER, 255, 1, 8, 0, 8, 'i', 0,
        FVM_PBJ_OP_PARAMETER, 2, 1, 1, 0, 8, 'l', 'a', 's', 't', 0,
        FVM_PBJ_OP_SELECT, 0, 0, 0x80, 0, 0, 0xe4, 0,
        0, 0, 0xe4, 0, 0, 0, 0xe4, 0,
        FVM_PBJ_OP_IF, 0, 0, 0, 0, 0x80, 0xe4, 0,
        FVM_PBJ_OP_ENDIF, 0, 0, 0, 0, 0, 0, 0
    };
    const unsigned char no_output[] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    FVM_Pbj *program = existing;
    FVM_Pbj *corrected = NULL;
    FVM_PbjParameterInfo info, before;
    FVM_PbjRecord select;
    size_t stop = sizeof(source) - 8;
    size_t offset = 123;
    expect(fvm_pbj_open_diagnostic_poll(source, sizeof(source), &program, &offset, NULL,
        refuse_summary, &stop) == FVM_ERROR && program == existing && offset == 123 &&
        fvm_pbj_validate_control_banks(existing) == FVM_OK &&
        fvm_pbj_last_output(existing, &info) == FVM_OK && info.record_index == 2,
        "refused fill cannot alter existing program summary");
    program = NULL;
    expect(fvm_pbj_open(source, sizeof(source), &program, NULL) == FVM_OK &&
        fvm_pbj_last_output(program, &info) == FVM_OK && info.record_index == 3 &&
        info.register_index == 1 && info.name_size == 4 && !memcmp(info.name, "last", 4) &&
        fvm_pbj_validate_control_banks(program) == FVM_INVALID_ARGUMENT,
        "last output and first invalid bank cached, structural open succeeds");
    expect(fvm_pbj_record(program, 4, &select) == FVM_OK && select.opcode == FVM_PBJ_OP_SELECT,
        "locate independent source condition");
    source[select.offset + 5] = 0x80;
    expect(fvm_pbj_open(source, sizeof(source), &corrected, NULL) == FVM_OK &&
        fvm_pbj_validate_control_banks(corrected) == FVM_OK &&
        fvm_pbj_validate_control_banks(program) == FVM_INVALID_ARGUMENT &&
        fvm_pbj_last_output(corrected, &info) == FVM_OK && info.record_index == 3,
        "new open has independent summary, original unchanged");
    fvm_pbj_close(corrected);
    fvm_pbj_close(program);
    program = NULL;
    memset(&before, 0x5a, sizeof(before));
    memcpy(&info, &before, sizeof(info));
    expect(fvm_pbj_open(no_output, sizeof(no_output), &program, NULL) == FVM_OK &&
        fvm_pbj_last_output(program, &info) == FVM_NOT_FOUND &&
        !memcmp(&info, &before, sizeof(info)) &&
        fvm_pbj_validate_control_banks(program) == FVM_OK,
        "absent output leaves caller output untouched");
    fvm_pbj_close(program);
}


/* EN: Construct independent source, exercise all passes and release ownership.
 * RU: Построить независимые исходные данные, проверить проходы и освободить владение. */
int main(void)
{
    FVM_Pbj *program = NULL;
    expect(fvm_pbj_open(code, sizeof(code), &program, NULL) == FVM_OK && program, "open reference");
    decoder(program);
    compiler(program);
    nested();
    summaries(program);
    fvm_pbj_close(program);
    puts("PBJ preparation: 6 passes, refusal, retry, immutable summary and exact result passed");
    return EXIT_SUCCESS;
}
