# Source notices

The root CC BY 4.0 license covers original documentation, not all repository contents.

- `driver/s4-cpuclk/s4-cpuclk.c` retains its `SPDX-License-Identifier: GPL-2.0` and module declaration. It adapts LibreELEC S4 clock work credited in the source, including Christian Hewitt; retain those credits. The accompanying Makefile is distributed with this GPL-2.0 module. The license text is in [LICENSES/GPL-2.0.txt](LICENSES/GPL-2.0.txt).
- W1 patches modify CoreELEC/Amlogic vendor driver sources. The full integration also uses Moxnatiy's Linux 6.18 port work. Preserve upstream copyright notices and applicable source licensing; these patches do not relicense the target driver. The public contribution contains only a patch series, not the complete vendor source tree.
- `contributions/w1/verify.py` is an original host-side verification helper distributed under the MIT terms in [LICENSES/MIT.txt](LICENSES/MIT.txt). It reads upstream source locally; no kernel binary or full driver is redistributed here.
- `dtb/tvbox-*.dts` are edited decompilations of the `s905w2_generic_slow` DTB from the devmfc image. They are derived board descriptions, not wholly original source. No additional blanket license grant is made over upstream content. Review the upstream image/device-tree terms before further redistribution; this repository does not assert that its documentation license applies to these files.
- Product photography is linked from Aquário's server, not bundled. Image and trademark rights remain with their owners.

Upstream references:

- https://github.com/CoreELEC/w1-aml/tree/fc5417f19706f85bccb125c1f951c787cf9362f5
- https://github.com/Moxnatiy/tvbox-wifi-fix/tree/2b2450d0184aba4d01501494e67bf5d0eba4b0e4
- https://github.com/LibreELEC/LibreELEC.tv
- https://github.com/devmfc/debian-on-amlogic/releases/tag/v6.18.55

No proprietary RF configuration, firmware blob, ready-made kernel module or disk image is distributed here. Upstream source files and notices must accompany any reuse as required by their own terms.
