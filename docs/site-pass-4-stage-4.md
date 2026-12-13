# Pass 4.4 — full motion engineering

Base: 366ee39ec2124b77767295440cc8d9e7aa00ec58. Both locale pages and shared CSS/JS were fetched and reviewed. Pages run 49092803138 succeeded. The first 4.3 test was still checking the current revision, and corrected run 49092803077 was pending at start. Real 3D acceptance remains open until logs are checked.

## Motion changes
- Nano: immediate press and selected state for controls and hotspots, motion tokens, no focus delay.
- Micro: directional gallery transition, separate analysis transition, single selected disclosure with immediate semantic updates and cancellation of stale animations.
- Big: stable reference rectangle for 3D tilt, reset on resize/pagehide, modal transform origin derived from opener without delaying native focus/close, existing time-based camera smoothing and shortest-path reset.
- Touch: horizontal swipe orbits scene; vertical scroll and pinch zoom remain native. Pointer cancellation releases capture. Offscreen WebGL stops requesting frames and resumes on reentry.
- User-facing reduce-motion switch, stored locally when storage is available; OS reduced-motion always wins. No runtime dependencies. No original capture or game code modified.

## Executed tests
{
  "rapidGallery": 12,
  "rapidHotspots": 18,
  "preferenceToggle": true,
  "systemOverride": true,
  "syntax": true
}
DOM simulation and JS syntax checks only. Added browser tests for rapid gallery/annotation selection, keyboard navigation, persisted preference and OS override. Actual browser timing and traces are outstanding. 60/120 Hz real device tests not performed. No FPS claims.

References: https://vercel.com/design/guidelines ; https://web.dev/articles/animations-guide

Next: review 4.3 and 4.4 browser results; fix regressions, complete cross-browser and performance QA, record actual traces and deployment at stage 4.5.
