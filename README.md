What is Notepad++ ?
===================

[![GitHub release](https://img.shields.io/github/v/release/asprenas/notepad-plus-plus?include_prereleases)](../../releases)&nbsp;&nbsp;&nbsp;&nbsp;[![Release build](https://img.shields.io/github/actions/workflow/status/asprenas/notepad-plus-plus/release.yml?label=release%20build)](../../actions/workflows/release.yml)

Notepad++ is a free (free as in both "free speech" and "free beer") source code
editor and Notepad replacement that supports several programming languages and
natural languages. Its use is governed by [GPL License](LICENSE).

This repository contains **Notepad++ Qt**, a cross-platform port of Notepad++ for
Windows, Linux and macOS. The port is in beta.

See the [Notepad++ official site](https://notepad-plus-plus.org/) for more information about the original Notepad++.


Verify downloads
----------------

Notepad++ Qt packages are not signed with GPG, and the Windows packages are not code-signed, so Windows SmartScreen may warn.
Check the downloaded files against `SHA256SUMS.txt` on the [releases page](../../releases):

- **Linux:** `sha256sum --ignore-missing -c SHA256SUMS.txt`
- **Windows (PowerShell):** `Get-FileHash <file>`, then compare the result with the line in `SHA256SUMS.txt`

The GPG key in `nppGpgPub.asc` belongs to the original Notepad++ and cannot be used to verify Notepad++ Qt packages.


Supported OS
------------

- **Windows:** Windows 10 (1809 or later) and Windows 11, x64
- **Linux:** x86_64 with glibc 2.35 or later
- **macOS:** 14.4 or later (not released yet, can be built from source)

See the [Supported systems information](SUPPORTED_SYSTEM.md) for the packages and the tested systems.




Build Notepad++
---------------

Please follow the [Qt port build guide](docs/build/build.md) (Korean) to build Notepad++ Qt from source. The [original build guide](BUILD.md) is for the Win32 version in `PowerEditor/`, which is not part of the Qt build.


Contribution
------------

Contributions are welcome. Be mindful of our [Contribution Rules](CONTRIBUTING.md) to increase the likelihood of your contribution getting accepted.
