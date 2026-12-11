# ADR-0001: License — GPL-2.0-or-later

- Status: Accepted (2026-12-11)

## Context

DZ LIVE STUDIO builds on libobs from obs-studio, which is licensed
GPL-2.0-or-later. Distributing binaries that load and combine with libobs
requires GPL-compatible licensing of the combined work. Qt is used under
LGPLv3 with dynamic linking, which is compatible with a GPL application.

## Decision

License the whole project **GPL-2.0-or-later**. Ship a `LICENSE` notice
with the canonical text URL (https://www.gnu.org/licenses/gpl-2.0.txt) and
a `LICENSES/` directory summarizing Qt (LGPLv3), libobs (GPL-2.0-or-later),
and FFmpeg licensing with source locations.

## Consequences

- Anyone may use, study, share, and modify the app; distributed derivatives
  must remain GPL with source available.
- No proprietary/closed distribution of this codebase as-is.
- Third-party components keep their own licenses; summaries in `LICENSES/`
  are conveniences, not replacements for the license texts.
