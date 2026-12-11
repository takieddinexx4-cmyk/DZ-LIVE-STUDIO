# libobs / obs-studio

- Component: libobs from obs-studio release 33.0.3, obtained in CI from the
  official GitHub release of `obsproject/obs-studio`
  (https://github.com/obsproject/obs-studio/releases/tag/33.0.3).
- License: GNU General Public License version 2 or later
  (GPL-2.0-or-later). This is the main reason DZ LIVE STUDIO itself is
  GPL-2.0-or-later (see `docs/adr/ADR-0001-license.md`).
- License text: https://www.gnu.org/licenses/gpl-2.0.txt
- Source code: https://github.com/obsproject/obs-studio (tag 33.0.3)

libobs is loaded dynamically at runtime (`obs.dll` next to the executable).
If the DLL is absent, DZ LIVE STUDIO starts with an engine-unavailable
state. OBS and obs-studio are trademarks/projects of the OBS Project;
DZ LIVE STUDIO is not affiliated with or endorsed by the OBS Project.

This file is a summary for convenience, not a replacement for the license
text itself.
