# UniXNU board drivers for Galaxy Tab S8 Ultra Wi-Fi (SM-X900)

Experimental C++ touch, display and CPU driver code for the Snapdragon 8 Gen 1 model. This repository contains board logic, synthetic tests, and an integration patch for the [X700 board tree](https://github.com/Jakjjeong/UniXNU-gts8wifi/tree/61fc5800ab343ad02a863445f16d7fd04456113b). It does not include a bootable image.

## Scope

- `package/Gts8uGoodix.h` handles GT6936 event framing, slot deltas, bounds checks, rotation and bounded recovery of the I²C bus.
- `package/Gts8uDesktop.h` tracks diagnostic stalls and summarizes up to 64 swap durations per sample. This measures time from submission to completion. It cannot measure panel refresh rate.
- `package/Gts8uBig.h` checks the A710 topology, clock samples and temperature window. One warm-up sample precedes two full-speed round trips across two clock settings. Synthetic tests check that a slow warm-up can never qualify as a steady-state measurement. The header has no register access and cannot enable a core on its own.
- `x900-drivers.patch` integrates the touch and desktop code into the touch, USB, display and storage sources. It includes the X900 panel geometry and thermal sampling. Apply only to the pinned source revision. Copy the touch and desktop headers into its `package/` directory alongside the patched files. The CPU checks are standalone. The patch alone does not convert a complete X700 configuration to X900.

## Checks

Run **Actions → Board checks → Run workflow** on `main`. The workflow uses a standard macOS 26 runner. It runs three host tests with synthetic inputs, compiles the shared driver logic as a freestanding arm64e Mach-O object, checks the object header, then verifies the four patched sources against their expected hashes. It discards build output. It does not build the full kernel or exercise real hardware.

On a Mac with Xcode command line tools, run these commands from this directory. The last command fetches four source files from the pinned public tree.

```sh
bash ci/check.sh host
bash ci/check.sh arm64e
bash ci/patch.sh
```

## Sources and license

Based on [UniXNU](https://github.com/UniXNU/UniXNU) and Jakjjeong's X700 adaptation. The device protocol reference is the [Goodix Berlin driver in the Samsung kernel tree](https://github.com/akm-04/Samsung_Kernel_sm8450_common_gts8x/tree/ea029a8adfc7912bdf02ecbbfd9a1d1b5f7578d6/drivers/input/touchscreen/goodix/berlin). The tests generate their own packets.

The code and patch in this repository use [BSD-2-Clause-Patent](LICENSE). External dependencies retain their own licenses.
