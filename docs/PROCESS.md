# From TV box to Debian server

[Home](../README.md) · [Português](../README.pt-BR.md) · [Русский](../README.ru.md) · [简体中文](../README.zh-CN.md) · [AI prompt](AI-PROMPT.md)

This is the engineering account and a staged research workflow. Selected [source fixes, clock-provider code and board DTS](FIXES.md) are included, but this is not a complete installation kit. Firmware, prebuilt modules and an eMMC installer are not supplied. Do not substitute guessed files or generic flash commands.

## 1. The target and the starting point

The tested device was an **Aquário STV-3000 Plus**, with Amlogic S905W2 / Meson S4, four Cortex-A35 cores identified on the unit, 2 GB RAM, 16 GB-class eMMC and Amlogic W1 SDIO Wi-Fi. Ethernet is 100 Mbit/s and USB is 2.0. Components and wiring may change between board revisions.

The goal was a small headless Debian server that boots without repeated manual intervention. GPU acceleration, Android applications and media playback were outside this work.

The selected base was:

```text
Devmfc_Debian-Trixie_6.18.55-meson64_Minimal-26.10.04.img.xz
Release: v6.18.55
Kernel: 6.18.55-meson64
Architecture: aarch64
```

Obtain the base from [devmfc releases](https://github.com/devmfc/debian-on-amlogic/releases/tag/v6.18.55). The integration described here is tied to that kernel. Verify the publisher's available checksums. Change default credentials before exposing a device to a network.

**Why this base:** it could boot through the factory U-Boot and provided Debian/glibc compatibility. The project used external modules and device-tree work rather than rebuilding the kernel: the exact kernel's S4 changes were not available as a complete matching public source tree during this work.

## 2. Establish identity and recovery first

Before changing the device, identify the board revision, Android device tree, Wi-Fi chip, power/reset GPIOs, RF files, CPU regulator and storage layout. Record the original versions and hashes locally. Do not publish device identifiers or credentials.

Prepare a known-good removable boot medium. Preserve a full storage backup, hardware boot partitions and the original U-Boot environment, and verify the backup hashes. Store an independent copy outside the device. A backup without a known restoration path is not a recovery plan.

On the tested board, bootloader data occupies the first 4 MiB of the eMMC user area and hardware `boot0`/`boot1` partitions. A GPT partition table would overwrite early sectors containing bootloader data. This is why generic installation commands were unsuitable.

**Gate:** do not write internal storage until the actual device layout and recovery path are established. Device names and offsets from another unit are not evidence.

## 3. Boot from removable media

Start with the matching Debian release on a reliable USB medium. Validate serial/HDMI access as available, storage errors, networking and kernel logs. Slow or failing removable media can look like a kernel problem.

The initial generic configuration had eMMC errors, incomplete CPU clock support and no working mainline W1 Wi-Fi driver. A slower DTB could boot but reduced throughput. These were separate problems, not a single tuning knob.

**Gate:** establish a stable baseline before adding driver patches, changing CPU operating points or migrating storage.

## 4. Bring up the W1 driver

The W1 is a vendor SDIO device. The integration used the [CoreELEC W1 source](https://github.com/CoreELEC/w1-aml) and [Moxnatiy's Linux 6.18 port/PWM-clock work](https://github.com/Moxnatiy/tvbox-wifi-fix). The device's own Android supplied the RF configuration, kept local.

Three layers must remain distinct:

1. **Kernel compatibility:** adapt the vendor driver to the image kernel.
2. **Source fixes:** repair the early TX-drop TID handling and station-entry allocation request.
3. **Board integration:** power/reset GPIOs, SDIO clock, PWM clock and RF settings.

### The early-drop defect

`wifi_mac_hardstart()` can jump to its drop handler before `wifi_mac_classify()` initializes the driver's TID in `skb->cb`. The old handler uses this stale byte to index an eight-entry statistics array.

A stale TID of 8–255 addresses outside that logical array. The fix initializes TID before early exits and checks the index before updating the counter. Early unclassified drops are counted as TID 0. Packet release and normal drop counting remain intact.

### The allocation correction, with its limit

`wifi_mac_free_sta()` requests `sizeof(struct nsta_entry *)` instead of `sizeof(struct nsta_entry)`. This is an incorrect size expression, but the allocator rounds both the 8-byte pointer request and the 32-byte structure request to **128 bytes** on the pinned AArch64 source.

Therefore, this allocation is **not a demonstrated heap overflow** on that revision. The fix states the correct object size and removes dependence on rounding. Do not repeat the earlier, incorrect claim of a 24-byte overwrite into `kmalloc-8`.

### Reproduce the isolated fixes on a computer

The [pinned public reproduction package](https://github.com/leandroxse/w1-aml/tree/873f93650420a6b65b5f8e881179cf945fb7f64c/contributions/w1) contains standalone patches, instructions and a host verifier. Use the README from that exact revision.

```text
CoreELEC source base: fc5417f19706f85bccb125c1f951c787cf9362f5
Source branch: v1.8.3.3_20260310-w1
Reproduction package revision: 873f93650420a6b65b5f8e881179cf945fb7f64c
```

The branch is mutable; pin the commit. Do not apply the small patches again if a downstream patch already includes them.

Recorded host-model result: 248 of 256 stale byte values address outside the original eight-entry array; zero do after the modeled fix. This establishes the source-level condition, **not** hardware stability, a kernel build or a KASAN result. The isolated patch series still needs hardware validation.

**Gate:** compile for the exact target ABI before loading modules. For this image the expected vermagic was `6.18.55-meson64 SMP preempt mod_unload aarch64`. Never unload an active W1 module during this workflow; the integration encountered crashes on removal. Replace files and reboot through a recovery-capable path.

## 5. Resolve CPU scaling separately

The base kernel did not register the S4 CPU clock needed for cpufreq, leaving the CPU at the bootloader's 1512 MHz. An external `s4-cpuclk` provider adapted LibreELEC's secure-firmware clock approach, then used standard `cpufreq-dt` with board-specific operating points.

Clock changes use firmware SMC calls. The device tree must also describe the actual voltage regulator, silicon bin and voltage ramp delay. Copying a frequency without that wiring is not a valid port.

For initial reproduction, use factory-supported operating points, at most **1800 MHz for this reference unit**. The local integration explored 1908/1956 MHz, but those values are experimental:

| Experiment | Observation | Interpretation |
| :--- | :--- | :--- |
| 1800 MHz, three-minute load test | Peak 64.1 °C in that run; no recorded error | Short local test only |
| 1956 MHz, two-minute hash test | Peak 80 °C | Limited thermal margin; not a default |
| Later operation after a 1956 MHz test | Unexplained crash | Cause unresolved |
| 2004 MHz | Lockup | Rejected |

Different starting temperatures and workloads prevent direct comparison between every run. A passing short test does not establish long-term reliability. A conservative reproduction must omit experimental operating points from its DTB rather than depend solely on a userspace cap after boot.

**Gate:** validate scaling, regulator sequencing, temperatures and calculation correctness without simultaneously changing Wi-Fi or storage settings.

## 6. Validate storage, then consider eMMC

A board-specific DTB enabled eMMC HS200 at 200 MHz and SDIO at 100 MHz on the tested unit. These clocks are observations from that board, not universal settings. Validate signal integrity, repeated reads/writes and kernel logs independently.

The project then moved Linux to eMMC and changed only `bootcmd` in the U-Boot environment, retaining the factory bootloader. Boot preference was removable USB, then eMMC, then Android. Partition changes can affect whether Android remains usable; do not treat that fallback as a substitute for a verified backup.

The local installer checked protected bootloader regions by hash before and after the operation. The procedure and offsets were specific to the Aquário layout. This documentation intentionally contains no generic command to overwrite an eMMC or U-Boot environment.

**Gate:** if a verified board-specific installer and its source are unavailable, stop at removable-media boot. Never substitute a similarly named distribution installer.

## 7. Add observability and recovery

The integration added persistent journal storage, hardware watchdog, automatic restart after panic, a boot guard with a known-good Wi-Fi driver and a Wi-Fi recovery check. Kernel packages were pinned to avoid breaking external-module ABI compatibility.

DRAM did not survive the tested device's reset, so pstore/ramoops could not be relied on for post-reset evidence. Persistent logs and boot health records were used instead.

Historical deliberate fault tests recorded SSH returning in about 67 seconds after panic and 56 seconds after a total freeze. A four-minute combined load test at 1800 MHz recorded a peak of 68.8 °C and no kernel errors. These bounded tests do not prove indefinite uptime or establish the cause of unrelated crashes.

Application deployment and private workloads are excluded from this publication. If hosting applications, budget RAM and CPU explicitly; a cgroup memory limit alone does not prevent the excess from consuming zram through swap.

## 8. What to record when reproducing

Use a report that another person can audit:

- Board model and revision, without unique identifiers.
- Base image release, kernel, source commits and hashes.
- Exact DTB, modules, compiler and module vermagic.
- One changed variable and the previous baseline.
- Test command, duration, workload and starting temperature.
- Read/write errors, kernel warnings, temperatures and boot outcomes.
- Recovery path, failure conditions and unresolved observations.

Share redacted logs. Keep SSIDs, MAC addresses, serial numbers, credentials, private paths, tokens and backup images out of public reports. Treat different boards as separate validation targets.

## 9. Public artifacts and boundaries

- [CoreELEC PR #4](https://github.com/CoreELEC/w1-aml/pull/4): two source fixes, submitted as a draft.
- [Moxnatiy issue #1](https://github.com/Moxnatiy/tvbox-wifi-fix/issues/1): findings shared with the port project.
- [devmfc discussion #269](https://github.com/devmfc/debian-on-amlogic/discussions/269): integration account and validation checklist.
- [Pinned reproduction package](https://github.com/leandroxse/w1-aml/tree/873f93650420a6b65b5f8e881179cf945fb7f64c/contributions/w1): isolated W1 patches and host checks.

Check the original pages for current status and their own licenses. Maintainer acceptance, a full downstream build and isolated hardware validation are different milestones. See the [source inventory and build guide](FIXES.md) for supplied components and the [validation record](VALIDATION.md) for current check boundaries.
