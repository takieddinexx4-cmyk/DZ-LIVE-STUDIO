# ADR-0003: Virtual Camera Approach

- Status: Accepted for 1.0.0 (2026-12-11); driver work deferred

## Context

Path B sends the program output into TikTok LIVE Studio as a virtual
camera plus virtual audio. On Windows there are two virtual camera
technologies: DirectShow filters (works on Windows 10 and 11, widely
accepted by capture apps) and Media Foundation virtual cameras (newer,
Windows 11 oriented, more restrictive). A bundled driver/filter also needs
correct registration, signing considerations, and testing against LIVE
Studio, which is a third-party documented path with no acceptance
guarantee.

## Decision

- Target **DirectShow** first when a bundled virtual camera is built
  (covers Windows 10 + 11); evaluate Media Foundation later.
- **1.0.0 does not bundle a virtual camera driver/filter.** It ships
  preflight detection of virtual camera/audio devices and an honest status
  display, so the owner can use external virtual camera/audio software and
  see exactly what the app detects.

## Consequences

- No claim that TikTok LIVE Studio will accept any given device; the UI
  says so.
- Path B verification requires the owner's qualified-account test
  (PHASE0_CHECKLIST.md step 5) before any stronger claim.
- Future bundled-driver work must include registration/unregistration,
  signing, and a clean-VM test matrix (TEST_PLAN.md).
