// engine/tests/core/foresight_budget_test.cpp - pure host tests for STRATA_FS_SLOTS parsing
// and late-VRAM allocation clamping against vram_guard::kLowMib (no GPU required).
#include "strata/core/foresight_swap.hpp"
#include "strata/core/vram_guard.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <vector>

namespace {

using strata::core::clamp_foresight_slots;
using strata::core::parse_foresight_slots;
namespace vg = strata::core::vram_guard;

constexpr uint64_t kMiB = 1ULL << 20;

void require(bool cond, const char* msg) {
    if (!cond) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        std::exit(1);
    }
}

void test_parse_off_and_invalid() {
    require(parse_foresight_slots(nullptr, 1).empty(), "nullptr must disable swap");
    require(parse_foresight_slots("", 1).empty(), "empty string must disable swap");
    require(parse_foresight_slots("0", 1).empty(), "zero must disable swap");
    require(parse_foresight_slots("-4", 1).empty(), "negative scalar must disable swap");
    require(parse_foresight_slots("0,0", 2).empty(), "all-zero list must disable swap");
    require(parse_foresight_slots("abc", 1).empty(), "non-numeric must disable swap");
    require(parse_foresight_slots("2", 0).empty(), "zero cards must return empty");
    require(parse_foresight_slots("2", 1, 0).empty(), "max_slots=0 must return empty");
}

void test_parse_scalar_and_per_card() {
    // Single MI50 scalar
    require(parse_foresight_slots("2", 1) == std::vector<int>{2}, "scalar single card");
    // Scalar broadcast across cards
    require(parse_foresight_slots("3", 2) == (std::vector<int>{3, 3}), "scalar broadcast");
    // Explicit per-card list
    require(parse_foresight_slots("2,8", 2) == (std::vector<int>{2, 8}), "per-card list");
    require(parse_foresight_slots(" 2 , 0 ", 2) == (std::vector<int>{2, 0}), "whitespace and zero second card");
    // Negative entry clamped to 0 while positive card survives
    require(parse_foresight_slots("-1,4", 2) == (std::vector<int>{0, 4}), "negative clamped to zero");
    // Upper cap at max_slots (64)
    require(parse_foresight_slots("128,65", 2) == (std::vector<int>{64, 64}), "upper cap 64");
    // Fewer entries than cards repeats last entry; extra entries truncated
    require(parse_foresight_slots("3,1", 3) == (std::vector<int>{3, 1, 1}), "short list extends with last");
    require(parse_foresight_slots("4,2,9", 2) == (std::vector<int>{4, 2}), "long list truncates");
}

void test_clamp_against_low_vram_line() {
    const int64_t low = vg::kLowMib;   // 512 MiB Linux, 1024 MiB Windows

    // Plenty of headroom: all asked slots granted
    require(clamp_foresight_slots(4, 50 * kMiB, (uint64_t) (low + 300) * kMiB, low) == 4,
            "plenty of headroom grants all asked slots");

    // Exact boundary: 4 * 50 = 200 MiB fits leaving exactly `low` MiB free
    require(clamp_foresight_slots(4, 50 * kMiB, (uint64_t) (low + 200) * kMiB, low) == 4,
            "exact fit on low-VRAM floor grants all");
    require(clamp_foresight_slots(4, 50 * kMiB, (uint64_t) (low + 200) * kMiB - 1, low) == 3,
            "one byte below exact fit clamps down by one slot");

    // Historical milpster bug (#239663): asked 8 slots (~37 MiB/slot = 296 MiB) on a card with 433 MiB free.
    // On Linux (512 MiB low line), 433 MiB is already below floor -> 0 slots granted, no late cudaMalloc.
    require(clamp_foresight_slots(8, 37 * kMiB, 433 * kMiB, 512) == 0,
            "below 512 MiB floor must grant 0 slots");
    // With 600 MiB free on Linux, budget = 88 MiB -> 2 slots (74 MiB), leaving 526 MiB >= 512 MiB.
    require(clamp_foresight_slots(8, 37 * kMiB, 600 * kMiB, 512) == 2,
            "600 MiB free with 37 MiB/slot grants 2 slots leaving >=512 MiB");

    // At or below floor -> 0
    require(clamp_foresight_slots(2, 10 * kMiB, (uint64_t) low * kMiB, low) == 0,
            "free == floor grants 0");
    require(clamp_foresight_slots(2, 10 * kMiB, 0, low) == 0,
            "free == 0 grants 0");
}

void test_clamp_edge_cases_and_overflow() {
    require(clamp_foresight_slots(0, 32 * kMiB, 4096 * kMiB, 512) == 0, "asked=0 -> 0");
    require(clamp_foresight_slots(-5, 32 * kMiB, 4096 * kMiB, 512) == 0, "asked<0 -> 0");
    require(clamp_foresight_slots(3, 0, 100 * kMiB, 512) == 3, "per_slot=0 keeps asked");
    // Large per_slot_bytes must not overflow asked * per_slot_bytes
    const uint64_t huge = std::numeric_limits<uint64_t>::max() / 2;
    require(clamp_foresight_slots(64, huge, 16384 * kMiB, 512) == 0,
            "huge per_slot_bytes must clamp cleanly to 0 without overflow");
    // Zero or negative low_mib disables floor without underflow
    require(clamp_foresight_slots(4, 100 * kMiB, 250 * kMiB, 0) == 2, "low_mib=0 uses full free_bytes");
    require(clamp_foresight_slots(4, 100 * kMiB, 250 * kMiB, -10) == 2, "negative low_mib treated as 0");
}

}  // namespace

int main() {
    test_parse_off_and_invalid();
    test_parse_scalar_and_per_card();
    test_clamp_against_low_vram_line();
    test_clamp_edge_cases_and_overflow();
    std::printf("foresight_budget_test: PASS\n");
    return 0;
}
