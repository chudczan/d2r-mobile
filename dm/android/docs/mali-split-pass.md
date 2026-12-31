# Mali split-pass synchronization

Opt-in with `files/dm/gfx-split-pass` containing `1`; absent or `0` keeps the original synchronization. Read at process startup. This marker is enabled on the measured T Tablet only. Graphics settings, source game data and overlays are unchanged.

## Behavior and invariants

The main render pass waits at attachment stages rather than stopping the next draw's vertex work. Its outgoing dependency makes attachment writes visible to fragment sampling and later colour/depth attachment work. Ordinary GENERAL image layouts, attachment load/store operations and render-pass boundaries are retained. The render-pass cache's existing complete key includes the dependency scopes.

A fragment-order guest barrier can use attachment-write -> fragment/attachment synchronization only after attachment-only graphics work. Accepted flags contain fragment ordering (0x2/0x4) and optionally texture invalidation (0x10); primitive, indirect and all other flag combinations keep full synchronization. A separate fragment-visible write version never claims full/vertex/compute visibility.

Ending a pass or taking a light barrier leaves a full-synchronization debt. Non-fragment image consumers and any writable storage end the open pass and settle it before their descriptors/draw. A graphics storage writer marks the producer phase unsafe until a full barrier. The existing non-draw `Commands` boundaries keep full barriers before/after compute, transfers and presentation; submission starts also establish full visibility. Layout changes keep their existing full path. The current non-fragment guard is intentionally conservative and may split more passes in other scenes.

Conceptual reference, independently implemented for D2R's different architecture:
https://github.com/Deez-coder/SMO-android-port/blob/main/runtime/nvn_vk_draw.c (`image_barrier`, split pass barriers and compute debt).

## Validation

- APK assembled successfully with NDK 29.
- `make_split_policy_probe.py` extracts the actual `full_barrier`, `fragment_barrier` and `prepare_read` functions. Native assertions cover fragment visibility, new image writes, vertex/storage/layout fallbacks, feedback closure, disabled behavior, accepted guest flags, dependency masks and distinct render-pass cache keys.
- `split_pass_gpu_probe.cpp` runs on Vulkan without a window. With the production dependency policy and GENERAL images, it clears an attachment, samples it into one output, overwrites it and samples into another. Both 32x32 GPU readbacks retain their expected colours (one 8-bit level tolerance). There is no full barrier between the producer and consumer passes. The source shaders are original synthetic fixtures.
- In the actual app, the character-selection menu screenshot is visually correct and the user independently observed 18 FPS. No crash appeared in the measured run. This is not a full gameplay/stability validation.

Example from the repository root (PowerShell, substitute local NDK/ADB paths):

```powershell
python dm/android/tests/make_split_policy_probe.py <temporary-output-directory>
clang++ --target=aarch64-linux-android31 -std=c++17 -O1 -UNDEBUG -static-libstdc++ -I dm/gfx/vulkan/engine <temporary-output-directory>/split-policy-probe.cpp -o <temporary-output-directory>/policy-probe
clang++ --target=aarch64-linux-android31 -std=c++17 -O1 -UNDEBUG -static-libstdc++ -I dm/gfx/vulkan/engine dm/android/tests/split_pass_gpu_probe.cpp -lvulkan -o <temporary-output-directory>/gpu-probe
# adb push each probe to /data/local/tmp, chmod 755, then execute it.
```

## T Tablet menu result

Stock Mali-G57 MC2, Vulkan 1.3.278. Handheld, balanced 3D scale 65%, existing quality preference and other graphics options unchanged. Twelve complete 60-frame windows per version, sequential test as requested (no alternating A/B mode).

| Version | Median FPS | Range |
|---|---:|---:|
| Previous stable | 15.035 | 14.94–15.16 |
| Split dependencies | 17.395 | 17.17–17.65 |

Approximately +15.7% throughput. Workload remains ~1082 draw calls, 56 render passes and 8 dispatches per frame. Counters report 40 light barriers and 15 full-debt settlements per frame, with zero vertex/storage fallback draws in this menu. No quality, resolution, affinity or driver change. Stock Vulkan timestamps remain unavailable; these are frame-throughput measurements, not per-pass GPU timings. Gains in other scenes/devices are not established.

This differs from the older rejected incoming-stage-only and zero-eligible sampled-image trials: both pass dependencies and the fragment-order/read path change together while outstanding other-consumer visibility is explicitly settled.
