# Fixes and board-integration sources

[Home](../README.md) · [Process](PROCESS.md) · [Reference-device AI prompt](AI-PROMPT.md) · [Different device?](AI-OTHER-DEVICE.md)

## Choose the right component

| Component | Files | Purpose | Reuse boundary |
| :--- | :--- | :--- | :--- |
| Isolated W1 fixes | [Patches and verifier](../contributions/w1/README.md) | Initialize/bound early-drop TID; request correct station-entry size | Exact pinned driver source; no kernel compatibility port |
| Complete W1 patch | [Linux 6.18 patch](../driver/w1/w1-aml-v1.8.3.3-linux6.18-tvbox.patch) | Kernel API adaptation and downstream defensive changes, including both isolated fixes | Pinned vendor source and matching target kernel; broader than PR #4 |
| S4 CPU clock provider | [C source](../driver/s4-cpuclk/s4-cpuclk.c), [Makefile](../driver/s4-cpuclk/Makefile) | Expose secure-firmware CPU clocks to cpufreq-dt | Matching S4 firmware, DT wiring, regulator and kernel ABI |
| Storage-focused device tree | [tvbox-emmc200.dts](../dtb/tvbox-emmc200.dts) | HS200 eMMC at 200 MHz; SDIO at 100 MHz | Tested Aquário board wiring; does not enable CPU scaling |
| CPU-scaling device tree | [tvbox-cpufreq.dts](../dtb/tvbox-cpufreq.dts) | Storage changes plus clock provider, OPPs, regulator ramp and thermal map | Reference silicon bin 2; includes experimental 1908/1956 MHz OPPs |

Use `sha256sum -c SHA256SUMS` from the repository root to verify the published source artifacts.

Only source artifacts are distributed here. No firmware/RF files, ready-made modules, disk image, credentials or eMMC installer are included. This is not a complete bootable distribution.

## 1. Reproduce the isolated W1 fixes

Follow the [English/Portuguese package instructions](../contributions/w1/README.md). Requirements: Git, Python 3 and an LP64 host C compiler. No root, device access or third-party Python package is needed.

The verifier requires the exact clean tracked source base:

```text
fc5417f19706f85bccb125c1f951c787cf9362f5
```

It applies patches in a temporary copy and tests source-derived host models. Your supplied upstream tree remains unchanged. The allocation request changes from 8 to 32 bytes, but the allocator rounds both to 128 bytes. Do not describe that allocation correction as a demonstrated heap overflow.

The early-drop model checks all 256 stale TID byte values. The original index exceeds the real eight-entry array for 248 values; the fixed model has zero invalid writes. Synthetic classified invalid inputs test the bound; they are not claimed outputs of the real classifier.

## 2. Apply the complete Linux 6.18 W1 patch instead

**Choose one route:** the complete patch already contains both isolated fixes. Do not stack these alternatives in the same source tree. Stop on any conflict.

From this repository root, on the computer:

```bash
TVBOX_REPO="$PWD"
W1_WORK="$(mktemp -d)"
git clone --no-checkout https://github.com/CoreELEC/w1-aml.git "$W1_WORK/upstream"
git -C "$W1_WORK/upstream" checkout --detach fc5417f19706f85bccb125c1f951c787cf9362f5
cd "$W1_WORK/upstream/project_w1"
patch -p1 --dry-run < "$TVBOX_REPO/driver/w1/w1-aml-v1.8.3.3-linux6.18-tvbox.patch"
# Continue only if the dry run succeeds:
patch -p1 < "$TVBOX_REPO/driver/w1/w1-aml-v1.8.3.3-linux6.18-tvbox.patch"
```

The application directory matters: the full patch is relative to `project_w1`; isolated patches are relative to the repository root.

For compilation, set `KDIR` to a prepared build tree matching the target image, configuration, exported symbols and symbol CRCs when enabled. A generic mainline tree or matching version string alone does not establish compatibility.

