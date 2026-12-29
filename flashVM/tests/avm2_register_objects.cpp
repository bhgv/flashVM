/* Copyright (c) 2026 bhgv
 * EN: Exercise typed instance fields and changing virtual callees in one live AVM2 method.
 * RU: Проверить типизированные поля и смену виртуального метода в одном сеансе AVM2.
 */
#include "avm2_register_object_fixture.hpp"

namespace
{


bool verify(Access access, bool require, unsigned long limit, bool branching = false)
{
    const Bytes swf = image(access, false, branching);
    const char *expected[] = {"4", "-6", "3", "11.5", "-6", "3", "4", "-6", "3", "4", "-6", "3", "11.5", "-6", "3"};
    const char *conditional[] = {"3", "-6", "3", "7.5", "-6", "3", "3", "-6", "3", "3", "-6", "3", "7.5", "-6", "3"};
    const char *const *sequence = branching ? conditional : expected;
    const char *aliased[] = {"9", "-6", "3", "9"};
    const char *distinct[] = {"4", "-6", "3", "5"};
    Observation baseline;
    unsigned long baseline_work = 0;
    for (size_t mode = 0; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        Observation observed = Observation();
        unsigned long work;
        const FVM_Result status = playback(swf, Modes[mode], limit, observed, work);
        const char *single[] = {"3", "-2", "4294967295", "3", "-2", "4294967295", "3", "-2", "4294967295",
            "3", "-2", "4294967295", "3", "-2", "4294967295"};
        const char *display[] = {"4", "-6", "3", "4", "-6", "3", "4", "-6", "3", "4", "-6", "3", "4", "-6", "3"};
        bool correct = limit ? observed.lines.empty() && observed.active && work == limit :
            access == Forward ? observed.lines == std::vector<std::string>(single, single + 15) :
            access == DisplaySlots ? observed.lines == std::vector<std::string>(display, display + 15) :
            access == Aliased ? observed.lines == std::vector<std::string>(aliased, aliased + 4) :
            access == Distinct ? observed.lines == std::vector<std::string>(distinct, distinct + 4) :
            observed.lines == std::vector<std::string>(sequence, sequence + 15);
        correct = correct && (mode == 0 || (baseline.work == observed.work && baseline_work == work));
        if (require && !limit && mode == 2)
        {
            const unsigned long fallback = branching ? 3 : 5;
            const unsigned long legacy_iteration_fallback[] = {1, fallback, 1, 1, fallback};
            correct = correct && (access == Forward ? observed.entries == std::vector<unsigned long>(5, 0) &&
                observed.regions == std::vector<unsigned long>(5, 1) :
                access == DisplaySlots ? observed.entries == std::vector<unsigned long>(5, 1) :
                two_receivers(access) ? observed.entries == std::vector<unsigned long>(1, 1) :
                observed.entries == std::vector<unsigned long>(legacy_iteration_fallback, legacy_iteration_fallback + 5));
        }
        if (!correct || status != (limit ? FVM_ERROR : FVM_OK))
        {
            std::fprintf(stderr, "AVM2 field case %d, mode %d, status %d, guest work %lu\n",
                access, Modes[mode], status, work);
            for (size_t i = 0; i < observed.lines.size(); ++i)
            {
                std::fprintf(stderr, "trace %s\n", observed.lines[i].c_str());
            }
            for (size_t i = 0; i < observed.entries.size(); ++i)
            {
                std::fprintf(stderr, "native %lu regions %lu work %lu\n", observed.entries[i], observed.regions[i],
                    observed.work[i]);
            }
            return false;
        }
        if (!mode)
        {
            baseline = observed;
            baseline_work = work;
        }
    }
    return true;
}


/* EN: Stop at each guest instruction budget, including inside the original callee.
 * RU: Остановиться на каждой границе бюджета, включая команды исходного метода. */
bool verify_work(Access access, bool branching)
{
    const Bytes swf = image(access, false, branching);
    Observation full = Observation();
    unsigned long total = 0;
    if (playback(swf, Modes[0], 0, full, total) != FVM_OK)
    {
        return false;
    }
    for (unsigned long limit = 1; limit <= total; ++limit)
    {
        Observation ref = Observation();
        unsigned long work = 0;
        const FVM_Result status = playback(swf, Modes[0], limit, ref, work);
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            Observation observed = Observation();
            unsigned long actual = 0;
            if (playback(swf, Modes[mode], limit, observed, actual) != status || actual != work ||
                ref.lines != observed.lines || ref.active != observed.active)
            {
                std::fprintf(stderr, "field case %d mode %d diverged at work limit %lu\n", access, Modes[mode], limit);
                return false;
            }
        }
    }
    return true;
}

