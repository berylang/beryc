# Bery 1.1.0

UTF-8 support: write source, identifiers, strings and characters in any language.

## Highlights
- UTF-8 source files, including a leading BOM; invalid bytes are rejected with a clear error
- Unicode identifiers (e.g. `func 加法(int 甲, int 乙)`)
- Unicode strings and chars, with `\u{XXXX}` escapes
- `char` is now a Unicode code point (32-bit)
- `len()`, indexing, `substr()` and `for-in` on strings work on characters, not bytes
- UTF-8 aware `print()` and `inputChar()`, with UTF-8 console mode on Windows
- Diagnostic columns and carets are measured in characters
- New diagnostics ERROR118-ERROR121

## Breaking changes
- The `char` ABI changed from `i8` to `i32`, so `libbre` must match the compiler. Reinstall the full package; don't mix versions.
- String `len()`, indexing and `substr()` count characters, not bytes. ASCII-only code is unaffected.

## Known limitations
- `s[i]` and `len()` are O(n), so `for-in` over very long strings is O(n²).
- The non-ASCII identifier rule is approximate (letters, digits and combining marks are allowed; punctuation, symbols and emoji are not).
- Carets under double-width characters (CJK, emoji) may be off by one column.

## Downloads
| Platform | File |
|---|---|
| Linux x64 | `bery-1.1.0-linux-x64.tar.xz` |

The Windows build for 1.1.0 is coming soon. Windows users can keep using 1.0.0.

Verify with `SHA256SUMS.txt`:

    sha256sum -c SHA256SUMS.txt

## Install
See https://berylang.in/download

**Full changelog:** https://github.com/berylang/beryc/blob/main/CHANGELOG.md