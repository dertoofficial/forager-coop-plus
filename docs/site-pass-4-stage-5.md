# Pass 4.5 — production QA and performance

Base 815e66353262ea08e0fe114e89a21b6cb51b52d0. Pages run 49093281059 succeeded. Reviewed the current two HTML documents, shared styles, script, deployment and QA workflow, test and roadmap.

## Verified prior evidence
- 49092462727: 20/20 passed for pass 4.2.
- 49092742399: 16/20 completed, four failed because the canvas remained hidden. The older shader used an invalid/reserved identifier, subsequently changed. The log does not include shader compiler output, so the exact runtime cause was not established.
- 49093281103: 17/20 completed, three failed with false !== true; no stack or phase was recorded. One of four detailed WebGL/motion cases completed. The precise failed assertion cannot be reconstructed from this log. 49092803077 was cancelled.
- Published 4.4 is live according to successful Pages deployment; no independent visual review in this session.

## Changes
Race-resistant modal focus/decoding, media preference compatibility, reduced-motion press states, stable render settling markers and shadow shader precision. Modal image loaded on demand, existing original captures unchanged. Test now waits for observable state and records phase/stack and shader warnings. Firefox and WebKit test UI and fallback, Chromium tests geometry shadow, camera and restoration with software WebGL. Added no-JS and no-WebGL cases. Post-deploy smoke checks inspect both live locales and resource URLs. Tests and instrumentation do not add production libraries.

Lab reports record LCP if supported, CLS session-window estimate, long task durations and resource sizes. Frame intervals sampled during orbit are headless software-renderer requestAnimationFrame intervals, not GPU FPS, INP, or hardware refresh-rate certification. Field p75 remains unavailable. Initial design goals LCP <=2.5s, INP <=200ms, CLS <=0.1 are targets, not claims. No traces on physical devices yet.

Repository source sizes before this change: English HTML 22652 bytes, Russian HTML 25934 bytes, CSS 39576 bytes combined, JS 30543 bytes, PNGs 89483 and 24803 bytes (uncompressed repository bytes, not measured network transfers). No image recompression needed for these modest source sizes.

## Gate
Run the browser matrix and inspect the artifacts, fix any remaining errors and document actual post-deploy results. A successful deployment alone is not final acceptance. The local browser environment could not resolve the public domain, so actual checks are delegated to CI; the new tests have not executed yet.

Next command: review results, repair outstanding failures, then close the pass with evidence. No further design expansion until the gate is reviewed.

## QA follow-up
Test probes read the default WebGL framebuffer immediately after a draw: assert nonempty colored geometry, transparency and no GL error. Initial-load lab observations are saved before interaction or reload. Pages package includes a revision marker so the public smoke check verifies the deployed commit rather than a hard-coded asset version. These checks are pending CI execution. No physical GPU or refresh-rate claims.
