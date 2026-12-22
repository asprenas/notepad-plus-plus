# AGENTS.md

## Before making changes

- Read [Contribution Rules](CONTRIBUTING.md) and follow its requirements.
- Check the relevant documentation and existing code patterns before editing.
- Keep changes focused and small, avoid unrelated refactoring or formatting.
- Do not choose a problem at random to fix.
- Make sure the contributor understands the problem, and reads the related pull requests and all their comments.

## Project constraints

- Do not modify `scintilla/` or `lexilla/`. If the port cannot build or work without a change, ask the maintainer first, mark the change with a `[npp-qt]` comment and record it in [third-party patches](docs/reference/third-party-patches.md).
- Do not submit refactoring-only or typo-fix-only changes. They will be rejected.
- This is the Qt port: support Windows, Linux and macOS, and do not break one platform to fix another. See [supported systems](SUPPORTED_SYSTEM.md). Do not add other platforms.
- The port is in `app/`. `PowerEditor/` is the original Win32 code: the port reuses parts of it, but its UI is not part of the Qt build.
- `app/core/` uses QtCore only (no QtGui or QtWidgets) and UTF-8 `std::string`. Keep Windows headers and wide strings in `app/core/platform/win/`.

## Validation

- Run `bash ci/local-ci.sh` before pushing. It builds and tests the platforms available on the host, see the [build guide](docs/build/build.md).
- Say which platforms were not built or tested.
- Contributor must enable GitHub Actions on your fork. The workflows are started by hand.
- Submit a pull request only after all required build workflows pass.
- All workflow should not have any new compilers warnings.
- Code inspection, and automated code testing and validation is not enough. Run the relevant build and test it locally before opening a PR.
- Do not spam pull requests. Limit to seven concurrent open pull requests, and wait before submitting new ones.

## Pull requests instructions

- You must use [pull request template](.github/pull_request_template.md).
- Contributors must manually check the confirmation box in the PR template.
- GitHub Issues are disabled in this repository: describe the problem in the PR itself, and link related PRs with `#NN`. Do not use `fix #NNNNN` with upstream issue numbers.
- Disclose AI assistance, including the model. If possible also the prompt.
- Include AI agent as a co-author using a `Co-Authored-By` trailer.
- No redundant AI-generated PR description babble.
- Contributors must write comments and replies themselves.
- Do not "copy & paste" closed pull requests from other authors.
