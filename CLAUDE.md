# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

vanillapdf-cli is a C++17 command-line tool for PDF files. It is built on the C API of the
[vanillapdf](https://github.com/vanillapdf/vanillapdf) library, with [CLI11](https://github.com/CLIUtils/CLI11)
for the arguments and fmt for formatting. The executable is `vanillapdf-cli`.

## Quick Reference

```bash
# Windows: static, as the shared build cannot find the OpenSSL legacy provider
cmake --preset vcpkg-static -B build-static          # needs VCPKG_ROOT
cmake --build build-static --config Release
ctest --test-dir build-static -C Release -j 6 --output-on-failure

# Linux / macOS
cmake --preset vcpkg                                 # needs VCPKG_ROOT, or use the preset "ci"
cmake --build build
ctest --test-dir build -j 6 --output-on-failure

# One command or one unit test
ctest --test-dir build -R cli_split --output-on-failure
```

## Rules

Read the one that applies before changing something:

| File | About |
|---|---|
| `.claude/rules/architecture.md` | Source layout, how commands work, the parts of `extract-text` |
| `.claude/rules/coding-style.md` | How new code has to look |
| `.claude/rules/c-api.md` | Calling vanillapdf: ownership, errors, known traps |
| `.claude/rules/testing.md` | Which kind of test to write, fixtures, fuzzing |
| `.claude/rules/build-system.md` | Presets, options, where to list new files |
| `.claude/rules/ci-cd.md` | Workflows, releases, packages |
| `.claude/rules/common-tasks.md` | Steps for a new command, option, helper or dependency |

## Naming

- "Vanilla.PDF" (with a dot) for the brand in documentation and messages
- "vanillapdf" and "vanillapdf-cli" (lowercase) for the code, commits and technical text
- Never "VanillaPDF"

## Repository Workflow

- Every change goes through a branch and a pull request to `main`. Never commit to `main` directly.
- Name branches `fix/<topic>` or `feature/<topic>`, one topic each. `release/*` is reserved for release
  maintainers: do not create or push to it.
- Commits are signed off (`git commit -s`), as `CONTRIBUTING.md` asks for.
- Push as a separate step, never chained to the commit. It starts CI.
- User-visible changes update the pages in `docs/commands/` in the same pull request.
- The release notes are generated from the titles of the pull requests, so write titles that users understand.
  `CHANGELOG.md` only points to them.
- Give new issues a label (`bug`, `enhancement`, `documentation`, ...). Use `needs-native-api` for what has
  to change in the library first.
- Pull requests follow `.github/pull_request_template.md`. Leave out the parts that do not apply.
- After `gh pr create` or `gh pr edit`, check the text with `gh pr view <number> --json body`.
- The repository is public. Keep local paths, private documents and personal data out of commits, issues,
  pull requests and fixtures.

## Working Files

- Temporary files belong in the scratchpad of the session, outside of the repository.
- Plans and patches worth keeping go to `.notes/`, which is listed in the local `info/exclude`. Do not put
  them in `.claude/`, where only the shared rules are.
