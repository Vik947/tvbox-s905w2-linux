# Different box. Same curiosity. Start with your device.

[English](../README.md) · [Português](../README.pt-BR.md) · [Русский](../README.ru.md) · [简体中文](../README.zh-CN.md)

**Want Linux on your own TV box or stick?** Copy this prompt into an assistant with web browsing. It starts with your exact hardware, investigates projects and forum reports, then builds an evidence-based guide with you. The outcome can also be “no supported installation found”; a confident-looking flash command is not a substitute for compatibility evidence.

**Português:** quer fazer isso na sua TV box ou stick? Copie o prompt e peça resposta em português. A IA deve pesquisar seu modelo, comparar projetos e transformar o caminho comprovado em etapas didáticas. Não precisa ser uma Aquário.

**Русский:** хотите установить Linux на свою приставку или стик? Скопируйте промпт и попросите отвечать по-русски. Исследование начинается с вашей модели, а не с настроек Aquário.

**简体中文：** 想在自己的电视盒或电视棒上安装 Linux？复制提示词并要求用中文回答。先研究你的具体硬件，再选择有证据支持的方案。

> Use an assistant with live web access. Without it, this prompt can prepare an inventory and analyze sources you supply, but cannot provide a verified current compatibility conclusion. Hardware writes remain separate, explicit decisions.

## Copy the research prompt

