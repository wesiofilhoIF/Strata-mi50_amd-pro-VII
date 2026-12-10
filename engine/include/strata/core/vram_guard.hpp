// engine/include/strata/core/vram_guard.hpp - opt-in per-GPU VRAM reserve guard.
//
// MIT License
// Ported from milpster/strata-dflash2-gfx906-mixed-rocm-cuda
// (commits ce210ea4eaf95bb68824c8357ebb4b9021b18af7 and 13269309b76a35910cfa13ba86c4b1d9422a06aa).
//
// When a card reports less free VRAM than the request-start warning's low line (kLowMib below,
// shared with generate.cpp's kVramSafeMib so the two cannot drift), THAT card's reserve floor grows
// by one step (64 MiB by default) and the engine's reclaim donor is asked to free a step's worth.
// The floor never shrinks on its own (hysteresis) and growth stops at +STRATA_VRAM_GUARD_MAX_MIB
// over the card's boot floor.
//
// STRATA_VRAM_GUARD=1 enables; unset or any other value leaves the guard inert (one relaxed atomic
// load at each check site). STRATA_VRAM_GUARD_STEP_MIB (default 64) and STRATA_VRAM_GUARD_MAX_MIB
// (default 4096) tune the step size and growth cap.
//
// The check sites (Verifier::capture, MtpDrafter::draft wait, conversation_copy::copy_nonblocking)
// own the device reads: this module makes no CUDA/HIP calls, so the host test
// (tests/core/core_vram_guard_test.cpp) links its TU with no GPU runtime.
#ifndef STRATA_CORE_VRAM_GUARD_H
#define STRATA_CORE_VRAM_GUARD_H

#include <cstdint>

namespace strata::core::vram_guard {

/// The low line the request-start warning reads (#2065): under it the driver can page GPU memory to
/// system RAM and a window may never finish. WDDM pages instead of failing, so the line sits higher.
/// Single definition shared by this guard, generate.cpp's kVramSafeMib, and ForesightSwap::init.
inline constexpr int64_t kLowMib =
#ifdef _WIN32
    1024;
#else
    512;
#endif

/// One relaxed atomic load: the STRATA_VRAM_GUARD=1 switch, off unless the env says exactly "1".
bool enabled();

/// Overrides the env knobs (tests call this; afterwards the env is ignored). `min_step_ms` is the
/// window between two steps on one card so a tight check loop cannot walk the floor to the cap in
/// seconds.
void configure(bool on, int64_t step_mib, int64_t max_growth_mib, int64_t min_step_ms);

/// The engine's per-card reclaim donor: free about `want_mib` on `device` and return the MiB it
/// actually freed. It runs on the check path OUTSIDE the guard's state lock (serialized on the
/// donor's own mutex). While it runs, check() answers nothing-to-do on that thread, so the donor's
/// own probes cannot recurse or deadlock. It must not allocate. nullptr (default) grows the floor
/// and logs that nothing was reclaimed.
using Reclaim = int64_t (*)(int device, int64_t want_mib);
void set_reclaim(Reclaim fn);

/// Publishes the card's static boot reserve (--vram-reserve-mib): the floor starts there and the
/// cap counts growth over it. Idempotent; a rising value lifts the floor, nothing lowers it.
void set_base_mib(int device, int64_t base_mib);

int64_t base_mib(int device);    ///< the boot floor the card started from
int64_t floor_mib(int device);   ///< the card's current reserve floor (never lower than the base)
int64_t steps(int device);       ///< how many times the card's floor has stepped up

/// The probe the check sites call with the card's CURRENT free MiB (check sites read the device
/// themselves and skip everything when disabled). A card under kLowMib steps its floor by up to
/// one step (clamped to base + max_growth) unless the cap, step window or switch stops it, and
/// asks the donor for the clamped amount. Returns true while the card is still under kLowMib;
/// false when there is nothing to guard.
bool check(int device, int64_t free_mib);

/// Forgets the device's history (tests, between cases).
void reset(int device);

}  // namespace strata::core::vram_guard

#endif
