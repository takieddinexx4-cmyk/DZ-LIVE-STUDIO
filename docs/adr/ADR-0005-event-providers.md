# ADR-0005: Event Providers

- Status: Accepted (2026-12-11)

## Context

Creators want comments, gifts, likes, and follows to drive alerts and
statistics. As of the 2026-12-11 evidence review, an official public API
for these live events is not proven available for this use
(TIKTOK_INTEGRATION.md). Community approaches exist but carry policy,
stability, and honesty risks, and simulated data must never masquerade as
real.

## Decision

Define an event provider interface in the core with three provider kinds:

1. **TEST provider** — generates clearly labeled TEST events for layout and
   alert design; never mixed into real statistics.
2. **Community provider** — **disabled by default**, opt-in only, with its
   risks stated in the UI.
3. **Official provider** — unavailable until TikTok grants documented API
   access; the slot exists so integration does not require redesign.

## Consequences

- 1.0.0 makes no official events claim.
- Enabling the community provider is an explicit owner decision.
- Any provider presenting simulated data as real is a bug by definition.
