# Package tests need a UTF-8 locale (release-container finding)

- **Date:** 2026-11-29
- **Status:** root-caused; fix in `packaging/debian/rules`
- **Discovered while:** releasing 1.2.17 — the Ubuntu 26.04 package
  target failed `/font/default-playlist-font-is-unicode-fontset`
  (`tests/test-font-load.c:159`, `gdk_text_width_wc(font, U+2019)` is
  0); Linux Mint 22.3 never reached the font tests (failed earlier at
  the stale cppcheck baseline, `readdirCalled` line shift after the
  fontset edit).

## Measured evidence (one-off workflow probing both release images)

- Font existence: the ISO10646-1 twins at the default sizes
  (12-110/13-120 semicondensed, 20-200 normal) do **not** come from the
  X server's built-in font module (as claimed in
  `2026-11-29-unicode-fontset-defaults.md`); before `xfonts-base` both
  images list only ISO8859-1 semicondensed fonts. With `xfonts-base`
  installed, all three target fonts match on both images.
- Locale per image: Mint 22.3 sets `LANG=en_US.UTF-8`; the bare
  `ubuntu:26.04` image sets **no** locale, so GTK+ falls back to the
  `C` locale.
- Running `tests/test-font-load` under four locales on both images:

  | `LC_ALL`     | ubuntu:26.04 | mint22.3  |
  |--------------|--------------|-----------|
  | unset (`C`)  | FAIL         | FAIL      |
  | `C`          | FAIL         | FAIL      |
  | `C.UTF-8`    | **PASS**     | **PASS**  |
  | `en_US.UTF-8`| FAIL (not generated in the image) | PASS (pre-generated) |

- Conclusion: GDK's fontset wide-char path is locale-bound. Under a
  non-UTF-8 locale Xlib never binds the fontset's ISO10646-1 entry, so
  U+2019 measures 0 wide. The defaults themselves are correct: the
  failure is a test-environment artifact. Real desktops run UTF-8
  locales, which is why developer machines and the Mint image pass.

## Decision

- `packaging/debian/rules` pins the test phase to
  `LC_ALL=C.UTF-8`: always available on Debian/Ubuntu (no
  `locale-gen`), passes on both release containers, and mirrors the
  desktop environments users actually run. Narrowly scoped to
  `override_dh_auto_test`; package building itself stays
  locale-untouched.
- The cppcheck baseline line for `xmms/playlist.c` was refreshed
  (439 → 444) in a separate change; local cppcheck 2.19 no longer
  emits `readdirCalled`, which is why the local lint gate missed the
  drift while the containers' cppcheck 2.13 flagged it.
- The one-off probe workflow
  (`debug-container-fonts.yml`) is deleted once this lands; it is
  never a release gate.

## Consequences

- `make deb` and the release workflow's package jobs are now
  deterministic about the fontset tests regardless of the runner's
  locale.
- The pushed `v1.2.17` tag pointed at a tree that cannot pass its own
  package gate (stale lint baseline, no locale). Moving a pushed tag
  contradicts `docs/releases.md` and `AGENTS.md`; the maintainer
  explicitly approved this one-time exception (2026-11-29) because no
  Release, draft or published, had ever been created for the tag. The
  standing policy is unchanged: treat pushed tags as final and cut a
  new patch version instead.
