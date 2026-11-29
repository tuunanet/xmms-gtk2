# Plan: Unicode fontset defaults and a HiDPI font snap

Date: 2026-11-29
Status: Implemented on `feat/unicode-fontset-defaults`.
Follow-up to `2026-11-27-playlist-font-native-default.md`.

## Problem

On a HiDPI display (skin scale 2) the default playlist font stops
loading outright, with startup noise:

```
The font "-misc-fixed-medium-r-semicondensed--24-220-75-75-c-60-iso8859-1"
does not support all the required character sets for the current
locale "en_US.UTF-8" ... (Missing character set "ISO8859-1") ...
** WARNING **: Failed to open font: "-misc-fixed-...-iso8859-1".
```

and internet-radio titles render mojibake ("The worldâ€¦s #1"):
UTF-8 bytes drawn raw with an ISO8859-1 font.

## Measured evidence (Xvfb + xfonts-base + X server built-ins)

- Skin scale 2 rewrites the 6x12 default to a 24px semicondensed
  XLFD. `gdk_font_load` and `gdk_fontset_load` both return NULL:
  bitmap XLFDs cannot upscale, and no font set ships a 24px
  semicondensed fixed (the family tops out at 13px). The loader fell
  back to the `fixed` alias — a 10px ISO8859-1 font, too small for
  the 2x UI and without Unicode coverage.
- The charset-warning block appears because the pattern matched
  *nothing* (even "ISO8859-1" is listed missing from an iso8859-1
  font name).
- The X server's built-in font module ships `iso10646-1` twins of the
  exact defaults — semicondensed 12px and 13px, normal 10x20 — on
  every Xorg/XWayland, independent of installed font packages.
- GDK2's wide-char API only supports fontsets, not single 2-byte
  fonts; with a fontset, both the wide-char path and the byte path
  (`XmbDrawString`) render U+2019 correctly. Pixel probes: the
  correct render differs from the mojibake render (91 px) and from
  the ASCII-apostrophe render only at the quote glyph (17 px).
- The 11px server bitmap-downscale still loads (90% scale works);
  upscaling does not.

## Decision

- **New default fonts are two-entry Unicode fontsets**:
  `-misc-fixed-medium-r-semicondensed--12-110-75-75-c-60-iso10646-1,-misc-fixed-medium-r-semicondensed--12-110-75-75-c-60-iso8859-1`
  (playlist; main window analogous at 13px). The ISO10646-1 entry is
  a server built-in; the Latin-1 entry keeps ASCII metrics identical
  to the old default (54px test string, ascent 10 / descent 2), so
  there is no reflow. Stream titles with U+2019 render correctly on
  both drawing paths, with or without `use_fontsets`.
- **HiDPI snap**: when the scaled XLFD fails to load, known defaults
  snap to `-misc-fixed-medium-r-normal--20-200-75-75-c-100-…` (10x20,
  the largest real bitmap font, both encodings) at skin scales of 2x
  and up. Custom font strings retry unscaled instead of snapping to a
  different family.
- **Migration**: the Latin-1 defaults join the historical-font
  migration (`XMMS_INTERIM_LATIN1_PLAYLIST_FONT` /
  `XMMS_INTERIM_LATIN1_MAINWIN_FONT` in `util_font_resolve_default()`
  and the `read_config()` lists). Stored old defaults resolve to the
  new fontset at load time immediately and persist at the next
  `save_config()`.
- **Charset-report suppression**: gdk_fontset_load_for_display()
  reports the locale's missing legacy charsets via `g_printerr`,
  bypassing the g_log machinery (no handler or writer sees it), so
  `util.c` installs a filtering printerr handler: swallow exactly the
  "does not support all the required character sets" / "(Missing
  character set" reports, forward everything else. No installable
  font set covers all ~15 reported charsets at these sizes, so the
  reports are pure noise; real font-load failures still warn through
  `g_warning("Failed to open font")`.
- `util_font_scale_name` now scales each entry of a comma-separated
  fontset string; aliases pass through unscaled.

## Rejected alternatives

- **Single-entry ISO10646-1 defaults without a fontset**: GDK2's
  wide-char API returns 0 for single 2-byte fonts, and the byte path
  garbles ASCII into XChar2b pairs; unusable.
- **Full-charset fontset strings** (iso8859-2..15, KOI8-R, JISX0208,
  KSC5601, GB2312 entries) to silence GDK by coverage: xfonts-base
  lacks most of them at semicondensed sizes; composing 16px CJK fonts
  into a 12px set mixes glyph heights and still warns.
