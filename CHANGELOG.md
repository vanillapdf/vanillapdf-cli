# Changelog

All notable changes to **vanillapdf-cli** are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- `extract-text` — extract text as UTF-8, in drawing order or arranged as on the
  page (`--layout`), or as JSON with the position and font of every run (`--json`).
- `sign add` accepts Ed25519 keys from PKCS#12 files, with `--digest sha512`.

### Changed

- Release archives contain only the CLI: the binary, `LICENSE`, `NOTICE.md`, and
  `README.md`, without the vanillapdf library, headers, or CMake config.
- Linux archives are built on Rocky 9 and run on glibc 2.34 or newer.
- Built against vanillapdf 2.4.0-alpha.2 (previously 2.3.0).
- macOS archives require macOS 15 or newer (previously macOS 14), matching
  vanillapdf 2.4.
- The deb and rpm packages are named `vanillapdf-cli` (previously `vanillapdf`)
  and require `libvanillapdf` 2.4.0 or newer.
- Dependencies updated to vcpkg 2026.10.16, including OpenSSL 3.6.5.
- Release SBOMs list the libraries linked into the binaries.

### Fixed

- `sign verify` exits with 1 when a signature is not valid, including one with an
  untrusted certificate. It used to exit with 0.
- `sign verify` shows whether a signature covers the whole document, and warns when
  the document was changed after the last signature.
- `sign verify` reports a signature with an invalid byte range as invalid, and still
  checks the other ones.
- `sign verify` and `sign list` no longer fail on documents without a form.
- `metadata set` with an empty value, such as `--title ""`, removes the field
  again. With CLI11 2.7 it silently left the field unchanged.

## [0.1.0] - 2026-07-07

### Added

- `info` — display file metadata (title, author, subject, keywords, creator,
  producer) and page count, with UTF-8 text-string decoding and optional
  `--json` output.
- `metadata set` — write document information fields (title, author, subject,
  keywords, creator); an empty value removes a field, and the information
  dictionary is created when absent. `Producer` and `ModDate` are always
  stamped, and encrypted documents can be edited with `-p` / `--password`.
- `merge` — combine multiple PDFs into a single document.
- Page ranges for `-p` / `--pages` in `split`, `rotate`, and `pages delete`:
  `1-3,7`, `first` / `last` (aliases `begin` / `end`),
  `odd` / `even`, and `!` exclusions. A page outside the document is an error.
- `split` — extract selected pages into a new PDF.
- `pages` — page-level editing: `delete` and `insert` pages,
  preserving the rest of the document.
- `rotate` — rotate pages by 90 / 180 / 270 degrees, cumulative with existing
  rotation.
- `compress` — compress and optimise a PDF using vanillapdf's built-in
  compression.
- `encrypt add` / `encrypt remove` — add or remove password encryption with
  user and optional owner passwords. Supports `--algorithm` (AES or legacy RC4),
  `--bits` (AES 128/256, default 256; RC4 40/128), and `--allow` to grant
  specific document permissions (print, copy, modify, etc.).
- `sign add` / `sign list` / `sign verify` — apply, list, and verify digital
  signatures using PKCS#12 certificates. `sign add` records `--name`, `--reason`,
  and `--location`, and stamps the signing time (unless `--no-signing-time`).
  `sign list` shows those fields and the signing time and supports `--json`;
  `sign verify` also supports `--json`. Listing tolerates a malformed signature
  (reported as an error entry) instead of aborting.
- `validate` — validate PDF file structure (header, cross-reference tables,
  trailer), reporting Info / Warning / Error issues, with `--strict` and
  `--json` options.
- Global flags: `--version`, `--copyright`, `-v` / `--verbose`, and
  `--log-level`.
- Distribution: prebuilt archives from a tag-driven release workflow — Linux
  x64 and arm64, Windows x64 and arm64, and macOS x64 and arm64 — with
  build-provenance and SBOM attestation. A Homebrew formula template and Debian/RPM CPack
  configuration are included as scaffolding for future package-manager channels.

### Not yet supported

- Removing signatures (`sign remove`) — the vanillapdf library exposes no
  signature-removal API yet, so the command is not offered.

[Unreleased]: https://github.com/vanillapdf/vanillapdf-cli/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/vanillapdf/vanillapdf-cli/releases/tag/v0.1.0
