# Website: pass 4 — production polish

This is a work plan, not an estimate of model compute or elapsed time. Each stage is an independently reviewable change, with its own acceptance gate. Do not start the next stage until the preceding gate passes or its limitation is explicitly recorded. Preserve the Russian and English pages, the historical dev.11 captures, the existing release URLs, and compact community links.

## Progress ledger
- **4.1 — browser matrix passed with 4.2 (20/20 current cases, Chromium 145.0.7632.6):** design tokens, responsive spacing, keyboard skip link, focus ring, localized section labels, contrast checks, browser baseline workflow. Read `docs/site-pass-4-stage-1.md` before advancing; update the acceptance status with actual workflow evidence.
- **4.2 — browser matrix passed (20/20, including gallery and zoom assertions):** original captures inspected, annotation bounds corrected, interactive hotspots, zoom and optical stage refinements. See `docs/site-pass-4-stage-2.md`. Run 49092462727 succeeded; original baseline 4/20 failures, current 0/20 failures. Artifacts 16667247744. Manual pixel-level visual sign-off remains open.
- **4.3 — implementation landed, first browser run failed, retest required:** richer original voxel geometry, cached directional shadow map, linear-light shading, camera fit and presets, context recovery; see `docs/site-pass-4-stage-3.md`.
- **4.4 — implementation landed, three browser cases failed, retest required:** interruptible gallery/disclosure, motion preference, stable pointer reference, touch orbit, viewport-aware suspension; see `docs/site-pass-4-stage-4.md`. 4.3 deployment succeeded, but corrected browser run 49092803077 was pending at start; do not claim acceptance until logs confirm.
- **4.5 — QA implementation landed, final acceptance pending:** regression hardening, detailed assertion diagnostics, Chromium/Firefox/WebKit matrix, no-JS and no-WebGL tests, laboratory metrics and post-deploy verification. See `docs/site-pass-4-stage-5.md`. Do not mark the pass complete until test results are reviewed; on next "Делай", repair failed assertions or document remaining limitations. On the next "Делай", review current site files and workflow results; fix blocking failures or explicitly document unavailable checks before the next stage. One independently reviewable stage per command; do not redo completed work.

## Work allocation
The percentages below allocate **planned work**, not tokens, GPU time, model capability or predicted speed. One stage per work session; if a gate cannot be completed, split the stage and record outstanding tests. Every stage: approximately 15% inspection/design, 45% implementation, 30% tests and review, 10% documentation/rollback. This is a planning choice, not telemetry.

| Stage | Share of total work | Deliverable |
| --- | ---: | --- |
| 1 — baseline and visual system | 15% | Device screenshots, tokens, layout and contrast audit |
| 2 — screen studio and screenshot analysis | 20% | Responsive layered screen, zoom/inspection and annotation verification |
| 3 — 3D lighting and geometry | 20% | Refined model and calibrated light/shadow, tested fallback |
| 4 — motion engineering | 25% | Full nano, micro and big motion audit and integration |
| 5 — production QA and release | 20% | Real browser traces, regression matrix, documented release |

### Stage 1. Baseline and visual system
- Inspect both pages at 360, 390, 768, 1024 and 1440 CSS pixels; capture actual before images. Establish typography, spacing, color, depth and motion tokens. Review keyboard navigation and WCAG AA contrast; retain original branding.
- Acceptance: no horizontal overflow at the specified widths; text contrast >= 4.5:1 for normal text and >= 3:1 for large text where applicable; links, focus states and both languages verified. Document any missing browser capability.

### Stage 2. Studio and analysis
- Refine the isolated screenshot object, optical depth, reflections and shadow direction; preserve unaltered original pixels in the inspection view. Improve keyboard-accessible zoom and compare annotations against the actual captures; no fabricated measurements.
- Acceptance: all 10 regions (five per capture) checked against originals; modal close, focus return, tab switching and direct-image fallback tested. No image crop obscures source UI in the inspection view.

### Stage 3. Real 3D
- Improve voxel silhouettes, key/fill/rim lighting, shadow grounding and camera framing. Preserve compact geometry and static buffers; test WebGL loss/restore and unsupported WebGL.
- Acceptance: at least 3 angles rendered in a real browser, no shader errors, clipping or stuck controls; record actual draw counts, buffer pixels and frame traces. Budget target: <= 4 draw calls/frame, <= 1 million render pixels initially; raise a cap only with a documented measurement. No idle animation loop.

### Stage 4. Motion engineering
- Nano: press, focus, selected states; immediate input, no animated focus delay.
- Micro: gallery language switch, annotation highlight, disclosure, modal controls; interruptible transitions, no queued clicks.
- Big: hero spatial movement, screenshot inspection open/close, camera orbit/reset; continuous time-based damping, reduced-motion fallback, mobile alternative.
- Proposed token ranges: nano 70–110 ms, micro 140–240 ms, big 280–450 ms; decorative light fade may exceed this where it does not hide content. Damping constants are implementation choices; tune against traces and visual review.
- Acceptance: rapid repeated clicks, pointer exit, resize, hidden tab, motion preference change and keyboard operation pass; no continuous frame requests at rest. Test 60 Hz and 120 Hz if available; 16.67 ms and 8.33 ms are theoretical frame intervals, not guaranteed runtime. Record missed frames and main-thread traces, not guessed FPS.

### Stage 5. Production QA
- Run browser tests in Chromium, Firefox and WebKit where available. Check both locales, mobile widths, keyboard, reduced motion, disabled JS and unavailable WebGL. Use Lighthouse/DevTools as appropriate, record tool and device versions.
- Targets (not claimed scores): LCP <= 2.5 s, INP <= 200 ms, CLS <= 0.1 at p75 in field data when sufficient data exists. Lab results must be labeled separately (TBT is not INP). Check initial CSS/JS and image transfer sizes, JS errors, deployment and actual public page.
- Acceptance: recorded results and unresolved limitations, one reversible commit per stage, deploy success and post-deploy smoke check; no success claim for unrun tests.

## References
- https://vercel.com/design/guidelines
- https://web.dev/articles/animations-guide
- https://web.dev/articles/vitals
- https://github.com/emilkowalski/skills/blob/main/skills/emil-design-eng/SKILL.md

## Pass 3 baseline
Motion tokens, input-driven pointer damping, gallery and annotation transitions, native modal motion and orbit easing are introduced in pass 3. Actual browser performance and visual sign-off remain open until measured.
