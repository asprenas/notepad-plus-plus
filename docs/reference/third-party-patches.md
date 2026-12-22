# Vendored 소스 수정 기록

`scintilla/`, `lexilla/`, `boostregex/`, `PowerEditor/src/pugixml` 등 외부 소스를 Qt 포트를 위해 수정한 내역.
업스트림 버전 갱신 시 이 목록을 기준으로 재적용한다. 코드에는 `[npp-qt]` 주석으로 표시한다. macOS 작업의 일부 수정은 `Notepad++ Qt port` 또는 `Qt port` 주석으로 표시되어 있으므로 검색할 때 함께 찾는다.

| 파일 | 수정 내용 | 이유 | 날짜 |
|---|---|---|---|
| `scintilla/include/Sci_Position.h` | `#include <stdint.h>` 추가 | Notepad++가 `Sci_PositionCR`을 `long` → `intptr_t`로 바꿨으나 헤더 미포함. Windows에서는 다른 헤더 경유로 우연히 통과, Linux GCC에서 컴파일 오류 | 2026-11-02 |
| `PowerEditor/src/uchardet/nsCharSetProber.cpp` | `#include <cstdint>` 추가 | Notepad++ 수정 코드가 `uintptr_t` 사용, Linux GCC에서 헤더 누락 오류 | 2026-11-02 |
| `lexilla/lexers/LexUser.cxx` | `#include <windows.h>`를 `_WIN32`로 감싸고, 비 Windows용 `_itoa` 대체 함수 추가, `<cstring>` 명시 포함 | UDL 렉서가 Windows 헤더/MSVC CRT(`_itoa`)에 의존. `strlen`/`strcmp`는 `windows.h` 경유로 들어오던 것 | 2026-11-02 |
| `boostregex/boost/regex/config.hpp` | GCC on Windows `BOOST_REGEX_NO_W32` 조건에 `!defined(NPP_BOOST_REGEX_GCC_WIN32_LOCALE)` 추가 (MinGW 빌드에서 정의) | Boost가 GCC/Windows에서 Win32 locale traits를 끄고 "C" locale을 써서 `é` 등 비 ASCII 대소문자 무시 검색이 원본(MSVC, Win32 traits)과 달랐음. 정규식 호환 테스트로 발견 | 2026-11-03 |
| `scintilla/include/Scintilla.h` | Notepad++가 끝에 추가한 C++ 구조체(`SearchResultMarkingLine`, `SearchResultMarkings`, `<vector>`)를 `#ifdef __cplusplus`로 감쌈 | C로 작성한 플러그인(7단계 샘플 `textcase.c`)이 `Scintilla.h`를 포함할 수 있도록 | 2026-11-05 |
| `PowerEditor/src/pugixml/pugiconfig.hpp` | `PUGIXML_CHARCONV_FLOAT` 정의를 `#ifndef __APPLE__`로 감쌈 | Apple libc++의 부동소수 `from_chars`는 macOS 26부터 있음 (최소 지원 macOS 14.4) | 2026-12-01 |
| `scintilla/qt/ScintillaEditBase/ScintillaEditBase.cpp`, `.h` | 마지막 조합 문자열(`preeditText`)을 유지해, 조합 중 방향키가 제어 문자로 확정될 때 글자를 확정하고 커서를 옮김 | macOS 한국어 입력기에서 조합 중이던 글자가 사라지고 제어 문자가 들어감 (#12) | 2026-12-01 |
| `scintilla/qt/ScintillaEditBase/ScintillaEditBase.cpp` | `inputMethodQuery`가 `ImTextBeforeCursor`·`ImTextAfterCursor` 등에 응답 | macOS 한자 변환에서 입력기가 확정한 음절을 읽지 못함 (#20) | 2026-12-02 |

## 원본 번역 파일

`PowerEditor/installer/nativeLang/korean.xml`에 항목 2개(ID 6616, 6366)를 추가했다 (2026-11-10). 업스트림에 같은 항목이 생기면 중복되지 않게 정리한다.

## 서브모듈

| 경로 | 저장소 | 고정 버전 |
|---|---|---|
| `app/thirdparty/qtads` | https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System (LGPL-2.1) | `v5.1.1` |