```bash
# Still inside the patched project_w1 directory; KDIR must already be set.
make -C "$KDIR" M="$PWD/vmac" ARCH=arm64 LLVM=1 LOCALVERSION=-meson64 modules
```

Expected W1 outputs include `vlsicomm.ko` and `aml_sdio.ko`. The separate PWM clock helper is from [Moxnatiy's port](https://github.com/Moxnatiy/tvbox-wifi-fix/tree/2b2450d0184aba4d01501494e67bf5d0eba4b0e4), not supplied here. RF files must come from the correct device and remain subject to their own rights.

The historical build workflow sometimes permitted modpost warnings with `KBUILD_MODPOST_WARN=1`. That may produce a file despite unresolved symbols. Do not mistake it for a loadable or validated module; resolve ABI and symbol issues before deployment.

## 3. Build the S4 clock provider

From this repository root, using the same matching `KDIR`:

```bash
make -C driver/s4-cpuclk KDIR="$KDIR"
modinfo -F vermagic driver/s4-cpuclk/s4-cpuclk.ko
```

The reference vermagic was `6.18.55-meson64 SMP preempt mod_unload aarch64`. It is necessary, not sufficient, for compatibility. The source declares GPL-2.0 and credits LibreELEC's secure-clock work. It registers the `tvbox,s4-cpu-clkc` DT provider, while `cpufreq-dt` supplies the frequency-scaling interface.

A module alone is insufficient: validate firmware SMC services, CPU supply, silicon bin, voltage table and regulator ramp delay. Do not load it into a different board based only on an S905W2 label.

## 4. Compile the device trees without installing them

The DTS files were decompiled and edited from the devmfc `s905w2_generic_slow` DTB. They retain numeric phandles and do not represent a clean upstream device-tree submission.

```bash
DTS_OUT="$(mktemp -d)"
dtc -I dts -O dtb -o "$DTS_OUT/tvbox-emmc200.dtb" dtb/tvbox-emmc200.dts
dtc -I dts -O dtb -o "$DTS_OUT/tvbox-cpufreq.dtb" dtb/tvbox-cpufreq.dts
```

Both sources compile, but emit warnings involving clocks, resets, sound DAI references, addresses and bus nodes. Successful compilation does not validate wiring, bootability or binding compliance. Warning counts depend on the `dtc` version; see [validation](VALIDATION.md).

**The published cpufreq DTS is an experimental historical source.** It includes `opp-1908000000` and `opp-1956000000` as ordinary operating points, not opt-in turbo modes. Before a conservative reproduction, remove both complete nodes from a working copy and recompile. Do not rely only on a userspace cap after boot. Check the remaining voltage table against the actual silicon bin; this file describes bin 2.

At 1956 MHz one test reached 80 °C in two minutes, and a later unexplained crash remains unresolved. At 2004 MHz the unit locked up. No cross-board or long-term stability guarantee is made, including at 1800 MHz.

## 5. Deployment is a separate operation

These commands build artifacts on the computer; they do not deploy anything. Before deployment, preserve the old modules and DTB, prepare reliable removable boot media, verify recovery and confirm kernel compatibility. Never unload active `aml_sdio`/`vlsicomm` modules during this workflow; module removal failed in the local integration.

Do not change eMMC partitions or the U-Boot environment using generic instructions. No eMMC installer is supplied here. CPU clock, SDIO and eMMC changes must be tested separately with bounded workloads and redacted logs.

## Licensing and contributions

See [LICENSE](../LICENSE) for original prose and [source notices](../SOURCE-NOTICES.md) for code and derived artifacts. Documentation licensing does not relicense upstream work. Keep credits and existing notices when reusing sources.

Report the chosen route, exact commits, kernel/configuration, compiler, ABI checks, test duration, temperatures and errors. Distinguish patch application, host models, module compilation and device tests. The first two are checked here; fresh module builds and hardware validation are not claimed.
