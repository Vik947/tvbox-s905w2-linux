# Publication validation

[Home](../README.md) · [Source/build guide](FIXES.md)

Checks run on the publication sources on 2026-10-23. These are host checks, not device tests.

| Check | Result | What it establishes |
| :--- | :--- | :--- |
| Source parity | Seven source artifacts match the local integration byte for byte | Sources were not silently rewritten |
| Clock Makefile | Build commands unchanged; documentation pointer updated | Only its comment points to the new guide |
| Isolated W1 verifier | PASS on clean commit `fc5417f19706f85bccb125c1f951c787cf9362f5` | Exact source, both patches and source-derived host models |
| Allocation model | Request 8 to 32 bytes; rounded allocation stays 128 bytes | Correct size expression, no demonstrated allocation overflow |
| Early-drop model | 248 invalid inputs before; zero after, over all 256 byte values | Initialization and bound in the host model |
| Synthetic classified invalid inputs | 248 before; zero after | Defensive bound, not observed classifier output |
| Complete W1 patch | Dry-run PASS, 25 files, from `project_w1` in a temporary exact-base tree | Applicability, not kernel compatibility |
| CPU-scaling DTS | Compiles with 224 warning diagnostics | Syntax compilation only |
| Storage-focused DTS | Compiles with 221 warning diagnostics | Syntax compilation only |

Warnings involve numeric clock/reset/sound references, unit addresses and bus nodes in decompiled sources. Counts vary with compiler version. No warning-free binding validation is claimed.

**Not performed for this publication:** fresh kernel-module build, module loading, KASAN, hardware boot/stress tests, cross-board validation or eMMC writes. Historical device measurements are separate.

The CPU-scaling DTS retains experimental 1908/1956 MHz operating points. It is not a conservative default. Firmware, target build inputs and an eMMC installer are not supplied.

Device-tree compiler: `Version: DTC v1.8.1`.
