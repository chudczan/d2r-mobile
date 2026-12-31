# Mali shader experiments

Device: T Tablet, Mali-G57 MC2, system Vulkan 1.3.278. Handheld; balanced 3D scale 0.65. Rogue Encampment, stationary character beside the tent and waypoint. No graphics preferences were changed between captures. The stock driver exposes no GPU timestamp bits, so present/submit measurements are host wall time, not individual GPU-pass timings.

## Post-rewrite SPIR-V optimization

An opt-in `gfx-shader-opt` prototype ran the existing bundled SPIRV-Tools optimizer after quad/warp/tidy/dispatch rewrites, identically in runtime and warm loaders. Passes: local access-chain conversion, single-block/single-store/multi-store elimination, CCP, simplification, dead-branch and dead-function elimination. No fast math, reduced precision, binding remap, interface removal or ID compaction. Input and output validation used Vulkan 1.1; failures retained the original module. Default was off.

A native ARM64 integration probe exercised 95 genuine locally supplied shader bundles loaded during the session, including the tablet's existing quad and tidy transformations. All 95 optimized successfully, 85 changed, combined word count 864609 -> 747560 (-13.54%). Entry-point interfaces, locations and descriptor bindings remained identical. A deliberately malformed input was rejected without mutating its original words. No shader material is included in this repository.

| Capture | 60-frame windows | Median FPS | Range FPS | Median draws | Passes |
| --- | ---: | ---: | ---: | ---: | ---: |
| Existing rewrites | 13 | 15.81 | 15.57–16.02 | 1631.6 | 53 |
| Additional optimizer | 12 | 15.36 | 15.09–16.18 | 1642.0 | 53 |

Sequential 45-second captures, not a simultaneous or locked-time benchmark. Animation, NPCs and lighting vary. There is no demonstrated gain; fewer SPIR-V words do not imply faster Mali machine code. The additional optimizer was disabled after the trial. Android reported thermal status 0 during the follow-up check.

## Native fragment subgroup operations

The Android host requests `DM_GFX_QUAD_DERIVATIVES=1` globally. The engine's comment identifies this as a workaround for Adreno helper-invocation shuffle results. Mali advertises fragment subgroup operations. A separate `gfx-quad-derivatives=0` trial uses the original subgroup instructions with the additional optimizer disabled. This flag changes module rewriting at process start; it is not an in-process A/B switch. Compatibility and measured performance must both be checked before retaining it.


The native subgroup trial had 13 complete windows: median 15.42 FPS (15.14–15.79), median 1645 draws and 53 passes. The user reported a correct image and the screenshot showed the same scene. There is no demonstrated gain over the original configuration; the marker is restored to its prior absent state. This does not establish a universal Mali policy or an exact regression size.

The optimizer prototype and native probe were archived outside the repository. Neither new renderer code nor experimental shader policy is retained in production. The original stable APK is restored after the trials; game assets and graphics preferences are preserved.


## Follow-up host scheduling sample

A sequential `/proc/<pid>/task/*/{stat,schedstat,status}` sample over approximately 22.5 seconds estimated about 1.27 CPU cores for the process in total. The main game thread used about 48.2% of one core, last CPU 6, allowed CPUs 0–7, nice -10; its runqueue wait was about 1.06% of the sample. The Mali backend thread used about 17%, last CPU 4, allowed CPUs 0–7, nice -20. These are approximate per-thread samples taken at different instants, not a simultaneous hardware trace. They do not prove a specific GPU bottleneck or rule out power limits; they do not justify another forced-affinity change.

The next source-level candidate is attachment lifetime/layout management: `make_pass` still constructs LOAD/STORE attachments with GENERAL layout and sampled descriptors also use GENERAL. Changing this requires whole-use tracking, including feedback/storage/copy/readback paths and the pipeline/render-pass caches. The earlier full-overwrite load-skip prototype had no demonstrated gain, and narrowing barriers alone was already rejected. No blanket layout, load/store or barrier change follows from these observations.
