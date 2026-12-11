# DZ LIVE STUDIO — Overlay Widgets

Self-contained HTML widgets for use as browser-source overlays. Each widget is a
single `.html` file with inline CSS/JS only: no external resources, no `eval`,
no inline event handlers (`addEventListener` only). Event text is rendered with
`textContent` only (never `innerHTML` with event data), so chat text cannot
inject markup. Background is transparent; cards use glassmorphism and are
Arabic RTL friendly with English labels.

## Widgets

| id | Purpose |
|---|---|
| `recent-follower` | Latest `follow` event |
| `recent-gift` | Latest `gift` event (name and count when present) |
| `top-gifters` | Leaderboard of gifters |
| `top-likers` | Leaderboard of likers |
| `gift-goal` | Progress toward `?goal=` from real gift events only |
| `chat-box` | Latest comments |
| `countdown` | Local timer from `?minutes=` |
| `social-links` | Links from `?links=` (JSON-encoded array of `{label,url}`) |
| `viewer-count` | Current viewer count |
| `event-feed` | Latest events of all types |

Each widget ships a `<id>.manifest.json` with `id`, `name` (`ar`/`en`/`fr`),
`requiredEvents`, `settingsFields`, `minAppVersion`, and `version`.

## Event contract

Widgets poll the same origin every 1500 ms:

```
GET /events?t=<token from URL query>&since=<lastId>
```

Response JSON shape:

```json
{
  "events": [ { "type": "comment", "source": "official", "...": "..." } ],
  "leaderboard": { "gifters": [], "likers": [] },
  "viewerCount": 0
}
```

`LiveEvent` fields: `type` (`comment` | `gift` | `like` | `follow` | `share` |
`join` | `viewer_count` | `subscribe`), `source` (`official` | `community` |
`test`), `username`, `displayName`, `avatarUrl`, `text`, `giftName`,
`giftCount`, `giftValue`, `likeCount`, `viewerCount`, `timestampMs`. Events may
also carry a numeric `id`; when present the widget advances `since` to the
highest id seen and de-duplicates by id.

Rules honored by every widget:

- Events with `source: "test"` show a visible **TEST** badge.
- Empty state is honest: "Waiting for events / بانتظار الأحداث". No fake
  names, avatars, or statistics are ever invented.
- An avatar `<img>` is used only when `avatarUrl` is an `https:` URL;
  otherwise an initials circle is shown.
- `gift-goal` sums `giftValue * giftCount` (count defaults to 1) over real
  gift events received; `?goal=` defaults to 1000 when missing/invalid.
- `countdown` reads `?minutes=` (default 5) and runs a local timer.
- `social-links` parses `?links=` with `try/catch`; invalid JSON shows the
  empty state. Only `https:` URLs become links; labels/URLs are `textContent`.

The token `t` is taken from the widget URL query string and forwarded to
`/events`; widgets never store it.

## DZOverlay inventory mapping (inspiration only)

The user's previous project, DZOverlay (`~/workspace/DZOverlay`), has 17 widget
designs (DZ-01..DZ-17). They are mapped below to these widget ids as concept
inspiration/mapping only. **No code or assets were copied from DZOverlay**;
these widgets are original, minimal implementations of the shared concepts.
Rich DZOverlay-style artwork can be re-created natively in DZ LIVE STUDIO later.

| DZOverlay concept | DZ LIVE STUDIO widget id |
|---|---|
| DZ-01 follow alert (ice dragon) | `recent-follower` |
| DZ-02 gift alert (royal gold) | `recent-gift` |
| DZ-03 welcome (fantasy castle) | `event-feed` (join events) |
| DZ-04 VIP (royal throne) | `event-feed` (subscribe events) |
| DZ-05 top supporters (diamond podium) | `top-gifters` |
| DZ-06 leaderboard bars | `top-gifters` / `top-likers` |
| DZ-07 gift goal | `gift-goal` |
| DZ-08 Heart Me | `top-likers` |
| DZ-09 follower counter | `viewer-count` (count display pattern) |
| DZ-10 social card | `social-links` |
| DZ-11 stream timer | `countdown` |
| DZ-12 comment highlight | `chat-box` |
| DZ-13 gaming overlay | `event-feed` |
| DZ-14 join (phoenix) | `event-feed` (join events) |
| DZ-15 member (royal gold) | `event-feed` (subscribe events) |
| DZ-16 love follow (pink) | `recent-follower` |
| DZ-17 like alert | `top-likers` / `event-feed` (like events) |
