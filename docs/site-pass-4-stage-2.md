# Pass 4.2 — screenshot studio

Base 4338d3cf79ca5f50e552eeea2ae9b002efa56094. Both original dev.11 PNGs were opened and visually inspected. All five regions per capture were reviewed against the displayed originals. The Russian Back button region previously covered only part of the button; its new bounds cover the full button. LAN text bounds were tightened; the English name/address group adjusted. Bounds are visual percentage estimates, not pixel segmentation.

- Real CSS perspective stage, separate chassis, directional sheen and shadow refinements. Original images unchanged.
- Ten numbered hotspot buttons per locale (five per capture), synchronized with the existing native disclosures. Keyboard accessible; no JS fallback continues to show both original captures and direct image links.
- Native dialog offers Fit, 100% (one CSS pixel per source pixel), and 200% with scrollable viewport, source dimensions, Escape and focus return.
- No new third-party runtime dependency. WebGL and release links unchanged.
- Browser tests extended to exercise both tabs, all ten hotspots, three zoom modes and focus restoration. Tests not yet executed at commit time.
- Pass 4.1 initial test failed before assertions due to Ubuntu 26.04 incompatibility with pinned Playwright 1.58.2. Runner pinned to Ubuntu 24.04 in 4338d3cf79ca5f50e552eeea2ae9b002efa56094; corrected run 49092351562 was in progress when stage 4.2 work began. This is an explicitly recorded outstanding acceptance gate, not a passed result.

References: https://vercel.com/design/guidelines ; https://playwright.dev/docs/intro

Next: review 4.1 and 4.2 browser runs; correct regressions before stage 4.3 or document unavailable checks.
