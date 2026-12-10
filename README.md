# Strata MI50 / Radeon Pro VII

> **Status (2026-12-09 — Discontinued):** Work on this fork has stopped because the author changed his mind about the AMD Instinct MI50 / Radeon Pro VII (`gfx906`) GPU. The repository and its experimental branches are published as-is for reference only, with no hardware validation planned.

An experimental fork of [Strata](https://github.com/Niko1221/Strata) for investigating compatibility and inference optimizations on AMD **Instinct MI50** and **Radeon Pro VII** GPUs, both based on Vega 20 / `gfx906`.

## Current status

- **Project status:** discontinued as of 2026-12-09 — the author changed his mind about getting/using the MI50 / Radeon Pro VII GPU.
- **Linux / CachyOS / Arch:** target platform used for offline compile-only checks.
- **Windows:** out of scope.
- **MI50 / Pro VII:** never tested on physical hardware in this fork, and no hardware test is planned.
- **Results:** no benchmark or proof of working inference on `gfx906` hardware has been published.
- **Published branches (as-is, unverified on physical GPU):**
  - `gfx906/mi50-bringup` (`f1d7e20c4`) — v0.2.29 base (`3f72fa282`) with HIP compat configure/compile/link fixes, rocBLAS FP16 fallback, opt-in `STRATA_MMVQ_WAVE_R`, inventory script, and bring-up runbook. Compiled and linked offline for `gfx906` under ROCm 10.2.0.
  - `gfx906/w64-optin` (`497407e85`) — PR `#8897` Wave64 optimizations ported behind 14 default-off flags on top of `gfx906/mi50-bringup`. Compiled and linked offline for `gfx906`.
  - `gfx906/milpster-vram-dflash2` (`c021e5c10`) — partial WIP checkpoint on top of `gfx906/mi50-bringup` (DFlash2 HIP stream defaults, opt-in `STRATA_VRAM_GUARD`, and ForesightSwap late-VRAM clamp / per-card `STRATA_FS_SLOTS`; host CPU unit tests passed, full HIP engine build not run on this branch).

Nothing in this repository should be read as a ready-to-install release or a guarantee of performance.

## Goal

The goal is to make `gfx906` support a verifiable path:

1. Detect the card on Linux and confirm that ROCm recognizes it as `gfx906`.
2. Build the engine with the `gfx906` HIP/compat backend.
3. Run the engine directly in a short test.
4. Verify numerical correctness and the absence of memory failures.
5. Measure real performance changes before recommending any optimization.

Getting the card working comes first. Speed improvements come after validation.

## Project base

Initial development uses upstream release **v0.2.29**, identified by commit:

```text
3f72fa282604d2405e00a73c928c5076bc0c0df0
```

This fork preserves the MIT license and upstream credits. Models and external components may have their own terms.

## Getting the code

On Linux, with `gh`:

```bash
gh repo clone wesiofilhoIF/Strata-mi50_amd-pro-VII
cd Strata-mi50_amd-pro-VII
```

With `git`:

```bash
git clone https://github.com/wesiofilhoIF/Strata-mi50_amd-pro-VII.git
cd Strata-mi50_amd-pro-VII
```

There is no release, installer, AppImage, or package validated for this fork. Upstream installers do not install this project's changes and must not be treated as proof of MI50 compatibility.

## Initial GPU diagnostics

Once the card is connected, check what the system sees first:

```bash
lspci -nn | grep -Ei '1002:66a1|1002:66af|1002:66a0|vega|instinct|mi50|radeon vii'
ls -l /dev/kfd /dev/dri/renderD* 2>/dev/null
rocminfo | grep -E 'Marketing Name|Name:[[:space:]]+gfx|Uuid|Device Type'
```

The system is ready for the first test when `rocminfo` shows a `gfx906` GPU and its UUID. That UUID will be used to isolate the MI50 from any other GPU.

## Planned build

The reference command for code on the development branch is:

```bash
cmake -S engine -B build/gfx906 -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DSTRATA_HIP_GFX906=ON \
  -DCMAKE_HIP_ARCHITECTURES=gfx906 \
  -DSTRATA_GEOMETRY=q4_lite \
  -DSTRATA_BUILD_TESTS=OFF

cmake --build build/gfx906 -j "$(nproc)"
```

This is a build plan, not a validated result. The executable name and location must be confirmed in the published branch.

## GPU isolation

Before running the engine, select the MI50 by identity rather than PCI index:

```bash
export ROCR_VISIBLE_DEVICES='<MI50_UUID>'
```

Then confirm that only the MI50 appears in the process. This prevents another card from being selected by accident after a reboot, kernel update, or slot change.

## Correctness and performance

Experimental changes must land as options that are off by default. For each change, the test must record:

- commits and versions of the engine, ROCm, LLVM, and libraries;
- visible GPU, UUID, and actual architecture;
- arguments and environment variables received by the engine;
- model and weight files actually used;
- presence or absence of errors, NaN, Inf, and corruption;
- prefill and decode timings measured separately;
- repeated comparison against the reference version.

A faster microkernel does not imply a faster end-to-end result. A change will only be accepted when it preserves correctness and improves the measured scenario on the MI50 itself.

## Status of changes

Changes published across the experimental branches above include:

- a CMake configuration fix and compile/link fixes for `STRATA_HIP_GFX906=ON` builds (`gfx906/mi50-bringup`);
- mapping of missing HIP symbols and an opt-in FP16 rocBLAS fallback path (`gfx906/mi50-bringup`);
- the `STRATA_MMVQ_WAVE_R` option for multirow Wave64 MMVQ operations and PR `#8897` Wave64 optimizations behind default-off flags (`gfx906/w64-optin`);
- a partial WIP checkpoint for DFlash2 HIP defaults, opt-in `STRATA_VRAM_GUARD`, and ForesightSwap late-VRAM clamping (`gfx906/milpster-vram-dflash2`);
- a read-only inventory script for PCI, ROCm, and GPU diagnostics.

These branches were pushed as-is when work stopped because the author changed his mind about the MI50 / Radeon Pro VII GPU. None of them have been validated on physical `gfx906` hardware, and this is not a stable release.

## Credits

Fork of [Niko1221/Strata](https://github.com/Niko1221/Strata). The original README was replaced to keep this repository focused on Linux and `gfx906`. See the [MIT license](LICENSE) and upstream materials for full credits.
