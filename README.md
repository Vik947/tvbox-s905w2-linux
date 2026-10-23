<div align="center">

# A small box. A real Linux server.

**Aquário STV-3000 Plus · Amlogic S905W2 · Debian Trixie**

[English](README.md) · [Português](README.pt-BR.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<a href="https://www.aquario.com.br/smart-tv-box-stv-3000plus-4k-16gb-android-11/p"><img src="https://t06512.vtexassets.com/arquivos/ids/160015/STV-3000-PLUS-02.png?v=638693729415170000" width="360" alt="Aquário STV-3000 Plus TV box and remote control"></a>

<sub>Product photograph: Aquário. Linked from the manufacturer; image and trademarks belong to their owners. Not a photograph of the tested unit.</sub>

</div>

---

## Your TV box is different? Start here.

**“I want to do this on my own box or stick.”** You do not need the same model. Use the [device-specific research prompt](docs/AI-OTHER-DEVICE.md): it asks for your hardware and goal, compares GitHub projects and forum reports, checks failures and recovery, then helps build a step-by-step guide. It must report when no supported route is found.

## From Android TV box to Debian server

This project documents how one Aquário STV-3000 Plus became a small Debian server: working W1 Wi-Fi, direct Linux boot from internal eMMC, CPU frequency scaling and recovery mechanisms.

**Start here:** [The process](docs/PROCESS.md) · [Copy the AI prompt](docs/AI-PROMPT.md) · [Fixes & build guide](docs/FIXES.md) · [Published contributions](#published-contributions)

> **Scope:** a technical case study and guided workflow, not a Linux distribution or a universal installer. No ready-made disk image, firmware, credentials or private backups are distributed here. Selected integration sources are included; this is not a complete bootable kit.

## What changed

| Area | Starting point | Result on the tested unit |
| :--- | :--- | :--- |
| Boot | About 87 seconds, system on a generic USB drive | About 14 seconds, system on eMMC |
| Storage | About 1.7 MB/s filesystem writes on that USB drive | About 62 MB/s writes and 158 MB/s reads on eMMC |
| Wi-Fi | W1 required an external vendor driver | Linux 6.18 integration; about 8–19 MB/s depending on radio conditions |
| CPU | Fixed at 1512 MHz | Frequency scaling through an external S4 clock provider |
| Recovery | Manual investigation after failures | Persistent journal, watchdog and known-good driver recovery |

These are historical measurements from **one unit**, with different storage and configuration between stages. They are not a controlled benchmark, a guarantee, or fresh tests of the isolated upstream fixes.

## Follow the journey

1. **Identify the board.** Check the actual Wi-Fi chip, storage, device tree and CPU regulator. The same S905W2 chip does not guarantee the same board.
2. **Keep a route back.** Preserve Android, the bootloader and its environment. Prepare removable-media boot and verify backups before internal writes.
3. **Boot the Debian base.** Use the matching devmfc release from removable media first.
4. **Bring up W1 Wi-Fi.** Separate kernel compatibility work from the two source fixes. Keep RF configuration local.
5. **Validate clocks and storage separately.** Start conservatively; change one variable at a time.
6. **Move to eMMC only after validation.** The partition layout and boot procedure are board-specific.
7. **Measure and document.** Record versions, hashes, logs, temperatures and test duration. See the [step-by-step account](docs/PROCESS.md).

<details>
<summary><strong>Why not download an image with everything installed?</strong></summary>

A device image can contain network credentials, SSH keys, machine identity and application data. Vendor RF files also need redistribution permission. This publication shares the process and links to reproducible source fixes instead of redistributing a device clone.

</details>

<details>
<summary><strong>Can I use this on another S905W2 box?</strong></summary>

Use it as a research reference. Validate the board revision, GPIOs, regulator, firmware and storage layout first. Never copy eMMC offsets, DTBs or overclock settings based only on the SoC name.

</details>

<details>
<summary><strong>What about 1.956 GHz?</strong></summary>

Experimental only. One short test reached 80 °C in two minutes; a later unexplained crash remains unresolved. 2004 MHz locked up. Begin at factory-supported operating points, at most 1800 MHz for this reference unit. Even 1800 MHz is not a stability guarantee for other boards.

</details>

## Read it yourself, or work with an AI

- **Human workflow:** [Process, findings, validation and limits](docs/PROCESS.md).
- **AI workflow:** [A separate, ready-to-copy prompt](docs/AI-PROMPT.md), with identification, backup, staged validation and stop conditions. Ask the assistant to respond in your language.
- **Ready-to-inspect sources:** [isolated W1 fixes, full Linux 6.18 patch, S4 clock module and board DTS](docs/FIXES.md). No firmware, prebuilt modules or eMMC installer are supplied. The CPU-scaling DTS includes experimental operating points; read its limits before use.

## Published contributions

| Destination | Contribution |
| :--- | :--- |
| [CoreELEC/w1-aml — PR #4](https://github.com/CoreELEC/w1-aml/pull/4) | Early TX-drop TID bounds and station-entry allocation size; submitted as a draft |
| [Moxnatiy/tvbox-wifi-fix — issue #1](https://github.com/Moxnatiy/tvbox-wifi-fix/issues/1) | Source findings shared with the Linux 6.18 port project |
| [devmfc/debian-on-amlogic — discussion #269](https://github.com/devmfc/debian-on-amlogic/discussions/269) | Board integration report and validation boundaries |
| [Pinned W1 reproduction package](https://github.com/leandroxse/w1-aml/tree/873f93650420a6b65b5f8e881179cf945fb7f64c/contributions/w1) | Standalone patches, English/Portuguese instructions and host verifier |

Publication does not mean maintainer acceptance. Check the linked pages for current status. The isolated W1 fixes still require hardware validation.

## Credits and reuse

[devmfc](https://github.com/devmfc/debian-on-amlogic) supplied the Debian base; [CoreELEC/Amlogic](https://github.com/CoreELEC/w1-aml) supplied the W1 driver; [Moxnatiy](https://github.com/Moxnatiy/tvbox-wifi-fix) supplied Linux 6.18 port and PWM-clock work; [LibreELEC](https://github.com/LibreELEC/LibreELEC.tv), including Christian Hewitt and Martin Blumenstingl, supplied S4 clock/cpufreq work used as reference. This is an independent community project, not an official Aquário image.

Original documentation is available under [CC BY 4.0](LICENSE). External code, photographs, firmware and trademarks keep their own rights and licenses.

**Contribute:** open an issue with board model/revision, kernel version, reproduction steps and redacted logs. Remove SSIDs, MAC addresses, serial numbers, public IPs and tokens before posting. Reports from other boards are welcome; distinguish observed results from hypotheses.
