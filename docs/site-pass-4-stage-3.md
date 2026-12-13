# Pass 4.3 — real 3D and lighting

Base bf4b66cc62cd36cf49ae51c8ff709a80d6e8c097. The previous Pages deployment 49092462754 succeeded; visual baseline 49092462727 was still in progress (Chromium installation and baseline capture completed; current revision tests running). Earlier runner-fix run was cancelled by the subsequent commit. These are outstanding acceptance gates; no passed visual result is claimed.

## Renderer
Original voxel geometry expanded: layered island, paths, four distinct adventurers, orchard, chest, stones and flowers. Static interleaved mesh, world-space warm key/cool fill/rim, linear-light diffuse and material-dependent specular. Cached 512x512 directional shadow map rendered from geometry once per context, sampled with 3x3 PCF; ambient-only fallback if the shadow framebuffer or shadow shader is unavailable. The map is reused during orbit; no dynamic shadow rendering per camera frame. Camera fit uses conservative bounds and finite interpolation; Front and High view presets added. Context loss cancels work and restores the mesh and shadow map on recovery.

## Executed mock test
{
  "triangles": 2688,
  "initialDraws": 2,
  "steadyDraws": 1,
  "pixels": 999540,
  "idleFrames": 0,
  "restoreDraws": 2
}
These values are from a simulated GL/context and frame scheduler, not GPU benchmarks. Shader compilation was simulated; actual browser rendering remains required.

## Real-browser QA
Extend the existing Chromium tests to capture three angles per selected locale/viewport, check draw settling and pixel caps, and exercise WEBGL_lose_context if available. Chromium uses software ANGLE/SwiftShader in CI; timings there are not real-device FPS. Avoid cancelling an in-progress baseline on new pushes so evidence is preserved. No new runtime libraries. Original screenshots unchanged.

Next: review real test results and fix failures before 4.4 or explicitly record outstanding verification.

## Subsequent evidence
Run 49092462727 completed successfully: Chromium 145.0.7632.6, baseline 20 cases / 4 failed; current 20 cases / 0 failed. Artifact 16667247744 contains before/after screenshots and reports. The previous revision passed the scripted responsive, keyboard and studio checks; this does not certify every visual detail. The 4.3 renderer has a GLSL portability follow-up: avoid reserved identifiers, match varying precision, and disable color dithering during packed-depth rendering. A no-WebGL browser test is added. Real shader compilation and GPU output remain pending for the corrected 4.3 revision.
