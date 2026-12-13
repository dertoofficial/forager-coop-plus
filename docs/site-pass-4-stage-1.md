# Pass 4.1 — visual foundation

Base: `2c7daafbaafbf899debc8fd8450196d4655720f1`. Read both HTML documents, shared CSS, motion CSS, JS, sitemap, verification file and deployment workflow. The site uses two locales and a shared vanilla CSS/JS and WebGL runtime.

## Changes
- Shared spacing, typography, radius, target-size and focus tokens.
- Reserved room for projected hero screen at desktop/intermediate widths without clipping root overflow.
- Compact social links retained; keyboard skip link and visible two-tone focus added; Russian section labels translated.
- Browser QA is test-only; production still has no external runtime dependencies.

## Static contrast calculations
Ratios below use WCAG relative luminance on the listed solid foreground/background pairs. These are not pixel-sampled browser results and do not certify every gradient, state or WCAG criterion.

| Pair | Foreground | Background | Ratio |
| --- | --- | --- | ---: |
| Light body | #202b25 | #f3f5ed | 13.32:1 |
| Light card text | #202b25 | #fffef9 | 14.51:1 |
| Light muted | #526457 | #eef2e6 | 5.57:1 |
| Light link | #28613d | #fffef9 | 7.25:1 |
| Light link on subtle | #28613d | #eef2e6 | 6.44:1 |
| Dark body | #edf3e9 | #101914 | 15.88:1 |
| Dark card text | #edf3e9 | #19251e | 14.04:1 |
| Dark muted | #aebfb2 | #223128 | 7.08:1 |
| Dark link | #a7d796 | #19251e | 9.67:1 |
| Dark link on subtle | #a7d796 | #223128 | 8.32:1 |
| Hero heading | #f5f7ea | #142a23 | 13.99:1 |
| Hero muted base | #c1d5c7 | #142a23 | 9.83:1 |
| Download | #26321f | #f5ce70 | 8.95:1 |
| Telegram | #ffffff | #086c9d | 5.77:1 |
| Discord | #ffffff | #4752c4 | 6.42:1 |
| Tag | #edf4e9 | #162e26 | 12.88:1 |

## Browser gate
A separate workflow captures the previous revision and current revision using Chromium at 360, 390, 768, 1024 and 1440 px, for both locales and themes (20 cases per revision), records scroll overflow and transformed element bounds, tests keyboard skip focus and desktop hover extremes, checks images and JS errors, and saves PNGs plus JSON results. Actual results remain pending until the workflow completes. Local Chromium exists, but this session cannot retrieve the exact repository checkout over the network; source inspection and contrast math are not a substitute for browser validation.

## References
- https://vercel.com/design/guidelines
- https://www.w3.org/WAI/WCAG22/Understanding/contrast-minimum
- https://www.w3.org/WAI/WCAG22/Understanding/target-size-minimum

Next: review workflow results, fix any regressions or explicitly document unavailable checks, then stage 4.2.

## First browser run: infrastructure failure
Run 49092260329 failed before browser startup: Playwright 1.58.2 does not support Chromium on the runner's Ubuntu 26.04. npm installation succeeded; browser dependency installation failed. No visual assertions ran and no artifacts were produced. Pin the test runner to Ubuntu 24.04 and preserve the original pass-3 baseline commit for comparisons. Re-run required; no visual acceptance claimed.
