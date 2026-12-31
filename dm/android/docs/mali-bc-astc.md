# Quality-gated BC to ASTC trial

Enabled at startup only when `files/dm/gfx-bc-astc` contains `1`. Default off. Kept enabled on the measured Mali-G57 tablet at the user's request for combined testing, despite no demonstrated menu FPS gain. Existing split-pass synchronization remains enabled. No changes to graphics preferences, source assets or overlays.

## Implementation

CPU BC1 RGB/RGBA, BC2 and BC3 transcoder adapted from Valhall native, commit c8abd43fbf75bfb3321620128690792a78ef5cd2. Source: https://github.com/NeeKinG-bot/valhall-native/blob/main/dm/gfx/vk_android/vka_bc_astc.cpp . MIT notice retained in dm/third_party/valhall_bc_astc/LICENSE.valhall. BC7 dependency and path excluded.

ASTC 4x4 is used only for single-layer, single-sample, non-linear 2D textures at least 16x16, without the IMAGE flag, on a device with enabled ASTC LDR and required format features. All mip levels must pass the content gate before conversion. The initial gate admitted BC1 four-colour/constant-index blocks and constant-alpha BC2/BC3. The extended policy below also covers selected mixed BC1 and varying-alpha BC2/BC3 blocks. Other content keeps the existing RGBA decode. The unrestricted upstream encoder had substantial alpha/three-colour errors on synthetic fixtures and is intentionally not enabled.

Transfers use tightly packed ASTC blocks with 16-byte aligned mip offsets. Original guest bytes and dirty tracking remain authoritative. Attachment/storage/copy/readback uses expand back to the existing decoded format; preserved contents use nearest blits with full transfer synchronization. Old images/views/framebuffers retire through the existing recording-slot mechanism. Descriptor and image caches are invalidated on representation changes, and cache-hit paths verify identity before reuse.

## Validation and measured limits

NDK 29 APK build passed. Native bc_astc_gpu_probe.cpp uses the production gate and encoder, randomized BC atlases and GPU ASTC sampling/readback versus bcdec. All eight BC-kind/linear-sRGB cases passed: RGB PSNR 51.69-52.71 dB, maximum RGB error 2/255, exact alpha, no invalid ASTC blocks. Includes rejection assertions for mixed BC1 three-colour and varying BC2/BC3 alpha. This is a lossy transcoder, not bit-identical decoding; synthetic samples do not prove every possible block.

T Tablet / Mali-G57, system driver, handheld and 65% 3D unchanged, same character selection scene, split-pass enabled:

| Metric | Before | ASTC trial |
| --- | ---: | ---: |
| Median menu FPS | 17.27 (10 windows) | 17.39 (11 windows) |
| Vulkan live image allocations | 667.7 MiB | 495.4 MiB |
| BC image allocations | 558.1 MiB | 385.9 MiB |

Boundary window discarded, 40-second quiet measurement each; 60 frames per window. Approximately +0.7% FPS is within ordinary variation and is not evidence of faster rendering. Image allocations dropped approximately 172 MiB (26%); this is tracked live VkImage memory, not total Android process RAM. Conversion runs on upload, zero steady-state blocks converted in the menu. ASTC live allocation 55.1 MiB. No obvious menu defects or crash observed; user also reported cave image looks correct. Gameplay is not a controlled before/after comparison.

## Reproduction

Build bc_astc_gpu_probe.cpp plus dm/third_party/valhall_bc_astc/vka_bc_astc.cpp with the Android NDK, C++17, -O2 -UNDEBUG -static-libstdc++, include dm/gfx/vulkan/engine and dm/third_party/valhall_bc_astc, link -lvulkan. Push executable to /data/local/tmp, chmod 755, run on the target device. Helper and SPIR-V fixtures are original synthetic test shaders; GLSL sources are bc_astc_probe.vert/frag.

Disable by removing the marker or writing 0, then restart. Pre-trial APK is archived locally under outputs/android-fork/renderer-menu-tests/06-bc-astc/D2R-Mobile-before-astc.apk. Test logs/screenshots remain local in that folder.

Cave follow-up: 14 windows, median 21.68 FPS, range 21.13-22.25, 40-second observation. No obvious defect in captured lit cave; user reported image looks correct. This location was not paired against a controlled pre-ASTC capture.

## Extended content policy trial

The renderer now calls the content policy implemented with the encoder. All blocks of a texture must still qualify; this is not a switch to blindly transcode all textures.

- BC1 three-colour blocks without transparent/black code 3 use the existing ternary-weight encoding.
- A single colour plus black/transparent gets exact 8-bit RGBA endpoints before any partition approximation.
- Mixed masks matching the encoder's partition table retain the 7-bit partition representation.
- Opaque BC1 black-to-colour blocks use exact ternary weights when the first endpoint is black, or a separately checked 3-bit-weight line representation when all used palette colours are close enough.
- BC1 RGBA with a black first endpoint uses a new dual-plane QUANT_3 mode (0x451): 52 weight bits, 7-bit RGBA endpoints, independent RGB ternary weights and binary alpha. Transparent RGB stays black.
- Varying BC2/BC3 alpha uses deterministic independent RGB/alpha planes. Admission requires exact predicted alpha and exact predicted RGB for every used texel, reserving tolerance for hardware interpolation and BC reference rounding. The previous heuristic single-plane fit is not selected for this path. Most arbitrary alpha gradients remain in the original decoder.
- BC4-BC7 remain unchanged. On the measured driver BC4 already decodes to R8, so ASTC 4x4 would not reduce its pixel storage size.

The `extended_live` PERF counter counts live ASTC images that the old gate would have rejected. It updates on content changes and decrements on expansion/destruction; it is not a cumulative texture-registration count. The old gate is retained only for this diagnostic comparison.

Validation: 40 GPU atlas cases, 4096 blocks each (163840 total), original and new subsets, linear/sRGB, random candidates plus endpoint/mask fixtures. Maximum measured RGB error <=2/255, alpha exact, no mismatching invalid-magenta blocks. The probe explicitly rejects nonrepresentable BC2/BC3 alpha gradients; exact magenta reference colours are not mislabeled as invalid blocks. These finite fixtures do not prove every possible BC block.

Same menu/settings, system driver, split-pass and existing ASTC still enabled:

| Metric | Previous ASTC | Extended policy |
| --- | ---: | ---: |
| Median FPS | 17.41 (12 windows) | 17.39 (11 windows) |
| Live VkImage memory | 495.6 MiB | 495.6 MiB |
| Newly admitted live images | n/a | 0 |

40-second intervals, first boundary window discarded. No meaningful menu speed or memory improvement. New block representations pass GPU fixtures but no additional ASTC images were retained during the stable menu measurements; this result must not be reported as a successful increase in in-game ASTC coverage. The earlier approximately 172 MiB reduction from the original ASTC trial remains intact. No obvious menu defects or crash were observed.

Camp and cave follow-up also reported extended_live=0 at the observed intervals. No obvious defect in captured lit areas; no new scene-matched FPS gain is established. This expanded opt-in implementation is retained for broader scene testing under the user's earlier preference to keep visually correct trials; the measured benefit remains the original ASTC subset, not this extension.

Cave observation: median 21.66 FPS, range 21.37-22.24, 14 windows over 40 seconds. No controlled pre-extension measurement of this exact scene; do not infer a speedup from earlier cave runs. Game left running for the user.
