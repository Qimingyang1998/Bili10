# Changelog

## 0.7.0 — 2026-12-01

- Native BB10/Q10 standalone client with account-bound recommendations, popular videos, search, QR login, history, favorites and followed-user videos.
- H.264 MP4 playback through a phone-local Range/cache transport; source-aspect video layout.
- Correct BB10 `seekTime` invocation, draggable progress, A/D held-key seeking in 15-second steps.
- Shared progress state for the numeric timestamp and slider thumb.
- Background native player lifecycle; release the previous decoder on source changes and coalesce pending commands.
- Regression coverage for Qt4 grammar, media ranges/cache, account response parsing, held keys, blocking-player lifecycle and QML playback controls.

The initial public release corresponds to app package version `0.7.0.11`. Basic use has received positive feedback from one Q10; broader device and performance testing remains open.
