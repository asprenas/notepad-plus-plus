# macOS 지원 세부 계획

- 상위 문서: [개발 계획서](qt-cross-platform-port-plan.md) 6.4절
- 상태: **완료 (0.3.0부터 릴리스)** — 코드·빌드·패키징과 M2 실기기 수동 확인까지 완료(2026-12-02, 3.1절).
- 남은 것: `ci/add-macos-dmg.sh`의 draft 업로드 확인(0.3.0 릴리스 때. 빌드·시험은 2026-12-23 M2에서 `--no-upload`로 통과: 커밋 `0c79d9b5a`, 테스트 19/19, 패키지 시험 네이티브·Rosetta), GitHub Actions `macOS` workflow 첫 성공(보조 확인용. 2026-12-18, 2026-12-22 실행은 runner를 배정받지 못해 실패), 외부 배포용 서명·공증(4절)
- 테스트 장비: **M2 MacBook (Apple Silicon, arm64)** — 빌드·테스트·수동 확인·패키징을 모두 이 장비에서 수행한다.
- x86_64(Intel Mac): 실기기 없음. Universal 2 바이너리를 Rosetta 2로 실행해 기본 동작만 확인한다.

---

## 1. 목표

Windows·Linux와 같은 코드베이스로 macOS 빌드·실행·배포를 지원한다. 착수 시점에 코어(`npp-core`)와 UI는 이미 Qt/표준 C++ 기반이고 macOS 분기 다수가 구현돼 있어, 작업 범위는 **M2 실기기 검증**과 빠진 플랫폼 통합(`QFileOpenEvent`, Info.plist 파일 연결 항목, `local-ci.sh` macOS 네이티브 빌드, dmg/서명)이다.

## 2. 착수 전에 구현돼 있던 것 (검증 대상)

| 항목 | 위치 | 확인 작업 |
|---|---|---|
| `macos-release` 프리셋 (`arm64;x86_64`) | `CMakePresets.json` | M1-01 |
| 설정 경로 `~/Library/Application Support/Notepad++Qt` | `app/core/config/AppPaths.cpp` | M1-03 |
| 코드페이지 변환 (iconv) | `app/core/platform/posix/CodepagePosix.cpp` | M1-02 |
| 정규식 UTF-8 로케일 초기화 | `npp::core::initRegexLocale()` | M1-02 |
| `.app` 번들 (`MACOSX_BUNDLE`, 번들 ID `io.github.asprenas.notepadpp-qt`, 이름, 버전) — 착수 시점에는 CMake 기본 Info.plist, 현재는 `Info.plist.in` | `app/ui/CMakeLists.txt` | M4-01 |
| 번들 데이터 경로 (`Contents/Resources/data`) | `app/ui/CMakeLists.txt`, `app/ui/MainWindow.cpp` | M4-01 |
| About/Preferences/Quit 메뉴 역할 | `app/ui/menu/ActionRegistry.cpp` | M2-01 |
| 시스템 외관(다크 모드) 추종 | `app/ui/Theme.cpp` (`colorSchemeChanged`) | M3-04 |
| 크래시 핸들러 (시그널) | `app/ui/CrashHandler.cpp` | M3-05 |
| 셸 연동 (Finder 표시 등) | `app/ui/PlatformShell.h` | M3-06 |
| 관리자 권한 저장 | `app/ui/ElevatedSave.cpp` (`osascript`) | M3-07 |
| `.dylib` 플러그인 탐색·로드 (`Contents/PlugIns`, `<설정 디렉터리>/plugins`) | `app/ui/plugins/PluginHost.cpp` | M5-01 |
| `ci/local-ci.sh` Darwin 호스트 감지 (착수 시점에는 감지만 하고 macOS 네이티브 빌드 단계는 없었음) | `ci/local-ci.sh` | M1-02 |

## 3. 작업 목록

### 3.1 진행 현황 (2026-12-01, M2 MacBook · macOS 27 · Qt 6.12.1)

수동 확인 절차는 [phase-macos-checklist.md](phase-macos-checklist.md).

