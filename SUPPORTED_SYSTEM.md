
## Supported OS Table

This table is for **Notepad++ Qt**, the cross-platform port in this repository (Windows, Linux and macOS). For the original Win32 Notepad++, see the [upstream table](https://github.com/notepad-plus-plus/notepad-plus-plus/blob/master/SUPPORTED_SYSTEM.md).

* The column **OS** is the OS version or distribution.
* The column **architecture** is the CPU architecture of the package.
* The column **package** is the file to run under the OS. Released packages are on the [releases page](https://github.com/asprenas/notepad-plus-plus/releases).
* The column **supported** is the status of the support. A bug which is present only under an OS that is not supported won't be treated.

|           OS                              | architecture                    | package                | supported                 |
|-------------------------------------------|---------------------------------|------------------------|---------------------------|
| **Windows 11**                            | x64                             | portable zip           | Yes                       |
| **Windows 10** (1809 or later)            | x64                             | portable zip           | Yes                       |
| **Windows 10** (before 1809)              | -                               | -                      | No                        |
| **Windows 8.1 and older**                 | -                               | -                      | No                        |
| **Linux** (glibc 2.35 or later)           | x86_64                          | AppImage, tar.gz       | Yes                       |
| **Linux** (glibc before 2.35)             | -                               | -                      | No                        |
| **macOS 14.4 or later**                   | Apple Silicon, Intel \*         | Universal dmg          | Yes (0.3.0 or later) \*\* |
| **macOS before 14.4**                     | -                               | -                      | No                        |

\* Intel is checked only with Rosetta 2 on Apple Silicon, not on an Intel Mac.

\*\* The app is not notarized, so macOS blocks the first start of a downloaded copy. Run `xattr -dr com.apple.quarantine "/Applications/Notepad++ Qt.app"`, or try to open it once and then click System Settings > Privacy & Security > Open Anyway. Right click > Open works only on macOS 14.

There are no packages for 32-bit systems, Windows on ARM or Linux on ARM.

### Linux distributions

glibc 2.35 or later means Ubuntu 22.04, Debian 12, Fedora 36 or later. The AppImage is tested on Ubuntu 22.04, Ubuntu 24.04, Debian 12 and Fedora 41. X11 and Wayland can both be used.

### Where the minimum versions come from

* **Windows and macOS**: the packages contain Qt 6.12, which needs Windows 10 1809 or macOS 14.4. Qt 6.12 is the [last Qt version to support Windows 10](https://doc.qt.io/qt-6/windows.html).
* **Linux**: the packages are built on Ubuntu 22.04 (glibc 2.35).

See [build environments](docs/build/build-environments.md) (Korean) for the compilers, Qt versions and package files of each OS.