- **Suppressing via g_log**: the reports never reach it (verified
  with per-domain handler, NULL-domain handler, default handler, and
  writer probes — only `g_printerr` matches the disassembly).
- **Keep Latin-1 defaults and transliterate titles**: lossy; loses
  typographic quotes the streams actually send.

## Tests

`tests/test-font-load.c` (runs on the real font inventory under
Xvfb; `g_log_set_always_fatal(WARNING)` makes any leaked warning
abort, so the suppression is self-validating):

- `/font/default-playlist-font-is-unicode-fontset` — the default is a
  comma fontset with an iso10646-1 entry; loads under both
  `use_fontsets` values with the Latin-1 twin's exact metrics; a
  U+2019 wide-char width is nonzero (real glyph, not substitution).
- `/font/default-mainwin-font-is-unicode-fontset` — same shape for
  the main window font.
- `/font/latin1-playlist-default-migrates` — the old default resolves
  to the new one with identical metrics.
- `/font/hidpi-snap-playlist-font` — the snap keys on a resolved
  default and scale >= 200, returns the 10x20 fontset, which loads
  with ascent+descent 20 and 10px ASCII advance.
- `/font/scale-fontset-scales-every-entry` — the 200% rewrite hits
  both entries (the size that no font ships, driving the snap);
  90%/clamped expectations updated to two-entry forms.

End-to-end: the app launched under Xvfb with a stored Latin-1 default
plus `skin_scale=2.0` and `use_fontsets=FALSE` starts with zero font
warnings on stderr (only the environment's unrelated ALSA mixer note
and the known GtkSpinButton deprecation remain), and the 2x playlist
renders crisp 10x20 text.

## Follow-up: repairing double-encoded playlist titles

After the font fix, one stored netradio title still showed
"worldâ□□s": the playlist file itself contained the title as
double-encoded UTF-8 (`â` U+00E2 + U+0080 + U+0099 — the original
`’` bytes E2 80 99 misread as ISO8859-1 and re-encoded by an earlier
tool), and the now-faithful renderer draws exactly those characters.

- **`xmms_charset_repair_double_utf8()`** (libxmms/charset.c):
  repairs only round-trip-exact cases — valid UTF-8 that encodes back
  to ISO8859-1 and re-decodes as UTF-8 with at least one multibyte
  sequence. Genuine Unicode fails the ISO8859-1 encode (em dashes,
  CJK), pure ASCII has no multibyte sequences, and genuine Latin-1
  bytes fail validation — all pass through untouched. Idempotent.
- **Hooks** (all title ingestion points, byte-transparent pipelines
  verified first): m3u `#EXTINF` titles (`parse_extm3u_info`), PLS
  `TitleN=` entries and playlist-load insertion
  (`__playlist_ins_with_info`), and live plugin titles
  (`playlist_set_info`). The stored file heals on the next
  `save_config()`.
- Verified against the user's real playlist: the garbled entry renders
  as "The world’s #1 ..." (the built-in font's U+2019 glyph), and
  `tests/test-charset-repair.c` covers the exact stored bytes,
  idempotence, clean Unicode (quote, en dash, e-acute, hiragana),
  invalid UTF-8, and NULL.

## Follow-up 2: ASCII display filter for bitmap drawing

Glyph truth via XDrawString16: the built-in Unicode fixed fonts have a
proper comma-quote for U+2019 at most sizes (12px semicondensed
included) — but the X11 UTF-8 locale conversion (XmbDrawString /
XwcDrawString) folds typographic punctuation into ISO8859-1 C1 bytes,
and the ISO8859-1 PCF's glyph in that slot varies in quality by size:
the 10x20 (the 2x snap font) draws U+2019 as a cent-sign-like mark.
Pixel-diffing the true glyphs against the app-path output isolated the
conversion, not the 10646 font.

- **`util_filter_text()`** (util.c): display-time byte filter mapping
  the CP1252-style punctuation sequences (‘ ’ ‚ “ ” „ – — − and …) to
  their ASCII counterparts. Applied at draw only — playlist list draw
  (both byte and wide-char paths, one shared call site) and
  `textbox_set_text` (covering the skin-font and X-font marquee) — so
  stored strings keep their real characters. Classic skinned players
  drew ASCII punctuation; this is the native look for the bitmap UI.
- `tests/test-text-filter.c`: mapping, pass-through for other
  Unicode/ASCII, idempotence, NULL. The playlist e2e against the
  user's real playlist now shows "The world's #1 ..." at 2x with no
  artifacts.
