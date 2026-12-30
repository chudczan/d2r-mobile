# Mali synchronization experiments

Device: T Tablet, Mali-G57 MC2, system Vulkan 1.3.278. Handheld, sharp 100% 3D, quality mode, 1280x768 with the handheld UI fix. Existing deferred host reports remained enabled. Graphics settings were not changed during these trials.

## CPU affinity

Same-process 20-second alternation between the fastest-core mask (6–7) and the original mask (0–7). Sampled scheduler choices in the released phases were still CPU 6 or 7. FPS medians were 11.30 pinned and 11.23 released, but scene workload varied (median draws about 1575 vs 1789), so these figures do not establish an affinity winner. Android scheduling was retained at the user's request; no additional CPU-affinity policy was shipped.

## Fragment sampled-image dependencies

An opt-in prototype narrowed an image-local dependency to fragment shader reads, retaining full synchronization for storage/vertex/compute access, attachment feedback and layout changes. Per-image visibility shortcuts were scoped to the current submission, write version and VkImage handle. Native regression tests covered masks/ranges, image replacement, submission boundaries, unrelated images and fallbacks.

The test scene recorded zero narrowed dependencies: earlier full barriers had already satisfied these reads. The prototype therefore cannot explain any FPS difference and was not retained in production.

## Incoming render-pass dependency

A second opt-in prototype changed only the incoming dependency's consumer stage mask from ALL_GRAPHICS to COLOR_ATTACHMENT_OUTPUT | EARLY_FRAGMENT_TESTS | LATE_FRAGMENT_TESTS. Producer scope, attachment access masks, outgoing dependency and image layouts were unchanged. The render-pass fast path included the mode and was invalidated at A/B boundaries. Native tests verified the exact dependency fields and distinct cache keys.

Same-process A/B, 20-second phases, nine complete windows per variant:

| Variant | Median FPS | Median draws/frame | Passes/frame |
|---|---:|---:|---:|
| Original | 10.20 | 2207.0 | 53 |
| Attachment stages | 9.90 | 2240.7 | 53 |

Counters confirmed about 53 modified passes/frame in the enabled phase and zero in the control. Workload was slightly different, so this is not a precise isolated regression estimate; it provides no evidence of a speedup. The prototype was reverted.

Both prototypes and native regression generators were archived outside the repository. No experimental barrier policy is enabled or shipped by this change. Vulkan timestamps are unavailable on this system queue, so the comparison uses measured frame throughput rather than claimed GPU pass timings.
