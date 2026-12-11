# ADR-0002: libobs Loaded Dynamically at Runtime

- Status: Accepted (2026-12-11)

## Context

The engine is libobs from the pinned obs-studio 33.0.3 release. CI fetches
the official Windows x64 release; that download can fail, and users may run
the app in folders where the OBS runtime was not copied. A hard link-time
dependency would make the executable refuse to start in those cases, with
no explanation.

## Decision

Load `obs.dll` dynamically at runtime behind a core engine abstraction.
When the DLL (or a required symbol) is missing, the app still starts and
shows an explicit **engine-unavailable** state; scene preparation UI and
settings remain accessible, streaming/recording controls report why they
are unavailable.

## Consequences

- Packaging can succeed without libobs binaries (CI warns; `BUILD_INFO.txt`
  records whether they were included).
- Engine version is pinned by `scripts/ci/deps.lock.json`; upgrading OBS is
  a deliberate lock-file change plus retest.
- The abstraction boundary is also what allows the Linux core-only build
  (`-DDZ_WITH_QT=OFF`) to verify logic without libobs.
- Symbol/ABI drift surfaces as a clear unavailable state, not a crash.