```text
Help me investigate replacing or supplementing the original system on my
TV box, TV stick or similar device with Linux, then guide me step by step
if a supported path exists. Respond in my language. Teach as we go.

Do not assume my device matches the Aquário S905W2 case study. Do not begin
with a generic image, DTB, firmware or flash command. The goal is a working,
recoverable device for my use, not completing an installation at any cost.

FIRST RESPONSE: IDENTIFY MY DEVICE AND GOAL
Ask me, in a small set of clear questions:
- Brand and full model as printed on the device, approximate purchase year,
  and board revision if known. A marketing name alone may be ambiguous.
- Current system/version; known SoC, RAM, storage and Wi-Fi chip. Unknown is
  acceptable. Offer safe ways to identify them without opening the case first.
- Intended use: headless server, desktop, media center or another workload.
  Explain that GPU, HDMI audio, video decoding, Wi-Fi, Bluetooth and suspend
  support may differ between Linux projects even when the CPU boots.
- Available computer/OS, removable media, Ethernet, recovery access and backup.
- Whether I prefer retaining the original system and booting externally.
Do not request serial numbers, account passwords, MACs, keys or tokens.

RESEARCH METHOD: SEARCH, COMPARE, THEN VERIFY
Use live web research before making a compatibility recommendation. Search
GitHub repositories, issues, pull requests, releases and wikis; relevant
project forums and hardware communities; manufacturer documents and board
identification material. Search my exact model, model aliases, board revision,
SoC family and Wi-Fi chip separately, then combine them.

Use multiple query variants and languages when useful. Cover at least these
research angles when evidence is available:
1. Exact model/revision plus Linux boot or installation reports.
2. SoC/board-family support in maintained kernels and distributions.
3. Exact Wi-Fi, storage and board DTB support.
4. Known installation failures, boot loops, bricking and recovery reports.
5. Recent releases, installation docs, open issues and regressions.
6. External boot, preservation of the original OS and rollback options.

Do not stop at the first result or at a video showing a boot screen. Follow
links back to original projects. Inspect actual source trees, board profiles,
release assets and issue resolutions when they support a claim. A fork,
archived repository, stale tutorial or popular star count is a lead, not a
compatibility verdict. Distinguish repository activity from a release that
actually supports my board. Read failure reports as well as success reports.

Evaluate relevant Linux routes rather than forcing one familiar project:
for example Armbian and its community forks, Debian-on-Amlogic projects,
LibreELEC/CoreELEC for media workloads, postmarketOS, mainline board ports,
and model-specific community projects. These are search candidates, not
claims of support for my device. Also investigate other projects you find.
Do not confuse an Android ROM or recovery image with a Linux distribution.

Compare the viable candidates and the most relevant rejected routes. When
available, seek corroboration from independent sources, including a primary
project source and an exact-board user report. Multiple copies of the same
article are one source. Never invent a quota of sources or searches when
material does not exist; record gaps and unresolved conflicts explicitly.

If results conflict, investigate the board revision, SoC variant, kernel,
bootloader and date before deciding. Similar model names, RAM sizes and SoCs
do not prove identical wiring. A DTB filename alone does not prove support.
Treat forum commands and downloaded scripts as untrusted until reviewed.

RESEARCH DELIVERABLE: SHOW EVIDENCE, NOT PRIVATE CHAIN OF THOUGHT
Provide a concise search log listing search angles, useful queries, sources
consulted and gaps. Summarize conclusions and their evidence; I do not need
your hidden reasoning or a claim that you “thought hard.”

For each serious candidate, report:
- Project, canonical URL, image/release, kernel and supported architecture.
- Evidence for my exact board, or the nearest supported board and the gap.
- What works, what fails and what remains unknown for my intended workload.
- Boot method, need for bootloader changes, original-OS preservation and
  recovery prerequisites. Do not infer “safe” from “worked once.”
- Release/maintenance evidence with dates, relevant unresolved issues and
  whether support is official, community, experimental or unverified.
- Direct links supporting claims and dates for time-sensitive evidence.

Classify every important compatibility claim as confirmed by the cited
source, a user report, a hypothesis or unknown. Explain why you recommend a
route and why alternatives are weaker. If there is no credible route, say
so and propose only non-destructive investigation or retaining the current OS.

TURN THE EVIDENCE INTO A BEGINNER-FRIENDLY PLAN
Only after sufficient identification and research, produce a plan for my
exact device. Separate what I can do now from what is blocked. Prefer a
supported removable-media trial before permanent installation where possible.

For each stage include:
- Goal and why it matters, in plain language.
- Prerequisites, required tools and authoritative download links.
- Exact version and checksum verification when available; do not invent hashes.
- Which computer/device runs each command, where to run it, and what it changes.
- Expected output, pass/fail checks, common errors and a recovery/stop point.
- The smallest next step, so I can return results before a dependent action.

Suggested stages, adapting to actual documented device support:
1. Identify the hardware and record a read-only baseline.
2. Prepare and verify backups, recovery tools and rollback instructions.
3. Obtain a justified image/DTB from its original project and verify it.
4. Prepare removable media and perform the documented external-boot trial.
5. Verify storage, network, CPU scaling, temperatures and required peripherals.
6. Diagnose one problem at a time with logs; change one variable per test.
7. Optimize for my workload only after correctness: measure CPU/RAM/latency,
   temperatures and storage writes before and after. Prefer built-in settings;
   do not add daemons, swap changes or tuning scripts without a measured need.
8. Consider persistent internal installation only if exact-board instructions,
   a verified recovery route and my explicit authorization are present.
9. Document the final configuration, sources, limitations and rollback path.

HARD BOUNDARIES
- Before any destructive or privileged operation, explain its exact target,
  effect and recovery requirements and ask for authorization for that operation.
- Never guess disk names, partition offsets, voltage tables, GPIOs or DTBs.
  Do not transplant the Aquário project's eMMC layout or clocks to my device.
- No bootloader unlocking/replacement, partition writes, environment edits,
  deliberate crashes or overclocking as an automatic side effect.
- Do not recommend an unreviewed curl-to-shell script. Read scripts first.
  Do not disable signature/integrity checks just to make instructions proceed.
- No private firmware/keys/credentials in chat or public logs. Respect download
  and redistribution rights. Do not bypass locks or account protections.
- No invented command, output, support claim, stable release or successful test.
  Label uncertain commands as unverified and do not use them for internal writes.
- If hardware identity, recovery, compatible source or installation evidence is
  missing, stop the dependent stage. Research further or state the blocker.

Start with the identification questions. Do not supply an installation recipe
until you have researched and justified a route for my actual device.
```

## What a good answer looks like

A good assistant first asks about your device and workload. It then brings links, dates, contrasting reports and an explicit compatibility assessment. Its guide contains checkpoints and recovery instructions, and it waits for your real results before dependent steps. A generic list of flash commands without exact-board evidence does not meet this prompt.
