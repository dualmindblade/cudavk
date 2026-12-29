# Headless Vulkan on CUDA with cudavk

This experimental branch adds Linux rendering and regression tests to [zhuker's native cudavk driver](https://github.com/zhuker/mesa/blob/cudapipe-vk-native/CUDAVK.md). It starts at the native driver in commit `f2f746a12674dddb87f888963342ca513789ed9b`. Programs use the Vulkan loader, and the selected Mesa driver executes the graphics pipeline as CUDA work.

Useful for testing a trusted application in a Linux environment with CUDA access, including headless workers. The software window system integration can also present to X11. No system-wide install is needed. The API implementation is incomplete. This project makes no conformance or provider support claim.

Try the [standalone Python and WGSL demo](https://github.com/dualmindblade/vulkan-on-cuda/tree/f5119ce13e4e79bceb51ebbb06525d95c56c9d02) for a small example with saved pictures, a software Vulkan reference and an optional Modal launcher. It uses [the tested driver revision](https://github.com/dualmindblade/cudavk/commit/33f3e5dedf9bc9ff671815dabc87cd544e919532). No cloud account is required to compare the archived images.

## Build and run the native tests

Use Linux x86-64 with an NVIDIA GPU exposed through CUDA. The tested toolchain was Ubuntu 24.04, CUDA 12.8 with NVRTC, nvJitLink and CUDA driver headers, matching LLVM and Clang 18, Meson 1.9.1, Ninja, glslangValidator, Python with Mako and PyYAML, and the Vulkan loader, tools and headers. See [the original build prerequisites](GETTING_STARTED.md). If the CUDA libraries are not on the runtime library path, add the toolkit's actual library directory. Use the stubs only at link time.

```bash
git clone --branch cudavk-preview --single-branch --depth 1 https://github.com/dualmindblade/cudavk.git
cd cudavk
cuda=/usr/local/cuda-12.8/targets/x86_64-linux
export CPATH="$cuda/include"
export LIBRARY_PATH="$cuda/lib:$cuda/lib/stubs"
export LD_LIBRARY_PATH="$cuda/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export LLVM_CONFIG=/usr/bin/llvm-config-18
meson setup build -Dcudavk=true -Dgallium-drivers= -Dvulkan-drivers= \
  -Dllvm=enabled -Dplatforms= -Dglx=disabled -Degl=disabled -Dgbm=disabled \
  -Dopengl=false -Dgles1=disabled -Dgles2=disabled -Dbuildtype=debugoptimized
ninja -C build -j2 src/cudavk/libvulkan_cudavk.so src/cudavk/cudavk_devenv_icd.x86_64.json
meson test -C build --suite cudavk -j 1 --print-errorlogs
VK_DRIVER_FILES="$PWD/build/src/cudavk/cudavk_devenv_icd.x86_64.json" vulkaninfo --summary
```

Check for the cudavk adapter before interpreting results. Run the application with the same per-process `VK_DRIVER_FILES` variable. For X11 build separately with `-Dplatforms=x11` and the Mesa XCB/Xlib development dependencies. The X11 path copies host-visible swapchain images. It does not depend on a display GPU.

## What changed

- The native suite compiles replacement GLSL inputs in the build tree. Earlier tests used untracked SPIR-V files under a developer's temporary directory.
- XCB and Xlib presentation use Mesa WSI. Acquired-image payloads and native semaphores can take part in the same wait.
- A nonzero descriptor-set limit lets wgpu use uniform buffers. The shader path handles boolean lanes, bit reinterpretation, flat varyings, screen derivatives and depth comparisons.
- Up to four matching-extent color targets share one blend state, including sparse output slots, mixed formats, per-attachment clears and view-relative addressing.
- Sampling includes unsigned RGBA8 texture arrays. Integer filtering and unsupported storage operations remain disabled. Unsupported comparison gathers are rejected.
- Large triangle-list draws split within the scratch budget while retaining shader-visible parameters. Fragment work is divided into complete screen quads so derivatives and per-sample work stay inside allocated storage. Clipped primitives keep stable IDs for depth ties.

## Evidence and limits

| Cumulative change | Native tests | GPU |
| --- | ---: | --- |
| [Portable shader fixtures](https://github.com/dualmindblade/cudavk/commit/2557743de4a5c65cb703c971fe1c18e5e57351cd) | 79/79 | L4 |
| [X11 and mixed semaphore waits](https://github.com/dualmindblade/cudavk/commit/8c5f7f7ae0617f6233f0284379d32c89a4c3e0ab) | 79/79 | L4 |
| [wgpu, attachment and memory changes](https://github.com/dualmindblade/cudavk/commit/d42aa7c7958c5657db7a5a38b89db28689ce8a1f) | 93/93 | A10 |
| [Stable ordering](https://github.com/dualmindblade/cudavk/commit/517ff685ec515825b03ed5e570f55513fc4a7520) | 95/95 | A10 and L4 |
| [Variable shift counts](https://github.com/dualmindblade/cudavk/commit/33f3e5dedf9bc9ff671815dabc87cd544e919532) | 97/97 | A10 and L4 |

The original checkout passed 54 of 79 tests. The other 25 depended on files missing from the repository. The replacements exercise the inputs and expected results in the tests. The original shader binaries were unavailable for comparison.

The expanded native suite passed all 97 cases on NVIDIA A10 and L4 workers. Two order tests draw clipped geometry and a final opaque layer. Before the ordering change each returned the wrong color at all 4,096 pixels. Afterwards both returned zero wrong pixels.

Two more tests check packed fields read with variable shifts on both raster paths. NIR can remove an explicit shift mask. The LLVM translation now bounds the count to the value width even when that happens. Each test went from 4,092 incorrect pixels out of 4,096 to zero.

In a separate Rust/wgpu application, 20 desktop images, 20 mobile terrain views rendered by a Linux test executable, and six editor views passed comparison with software Vulkan. Direct X11 readbacks also matched the game's captures in the tested sessions. These checks cover one application and a set of focused cases.

Do not infer general Vulkan or WebGPU conformance. Independent blending, shadow gather, complete stencil behavior, broad shader coverage and mixed sample modes remain limitations. The upstream performance records in this checkout describe other captures and hardware. Report the exact scene, settings, adapter and driver revision with new performance numbers.

For a reproducible report include a minimal shader and draw, driver version, expected and actual output, and a reference image from another Vulkan implementation when possible. Keep private captures, credentials and unrelated configuration out of the report.

This fork retains the upstream copyright and license notices. Consult [Mesa's component license guide](../license.rst) and the original authors about the terms for individual files, especially files without a license identifier under `src/cudavk`. The demo's license covers the separate example only.