bool benchmark(Access access, bool branching = false)
{
    const Bytes swf = image(access, true, branching);
    const unsigned long expected_work = branching ? 870054 : 930050;
    const unsigned long calls = branching ? (BenchmarkIterations + 1) / 2 : BenchmarkIterations;
    const char *answer = branching ? "7502" : "15002";
    const char *names[] = {"interpreter", "legacy", "register"};
    Observation baseline;
    for (size_t mode = 0; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        Observation observation = Observation();
        unsigned long work;
        if (playback(swf, Modes[mode], 0, observation, work) != FVM_OK ||
            observation.samples.size() != BenchmarkCalls || observation.lines.size() != BenchmarkCalls * 3 ||
            observation.work != std::vector<unsigned long>(BenchmarkCalls, expected_work) ||
            observation.entries != std::vector<unsigned long>(BenchmarkCalls,
                mode == 0 ? 0 : mode == 1 ? calls : 1) ||
            (mode && (baseline.lines != observation.lines || baseline.work != observation.work)))
        {
            return false;
        }
        for (size_t i = 0; i < BenchmarkCalls; ++i)
        {
            if (observation.lines[3 * i] != answer)
            {
                return false;
            }
        }
        if (!mode)
        {
            baseline = observation;
        }
        std::sort(observation.samples.begin() + 1, observation.samples.end());
        std::printf("%s %s %.3f ms work=%lu result=%s native=%lu\n",
            branching ? "named-branch" : access == Named ? "named" : "positional", names[mode],
            observation.samples[BenchmarkCalls / 2], observation.work.back(), observation.lines.front().c_str(),
            observation.entries.back());
    }
    return true;
}

/* EN: Sample live methods on a fixed workload after one full warmup.
 * RU: Замерить методы на одинаковой нагрузке после одного полного прогрева. */
bool benchmark_members(Access access, const char *label, unsigned long iterations)
{
    const Bytes swf = image(access, true, false, true);
    const char *const modes[] = {"interpreter", "legacy", "register"};
    const size_t values = access == Aliased ? 4 : 3;
    Observation baseline;
    unsigned long baseline_work = 0;
    for (size_t mode = 0; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        Observation observed = Observation();
        unsigned long work = 0;
        if (playback(swf, Modes[mode], 0, observed, work) != FVM_OK ||
            observed.samples.size() != MemberCalls || observed.lines.size() != MemberCalls * values ||
            observed.lines.empty() || observed.lines.front() != (access == Aliased ? "6147" : "2050") ||
            (mode && (baseline.lines != observed.lines || baseline.work != observed.work || baseline_work != work)))
        {
            std::fprintf(stderr, "benchmark %s %s parity failure, first=%s work=%lu\n", label, modes[mode],
                observed.lines.empty() ? "" : observed.lines.front().c_str(), work);
            return false;
        }
        if (!mode)
        {
            baseline = observed;
            baseline_work = work;
        }
        std::sort(observed.samples.begin() + 1, observed.samples.end());
        std::printf("%s %s %.4f ms, %lu iterations, %lu work, %lu native entries\n",
            label, modes[mode], observed.samples[1 + (MemberCalls - 1) / 2], iterations,
            observed.work.back(), observed.entries.back());
    }
    return true;
}

}

int main(int argc, char **argv)
{
    const bool measure = argc == 2 && std::strcmp(argv[1], "--benchmark") == 0;
    const bool require = argc == 2 && std::strcmp(argv[1], "--require-register-objects") == 0;
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-members") == 0)
    {
        return benchmark_members(Named, "Inherited", MemberIterations) &&
            benchmark_members(Aliased, "Aliased", MemberIterations) &&
            benchmark_members(FieldCall, "Field call", MemberIterations) &&
            benchmark_members(VoidCall, "Void call", MemberIterations) &&
            benchmark_members(DisplaySlots, "Display slots", MemberIterations) ? 0 : 1;
    }
    if (measure)
    {
        return fvm_jit_available() && benchmark(Positional) && benchmark(Named) && benchmark(Named, true) ? 0 : 1;
    }
    for (int access = Named; access <= DisplaySlots; ++access)
    {
        if (!verify(static_cast<Access>(access), require, 0))
        {
            return 1;
        }
    }
    if (!verify(Named, require, 120) || !verify(Named, require, 0, true) || !verify(Named, require, 120, true))
    {
        return 1;
    }
    if (!verify(VoidCall, require, 0, true) || !verify(FieldCall, require, 0, true) ||
        !verify_work(Aliased, false) || !verify_work(FieldCall, true) || !verify_work(VoidCall, false) ||
        !verify_work(DisplaySlots, false) || !verify_work(Forward, false))
    {
        return 1;
    }
    std::puts("PASS AVM2 typed fields, virtual dispatch, receiver alias and exact guest work");
    return 0;
}
