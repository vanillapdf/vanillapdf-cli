---
paths:
  - ".github/**"
  - "homebrew/**"
  - "snap/**"
  - "pyproject.toml"
  - "scripts/**"
  - "cmake/**"
  - "CMakeLists.txt"
---

# CI and Releases

## Workflows

| File | Purpose |
|---|---|
| `sanity-check.yml` | Build and test every pull request that changes code: Ubuntu and static Windows |
| `nightly-check.yml` | All platforms, every Monday despite its name |
| `compat-vanillapdf-main.yml` | Against the `main` branch of the library, weekly |
| `codeql.yml` | Security analysis |
| `release.yml` | Builds, tests and publishes a release |
| `update-vcpkg.yml` | Opens a pull request for a new vcpkg version, weekly |
| `validate-workflows.yml` | YAML syntax of the workflows |

- `sanity-check.yml` only runs when code, tests or build files change, and `codeql.yml` skips changes that are only
  in Markdown files and `docs/`. If CodeQL becomes a required check, it has to report a result for those as well.
- Start `nightly-check.yml` by hand for a change that depends on the platform or compiler.

## Workflow Rules

- Start with `permissions: {}` or read access, and give a job only what it needs.
- Never hide a failure with `|| true`. If a step may fail, use `continue-on-error: true` or check the exit code.
- Put more than a few lines of logic into a script in `scripts/`, in Python if it is not trivial.
- Commits by a workflow are made by `vanillapdf-bot`.

## Releases

- `release.yml` is started by hand with a new tag, and is a dry run by default. Pull requests that change the
  release files also run it, without publishing.
- **Archives** are built for the same platforms as the NuGet packages of the library. Linux uses the Rocky 9
  images, which makes glibc 2.34 the oldest that works. An archive has only the CLI in it:
  `scripts/verify_package.sh` fails on anything else.
- **Python wheels** have only the program in them and are built with cibuildwheel (`pyproject.toml`).
- **Snap** packages contain the tested Linux binary (`snap/snapcraft.yaml`). They are attached to the release and
  not uploaded to the Snap Store yet.
- **deb and rpm** packages come from CPack and use the libraries of the system.
- **Homebrew:** `homebrew/vanillapdf-cli.rb.in` is a template that is filled in for a release. The formula uses
  the libraries of Homebrew.
- Add the license of a new dependency to `NOTICE.md`.
