# Strata MI50 / Radeon Pro VII

An experimental fork of [Strata](https://github.com/Niko1221/Strata) for investigating compatibility and inference optimizations on AMD **Instinct MI50** and **Radeon Pro VII** GPUs, both based on Vega 20 / `gfx906`.

## Current status

- **Linux / CachyOS / Arch:** target platform.
- **Windows:** out of scope.
- **MI50 / Pro VII:** not yet tested in this fork. The card has been purchased and will be verified when it arrives.
- **Results:** no benchmark, validated final build, or proof of working inference has been published yet.
- **`main` branch:** contains this README and the upstream code; local experimental changes have not been published yet.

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

Locally prepared changes include:

- a CMake configuration fix for `STRATA_HIP_GFX906=ON` builds;
- mapping of missing HIP symbols and an FP16 rocBLAS fallback path;
- the `STRATA_MMVQ_WAVE_R` option for multirow Wave64 MMVQ operations;
- a read-only inventory script for PCI, ROCm, and GPU diagnostics.

These changes still need to be published on a branch and validated on the card. They are not a stable release.

## Credits

Fork of [Niko1221/Strata](https://github.com/Niko1221/Strata). The original README was replaced to keep this repository focused on Linux and `gfx906`. See the [MIT license](LICENSE) and upstream materials for full credits.