| ID | 상태 | 결과 |
|---|---|---|
| M0-01~03 | 완료 | 도구·Universal Qt kit 설치, 빌드 절차는 `docs/build/build.md` macOS 절 |
| M1-01, M1-01b | 완료 | `macos-release`(Universal, 최소 14.4)·`macos-arm64-debug` 프리셋. Apple libc++ 부동소수 `from_chars`(macOS 26부터) 대신 `strtod` 계열 사용 |
| M1-02 | 완료 | `ci/local-ci.sh --macos`(macOS 호스트 기본값): Universal 빌드, `lipo` 확인, ctest 19개, 스모크 스크린샷 통과 |
| M1-03 | 완료 | 테스트는 임시 사용자 디렉터리 사용 (`NPP_QT_USER_DIR`, `-settingsDir`) |
| M2-01 | 완료 (수동 확인 2026-12-01) | About/Preferences/Quit 메뉴 역할 + Cmd+, / Cmd+Q. 세션 스냅샷이 켜져 있으면 저장 확인 없이 종료하고 다음 실행 때 복원(원본 동작) |
| M2-02 | 완료 (수동 확인 2026-12-01) | `app/ui/menu/PlatformShortcuts.h` 대체표 (아래 4절). 문서 전환 Control+Tab / Control+Shift+Tab (#9) |
| M2-03 | 완료 (수동 확인 2026-12-01) | 열기·저장·다른 이름 저장, 한글·공백 경로, 세션(탭·커서) 복원 |
| M2-04 | 완료 (수동 확인 2026-12-01) | 마지막 창 닫으면 종료. Cmd+W 탭 닫기: 시작 직후 메뉴 상태가 갱신되지 않던 문제 수정 (#11). Window > Minimize(Cmd+M) 추가 (#11). 메뉴를 다시 만든 뒤(UI 언어 변경 등) 최소화·문서 목록이 예전 메뉴로 들어가 사라지던 문제 수정 (#17) |
| M3-01 | 완료 (수동 확인 2026-12-01) | `FileOpenHandler` (`QFileOpenEvent`, 창 생성 전 이벤트는 대기열). Finder 다음으로 열기, Dock 드롭, `open -a`, 최소화 상태 복원 |
| M3-02 | 완료 (수동 확인 2026-12-02) | 조합 표시·Enter·Cmd+S·찾기 입력란 정상. 조합 중 방향키에서 글자가 사라지고 제어 문자가 들어가던 문제 수정 (#12). 한자 변환(Option+Return): `ScintillaEditBase`가 `ImTextBeforeCursor`·`ImTextAfterCursor`에 응답하지 않아 편집기에서 후보창 없이 확정되던 문제 수정 (4절 IME) |
| M3-03 | 완료 (수동 확인 2026-12-01) | 도킹·플로팅·모니터 이동 정상. Fluent 툴바 아이콘·고정 탭 아이콘 HiDPI 대응 (#13). 기본(standard) 아이콘 세트는 16px BMP뿐이라 HiDPI에서 흐림(원본과 같음) |
| M3-04 | 완료 (수동 확인 2026-12-02) | 시스템 따르기 즉시 반영. 시스템 다크 + 앱 라이트 모드에서 창이 어둡던 문제 수정 (#13). 다크 모드에서 메뉴·대화상자·상태 표시줄 대비 정상 |
| M3-05 | 완료 (수동 확인 2026-12-02) | `--crash-test` 시 `crash/`에 리포트(스택 포함) 생성. 재실행 시 복구 안내, 저장 안 한 텍스트 복원 |
| M3-06 | 완료 (수동 확인 2026-12-02) | Finder에서 보기(파일 선택), 기본 앱으로 열기, 터미널에서 열기(한글·공백 경로), `pwsh` 없으면 PowerShell 숨김. Finder·터미널 항목 번역 (#16) |
| M3-07 | 완료 (수동 확인 2026-12-02) | `osascript` 관리자 암호 창으로 저장. 취소 시 메시지 없이 편집 내용 유지(Windows UAC 취소와 같음), 실패 시 경고 |
| M4-01 | 완료 | `app/ui/resources/macos/Info.plist.in`, `iconutil`로 만든 `.icns` |
| M4-02 | 완료 | `ci/package-macos.sh` → `dist/notepadpp-qt-<version>-macos-universal.dmg`. `ci/add-macos-dmg.sh`(Actions draft) 또는 `ci/release.sh --macos-dmg FILE`(로컬)로 릴리스에 추가 |
| M4-03 | 완료 | ad-hoc 서명, `codesign --verify --deep --strict` 통과 |
| M4-04 | 완료 (수동 확인 2026-12-02) | `ci/test-package-macos.sh`: dmg 마운트·복사, 서명·Universal·Info.plist·번들 외부 참조 검사, 스모크. 새 표준 계정: `~/Applications` 설치(`/Applications`는 관리자 인증 필요), Qt 없이 실행, 설정 생성, 다음으로 열기·기본 앱 지정, 아이콘 |
| M4-05 | 완료 (수동 확인 2026-12-02) | Rosetta(`arch -x86_64`) 스모크(파일 열기·스크린샷) 통과. /Applications 설치본을 `arch -x86_64`로 실행: 종류 Intel, 열기·편집·저장, Universal 플러그인(textcase) 로드 |
| M5-01 | 완료 (수동 확인 2026-12-02) | 플러그인을 `.dylib`로 빌드, `ui.plugins` 테스트 통과. 사용자 폴더·`Contents/PlugIns` 양쪽 로드, Rosetta에서 Universal 플러그인 로드 |
| M5-02 | 완료 (수동 확인 2026-12-02) | ad-hoc 서명 앱이 사용자 폴더의 별도 빌드 플러그인 로드. 번들 안에 넣으면 `codesign --verify` 실패(봉인 깨짐)하지만 이 Mac에서는 quarantine을 붙여도 경고 없이 실행(App Translocation). 공증 배포 시 실패하므로 사용자 폴더 권장 (4절) |

#### 알려진 문제

- ~~**M3-02 한자 변환**~~ 해결 (2026-12-02): Qt cocoa의 `attributedSubstringForProposedRange`는 `ImTextBeforeCursor` + 조합 문자열 + `ImTextAfterCursor`로 문서를 돌려준다. `ScintillaEditBase`가 두 조회에 응답하지 않아 입력기가 확정한 음절을 읽지 못하고 변환 없이 확정했다(QLineEdit은 응답). 두 조회를 문단 텍스트(조합 제외)로 구현했다. 그전에 고친 `ImSurroundingText`·`ImCurrentSelection`은 이 경로에서 쓰이지 않는다.

#### 차후 작업

- ~~**번역 일괄 정리**~~ 완료 (#16, 2026-12-02): 원인은 macOS 문구가 아니라 포트가 추가한 `tr()` 문구 전체(약 364개)에 번역 파일이 없던 것. Qt Linguist(`app/ui/translations/notepadpp-qt_<code>.ts`, 바이너리에 내장)를 도입하고 한국어를 전부 번역했다. 찾기 상태 메시지는 원본 nativeLang `find-status-*` 문구로 바꿔 모든 원본 언어에서 번역된다. 다른 언어는 `.ts`만 추가하면 된다 (4절).
- ~~**PowerShell (pwsh)**~~ 완료 (2026-12-02): 창 없이 백그라운드로 실행되던 `pwsh`를 터미널 안에서 실행한다. macOS는 `cd` 후 `exec pwsh`하는 임시 `.command` 스크립트(실행 시 스스로 삭제)를 Terminal로 열고(osascript 자동화 권한 불필요), Linux는 터미널별 실행 인자(`--`, `-x`, `-e`)를 쓴다. Finder에서 실행한 앱의 짧은 PATH 때문에 Homebrew 등에 설치된 `pwsh`를 못 찾아 메뉴가 숨겨지던 문제도 수정 (`powerShellPath()`, `app/ui/PlatformShell.h`).

아래 M0~M5 표는 착수 시점의 계획이다. 결과는 위 진행 현황을 본다.

### M0. M2 개발 환경

| ID | 작업 | 완료 조건 |
|---|---|---|
| M0-01 | Xcode Command Line Tools, Homebrew, CMake, Ninja 설치 | `cmake --version`, `ninja --version` |
| M0-02 | Qt 6 macOS kit 설치 (Qt Online Installer, **Universal** kit + Qt 5 Compatibility 모듈). Windows와 같은 Qt 6.12로 고정 | `qmake -query QT_VERSION`이 6.12.x, `lipo -info QtCore`가 `x86_64 arm64` |
| M0-03 | 저장소 클론, `CMAKE_PREFIX_PATH` 설정 방법을 `docs/build/`에 기록 | 문서에 절차 추가 |

Homebrew Qt는 arm64 전용이라 Universal 빌드에 쓸 수 없다. arm64 단독 빌드(M1-01b)에는 사용 가능.

### M1. 빌드와 코어 테스트

| ID | 작업 | 완료 조건 |
|---|---|---|
| M1-01 | `macos-release` 프리셋으로 Universal 2 빌드. `CMAKE_OSX_DEPLOYMENT_TARGET` 추가 (14.4: Qt 6.12.1 macOS kit의 `minos`에 맞춤) | `lipo -info notepadpp-qt`가 `x86_64 arm64` |
| M1-01b | 빠른 반복용 `macos-arm64-debug` 프리셋 추가 (`arm64` 단독, Debug) | 일상 개발은 이 프리셋 사용 |
| M1-02 | `bash ci/local-ci.sh`에 macOS 네이티브 타깃 추가(`--macos`, Darwin 호스트 기본값, `NPP_QT_MAC_DIR` 환경 변수): 빌드 → 코어 단위 테스트 → 스모크 스크린샷. iconv 인코딩 테스트(CP949, Shift_JIS, CP1252) 통과. 실패 시 `CodepagePosix.cpp` 후보 이름 보강 | M2에서 통과 |
| M1-03 | 설정 경로 생성·읽기·쓰기 확인. 테스트 실행은 항상 `-settingsDir=<기존 디렉터리>` 사용 | 실제 사용자 설정 미변경 |

### M2. 기본 편집 동작 (MVP)

| ID | 작업 | 완료 조건 |
|---|---|---|
| M2-01 | 전역 메뉴바·앱 메뉴: About/Preferences(Cmd+,)/Quit(Cmd+Q)가 앱 메뉴에 위치 | 수동 확인 |
| M2-02 | 단축키 충돌 목록 작성: 원본 단축키 중 시스템 예약(Cmd+H, Cmd+M, Cmd+Q, Cmd+Space, Cmd+Tab, Ctrl+화살표 Mission Control)과 겹치는 것 → 대체 키 결정. 실제 Control이 필요한 조합은 `Qt::MetaModifier` | 표 작성, 기본 단축키 반영 |
| M2-03 | 열기/편집/저장/다른 이름 저장/세션 복원 | 수동 + UI 테스트 통과 |
| M2-04 | 앱 수명주기: 마지막 창 닫으면 종료(Notepad++ 동작). Cmd+W는 탭 닫기 | 수동 확인 |

### M3. 플랫폼 통합

| ID | 작업 | 완료 조건 |
|---|---|---|
| M3-01 | **`QFileOpenEvent` 구현** (착수 시점 미구현). Finder 더블클릭·Dock 드롭·`open -a`로 전달된 파일 열기. 실행 중이면 기존 인스턴스에서 열기 (단일 인스턴스 IPC와 연결) | 앱 실행 중·미실행 양쪽에서 동작 |
| M3-02 | 한국어 2벌식 IME: 조합 중 글자 표시, 후보창·커서 위치, 조합 중 Enter/방향키 | 수동 확인 |
| M3-03 | HiDPI(Retina) 렌더링·외부 모니터 이동 시 배율 변경, ADS 도킹·플로팅 창·드래그 | 수동 확인 |
| M3-04 | 시스템 외관 전환 시 테마 즉시 반영 | 수동 확인 |
| M3-05 | 크래시 리포트 생성 (강제 크래시 옵션으로) | 리포트 파일 생성 |
| M3-06 | "Finder에서 보기"·기본 앱으로 열기 | 수동 확인 |
| M3-07 | 보호된 경로 저장 방식 결정 (`osascript` 관리자 권한 요청 등) 및 확인 | 동작 또는 명확한 오류 메시지 |

### M4. 패키징·서명

| ID | 작업 | 완료 조건 |
|---|---|---|
| M4-01 | 번들은 이미 생성됨. 커스텀 `Info.plist.in` 템플릿(`MACOSX_BUNDLE_INFO_PLIST`)을 추가해 `CFBundleDocumentTypes`(파일 연결), `CFBundleVersion`, `NSHighResolutionCapable`, `LSMinimumSystemVersion`, 아이콘(`.icns`) 지정 | `plutil -lint` 통과 |
| M4-02 | `macdeployqt`로 Qt 프레임워크 포함, `.dmg` 생성. `ci/release.sh`에 macOS 산출물 추가 | dmg 생성 |
| M4-03 | ad-hoc 서명(`codesign -s - --deep`). Apple Silicon은 서명 없는 arm64 바이너리를 실행하지 않으므로 필수 | `codesign -v` 통과 |
| M4-04 | 깨끗한 환경 설치 테스트: M2에 새 macOS 사용자 계정을 만들어 dmg 설치·실행·파일 연결 확인 | 수동 확인 |
| M4-05 | Rosetta 확인: `arch -x86_64 ./notepadpp-qt`로 실행, 열기/저장/플러그인 로드 | 기본 동작 확인 |

ad-hoc 서명 dmg를 다른 Mac에 내려받으면 quarantine 때문에 Gatekeeper가 차단한다. 배포 안내에 `xattr -dr com.apple.quarantine "/Applications/Notepad++ Qt.app"` 또는 한 번 실행해 차단된 뒤 시스템 설정 → 개인정보 보호 및 보안 → "그래도 열기"를 적는다. "우클릭 → 열기"는 macOS 14에서만 되고 macOS 15부터는 막혔다.

설치 위치: `/Applications`는 admin 그룹만 쓸 수 있어 표준 계정이 드래그하면 관리자 인증을 요구한다. 관리자 권한이 없으면 `~/Applications`에 설치한다(앱은 위치와 무관하게 동작, 설정은 `~/Library/Application Support/Notepad++Qt/`). 배포 안내에 함께 적는다.

### M5. 플러그인

| ID | 작업 | 완료 조건 |
|---|---|---|
| M5-01 | 샘플 플러그인을 Universal `.dylib`로 빌드, `<번들>/Contents/PlugIns/`와 `~/Library/Application Support/Notepad++Qt/plugins/` 양쪽에서 로드 | `ui.plugins` 테스트 통과 |
| M5-02 | 서명 방식과 플러그인 로드 호환성 확인 (6절 리스크 참고) | ad-hoc 서명 앱이 별도 빌드 플러그인 로드 |

## 4. macOS 설계 메모

- **단축키**: Qt가 `Ctrl`을 `Cmd`로 매핑. 표시도 ⌘ 기호로 바뀌므로 문서·단축키 대화상자 표기 확인. 시스템 예약과 겹치는 기본값은 `menu/PlatformShortcuts.h`에서 바꾼다: Replace Cmd+Shift+H, Mark Cmd+Shift+M, 블록 주석 Cmd+Option+/ (Cmd+/는 Scintilla `SCI_WORDPARTLEFT`), 스트림 주석 Cmd+Option+Shift+/, 자동 완성 Option+Esc, 경로 완성 Option+Shift+Esc, 문서 전환 Control+Tab, 종료 Cmd+Q, 환경설정 Cmd+,. 최소화 Cmd+M은 macOS가 메뉴 항목으로만 처리하므로 Window > Minimize 항목을 둔다.
- **메뉴 상태**: macOS 단축키(key equivalent)는 메뉴를 열지 않고 항목의 활성 상태를 확인한다. 상태 갱신을 `aboutToShow`에만 두지 말고 현재 문서 변경·창 활성화 때도 갱신한다.
- **IME**: macOS 한국어 입력기는 조합 중 방향키를 조합 글자 없이 제어 문자(0x1C~0x1F)로만 확정한다. `ScintillaEditBase`에서 마지막 조합을 유지하고 커서를 옮긴다("Notepad++ Qt port" 주석, CRLF 유지). 한자 변환은 입력기가 확정한 음절을 `ImTextBeforeCursor`로 다시 읽고 교체 범위(`setCommitString(text, -1, 1)`)로 바꾼다. Qt cocoa가 쓰는 조회: `ImAbsolutePosition`·`ImCursorPosition`·`ImAnchorPosition`·`ImTextBeforeCursor`·`ImTextAfterCursor`(조합 문자열은 Qt가 끼워 넣으므로 응답에서 뺀다).
- **번역**: 원본 문구는 `nativeLang/*.xml`, 포트가 추가한 `tr()` 문구는 `notepadpp-qt_<code>.ts`(`qt_add_translations`, `:/i18n`)에서 온다. 원본에 같은 뜻의 문구가 있으면 `miscString` 등으로 nativeLang을 쓰고, 없을 때만 `tr()`를 쓴다. 문구를 바꾸면 `cmake --build <dir> --target update_translations`로 `.ts`를 갱신하고 번역을 채운다. 복수형을 코드에서 이어 붙이지 않는다(단수·복수 문장을 따로 둔다).
- **외관**: 네이티브 위젯은 Qt 색 구성을 따른다. 앱 모드에 맞춰 `QStyleHints::setColorScheme`으로 고정하고, 시스템 따르기일 때만 해제한다.
- **파일 열기**: Finder/Dock에서 여는 파일은 명령줄 인자가 아니라 `QFileOpenEvent`로 온다. `QApplication` 이벤트 필터에서 처리.
- **플러그인 경로**: `.dylib`, `<번들>/Contents/PlugIns/`, `~/Library/Application Support/Notepad++Qt/plugins/`. 서드파티 플러그인은 사용자 폴더에 둔다: 번들 안에 넣으면 앱 서명 봉인이 깨지고(`a sealed resource is missing or invalid`), `/Applications`는 표준 계정이 쓸 수 없다. 번들 폴더는 앱과 함께 서명해 배포하는 플러그인용.
- **외부 배포(향후)**: Apple Developer 계정 서명 + 공증. 공증은 hardened runtime이 필수이며, 이때 서드파티 플러그인 로드를 위해 `com.apple.security.cs.disable-library-validation` entitlement가 필요하다.

## 5. 완료 기준

- [x] M2에서 `bash ci/local-ci.sh` 통과 (빌드 + 코어 테스트 + UI 테스트 + 스모크 스크린샷)
- [x] M0~M5 작업 전부 완료
- [x] 새 사용자 계정에서 `.dmg` 설치 후 실행·Finder 파일 연결로 열기 확인
- [x] Rosetta(x86_64)로 실행·열기·저장 확인

## 6. 리스크

| 리스크 | 대응 |
|---|---|
| Intel 실기기 없음 | Rosetta로 기본 동작만 확인. Intel 전용 문제는 사용자 보고로 대응 |
| ADS 플로팅 창 동작 차이 | 해소: 0.2.1부터 모든 플랫폼의 기본 도킹 백엔드가 `QT` |
| libiconv 이름 차이 (CP949 등) | `CodepagePosix.cpp` 후보 이름 보강, 인코딩 테스트로 확인 |
| 서명된 앱이 서명 다른 플러그인을 거부 | ad-hoc 단계는 M5-02로 확인. 공증 단계에서 `disable-library-validation` entitlement 추가 |
| Universal Qt kit 미설치·Homebrew Qt 혼용 | M0-02에서 `lipo -info`로 확인, `CMAKE_PREFIX_PATH`를 Universal kit로 고정 |
| 서명·공증 비용 | 개인 사용 단계는 ad-hoc 서명 |
