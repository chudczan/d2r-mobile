# Full-clear load operations on Mali

A one-frame host trace on the T Tablet (Mali-G57 MC2, system Vulkan 1.3.278) found 53 render passes. Of those, 49 ended in the constructor for an explicit guest `OP_BARRIER` (opcode 28), and four ended when clearing changed the framebuffer. Opcode 26 is `OP_DRAW_IDX`; opcode 28 is not a draw. There were no `prepare_read`-triggered breaks in that captured frame. Another frame recorded 65 explicit barriers: 0x12 x33, 0x2 x5, 0x11 x7, 0x1 x3, 0x93 x1, 0x10 x8, 0x3 x1, 0x13 x7. None had zero flags. These barriers were retained.

Seven passes carried unused depth attachments; five began as color clears and had no depth-using draw. No depth attachment was removed. Instead, the implemented optimization addresses a provable redundant load: a new pass that immediately clears a complete attachment need not load that attachment's previous contents first.

## Implementation

`xbg_clear_load_plan` accepts only an unmasked clear covering both the full render area and the full selected attachment mip extent. It maps the guest color slot through the subpass attachment references, or selects the depth/stencil attachment. Only the cleared aspect's load operation changes to CLEAR. Depth-only clears preserve stencil loads, stencil-only clears preserve depth loads, and other attachments, store operations, layouts, formats and sample counts are unchanged. Invalid/partial cases leave the plan unchanged and retain the former path.

The full render-pass definition, including load operations, keys the cached CLEAR variant. Existing framebuffer and graphics-pipeline identities retain the ordinary LOAD pass; the variant is compatible because only load operations differ. This follows [Vulkan render-pass compatibility](https://docs.vulkan.org/spec/latest/chapters/renderpass.html#renderpass-compatibility). The converted original clear value is supplied at `vkCmdBeginRenderPass`. A clear in an already open compatible pass still uses `vkCmdClearAttachments`; no clear is silently dropped. The number of passes and guest synchronization stay unchanged.

The option defaults off. The private marker `files/dm/gfx-load-clear` containing `1` enables it; it remains enabled on the tested tablet. Other devices keep the old path until separately tested. `NVN PERF loadclear` reports actual executed load clears. The existing diagnostic A/B framework can target `loadclear`; production installation has no A/B marker files. The temporary per-frame flow logger was removed from the shipped source and APK.

## Validation and measurement

The native ARM64 probe in `dm/android/tests/load_clear_probe.cpp` links the production `xbg_clear.cpp`. It checks sparse color-slot mapping, depth/stencil independence, untouched stores/layouts/formats/sample counts, distinct serialized cache keys, clipped/partial extents, framebuffer/attachment size mismatches, missing attachments, invalid aspects and zero dimensions. It passed on the tablet with assertions enabled. The APK builds with the existing Android toolchain.

Same-process stationary Rogue Encampment comparison, handheld mode, balanced 3D scale 0.65, system driver. Graphics preferences were unchanged. Two-minute capture with 20-second alternating phases; 15 complete 60-frame windows per variant:

| Variant | Median FPS | Range FPS | Median draws/frame | Passes/frame | Load clears/frame |
| --- | ---: | ---: | ---: | ---: | ---: |
| Original LOAD + clear command | 15.20 | 15.12–15.62 | 1648.0 | 53 | 0 |
| CLEAR at pass start | 15.82 | 15.59–16.09 | 1645.2 | 53 | 26 |

Measured throughput improved by approximately 4.1% in this scene. This is a small local gain, not a 60 FPS claim or a guarantee for other scenes/drivers. Animations and NPCs still vary slightly. The image was visually checked in the same scene. The system queue has no usable GPU timestamps, so this is measured frame throughput, not per-pass GPU timing.

Raw logs, screenshots, the flow-instrumented source and APK archives remain local under `outputs/android-fork/mali-passes`. No game material is included in the repository.
