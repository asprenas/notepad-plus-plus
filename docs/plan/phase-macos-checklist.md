# macOS 수동 확인 체크리스트

대상 장비: M2 MacBook. 작업 목록과 진행 현황은 [phase-macos.md](phase-macos.md) 3.1절을 본다. 자동 시험(`bash ci/local-ci.sh --macos`, `ci/test-package-macos.sh`)으로 확인할 수 없는 항목만 모았다.

## 준비

- [x] 빌드: `cmake --preset macos-arm64-debug -DCMAKE_PREFIX_PATH="$HOME/Qt/6.12.1/macos" && cmake --build build/macos-arm64-debug`
- [x] 패키지: `bash ci/package-macos.sh` → `dist/notepadpp-qt-<version>-macos-universal.dmg`
- [x] 실제 설정을 건드리지 않도록 임시 설정 폴더로 실행:
  ```sh
  mkdir -p /tmp/npp-check
  open -a "$PWD/build/macos-arm64-debug/bin/notepadpp-qt.app" --args -settingsDir=/tmp/npp-check
  ```
- [x] 시스템 설정 → 키보드 → 입력 소스에 "2벌식" 추가 (M3-02)

## M2. 기본 편집 동작

### M2-01 메뉴바·앱 메뉴
- [x] 화면 상단 전역 메뉴바에 메뉴가 표시된다 (창 안 메뉴바 없음)
- [x] 앱 메뉴(Notepad++ Qt)에 About, Settings/Preferences…, Quit이 있다
- [x] 같은 항목이 원래 메뉴(?, Settings, File)에서 중복 표시되지 않는다
- [x] Cmd+, → 환경설정 대화상자가 열린다
- [x] Cmd+Q → 종료. 세션 스냅샷이 켜져 있으면(기본값) 저장 확인 없이 종료하고 다음 실행 때 복원, 꺼져 있으면 저장 확인

### M2-02 단축키 (macOS 대체표)
- [x] Cmd+Shift+H → 바꾸기 대화상자 (Cmd+H는 앱 숨기기)
- [x] Cmd+Shift+M → 표시(Mark) 탭 (Cmd+M은 최소화)
- [x] Cmd+Option+/ → 블록 주석 토글, Cmd+Option+Shift+/ → 스트림 주석
- [x] Option+Esc → 자동 완성 목록, Option+Shift+Esc → 경로 자동 완성
- [x] Control+Tab / Control+Shift+Tab → 다음/이전 문서
- [x] 메뉴와 단축키 매퍼에 ⌘ ⌥ ⇧ ⌃ 기호로 위 단축키가 표시된다
- [x] Cmd+F / Cmd+S / Cmd+Z / Cmd+C·V·X / Cmd+A 등 기본 단축키 동작

### M2-03 파일 작업
- [x] Cmd+O로 파일 열기, 편집, Cmd+S 저장 → 디스크 내용 확인
- [x] 다른 이름으로 저장 (Cmd+Option+S)
- [x] 한글 파일명, 공백이 있는 경로 열기·저장
- [x] 여러 파일 연 상태로 종료 → 다시 실행 시 세션(탭, 커서 위치) 복원

### M2-04 앱 수명주기
- [x] Cmd+W → 현재 탭만 닫힘 (시작 직후 포함)
- [x] Cmd+M → 최소화 (Window > Minimize)
- [x] 마지막 창을 닫으면 앱이 종료된다 (Dock에 남지 않음)
- [x] Dock 아이콘 클릭으로 최소화된 창 복원

## M3. 플랫폼 통합

### M3-01 Finder·Dock에서 파일 열기
- [x] 앱 미실행 상태: Finder에서 텍스트 파일 우클릭 → 다음으로 열기 → Notepad++ Qt → 파일이 열린다
- [x] 앱 실행 중: 같은 방법으로 다른 파일 → 기존 창에 새 탭으로 열리고 창이 앞으로 온다
- [x] 파일 여러 개를 Dock 아이콘에 드롭 → 모두 열린다
- [x] 터미널 `open -a "Notepad++ Qt" a.txt b.txt` → 둘 다 열린다
- [x] 최소화 상태에서 파일 열기 → 창이 복원된다

### M3-02 한국어 2벌식 IME
- [x] "한글 입력" 조합 중 글자가 커서 위치에 밑줄로 표시된다
- [ ] 한자 후보창(Option+Enter)이 커서 근처에 뜬다 — **NG**: 편집기에서 후보창 없이 확정, 찾기 입력란은 정상 ([phase-macos.md](phase-macos.md) 3.1 알려진 문제)
- [x] 조합 중 Enter → 조합 확정 후 줄바꿈 (글자 누락·중복 없음)
- [x] 조합 중 방향키 → 조합 확정 후 커서 이동 (#12에서 수정)
- [x] 조합 중 Cmd+S → 조합 중인 글자까지 저장
- [x] 찾기 대화상자 입력란에서도 한글 입력 정상

### M3-03 HiDPI·도킹
- [x] Retina 화면에서 글꼴·아이콘·탭이 선명하다 (흐릿하지 않음). Fluent 아이콘 세트 기준, 기본(standard) 세트는 16px BMP라 흐림
- [x] 외부 모니터(비 Retina)로 창 이동 → 배율이 바뀌고 글자가 깨지지 않는다
- [x] 패널(함수 목록, 문서 맵 등) 도킹·분리(플로팅)·다시 도킹
- [x] 플로팅 패널을 다른 모니터로 이동

### M3-04 다크 모드
- [x] 설정에서 "시스템 따르기" 선택 후 시스템 설정 → 외관을 라이트↔다크 전환 → 재시작 없이 즉시 반영
- [x] 다크 모드에서 메뉴, 대화상자, 상태 표시줄 대비가 충분하다

### M3-05 크래시 리포트
- [x] `build/macos-arm64-debug/bin/notepadpp-qt.app/Contents/MacOS/notepadpp-qt -settingsDir=/tmp/npp-check --crash-test` 실행 → 1초 후 종료
- [x] `/tmp/npp-check/crash/`에 리포트 파일 생성
- [x] 다시 실행하면 비정상 종료 복구 안내가 뜨고, 저장 안 한 텍스트가 복원된다 (텍스트 복원은 입력 후 `pkill -SEGV`로 확인)

### M3-06 셸 연동
- [x] 탭 우클릭 → "Finder에서 보기" → Finder에서 해당 파일이 선택된 채 열린다
- [x] "기본 앱으로 열기" → 시스템 기본 앱으로 열린다
- [x] "터미널에서 열기"(원래 cmd 항목) → 터미널이 파일 폴더에서 열린다
- [x] PowerShell 항목은 `pwsh`가 없으면 숨겨져 있다
- 참고: 한국어 UI에서 Finder·터미널 항목이 영어로 표시됨 ([phase-macos.md](phase-macos.md) 3.1 차후 작업)

### M3-07 보호된 경로 저장
- [x] 쓰기 권한 없는 파일(예: `sudo touch /usr/local/npp-test.txt`) 편집 후 저장
- [x] 관리자 암호 요청 창(osascript)이 뜨고, 암호 입력 후 저장된다
- [x] 암호 창 취소 → 메시지 없이 저장만 취소, 편집 내용·수정 표시 유지 (사용자 취소이므로 경고 없음. 암호 창 실행 실패 때만 경고)
- [x] 확인 후 테스트 파일 삭제

## M4. 설치

### M4-04 새 사용자 계정 설치
- [x] 시스템 설정 → 사용자 및 그룹에서 테스트용 표준 계정 생성, 로그인
- [x] dmg를 열고 앱을 드래그: 표준 계정은 `/Applications`에 쓰기 권한이 없어 관리자 인증을 요구하므로 `~/Applications`(없으면 만든다)에 설치. 관리자 계정은 `/Applications`
- [x] 처음 실행 시 Gatekeeper 차단 → "우클릭 → 열기" 또는 `xattr -dr com.apple.quarantine "/Applications/Notepad++ Qt.app"`로 실행된다
- [x] Qt를 설치하지 않은 계정에서도 실행된다
- [x] `~/Library/Application Support/Notepad++Qt/`에 설정이 생성된다
- [x] Finder "다음으로 열기" 목록에 Notepad++ Qt가 보이고, Finder 정보 창에서 기본 앱으로 지정 가능
- [x] Dock·Finder에 앱 아이콘 표시
- [x] 확인 후 테스트 계정 삭제

### M4-05 Rosetta (x86_64)
- [x] `arch -x86_64 "/Applications/Notepad++ Qt.app/Contents/MacOS/notepadpp-qt"` 실행
- [x] 활성 상태 보기 → 종류가 "Intel"로 표시된다
- [x] 파일 열기·편집·저장
- [x] 플러그인 메뉴에 플러그인 로드 (M5 플러그인 설치 후)

## M5. 플러그인

### M5-01 플러그인 로드
- [x] 사용자 폴더: `~/Library/Application Support/Notepad++Qt/plugins/textcase/libtextcase.dylib` 복사 (빌드 결과 `build/macos-arm64-debug/plugins/textcase/`) → 재시작 → Plugins 메뉴에 Text Case
- [x] 번들 폴더: `<앱>/Contents/PlugIns/textcase/libtextcase.dylib`에 복사 → 재시작 → 로드
- [x] Text Case → UPPERCASE 동작

### M5-02 서명과 플러그인
- [x] ad-hoc 서명된 dmg 앱(`/Applications`)에 별도 빌드 플러그인을 사용자 폴더로 넣고 로드되는지 확인 (M4-05에서 Rosetta로 확인)
- [x] 번들 안에 넣은 경우 앱 서명이 깨져(`codesign --verify` 실패: "a sealed resource is missing or invalid") 실행이 막히는지 확인. 로컬·quarantine 모두 경고 없이 실행(quarantine은 App Translocation 경로에서 실행). 사용자 폴더 사용을 권장으로 문서화

## 결과 기록

확인을 마치면 [phase-macos.md](phase-macos.md) 3.1절 상태를 갱신하고, 문제는 이슈로 남긴다.

| 날짜 | macOS 버전 | 앱 버전·커밋 | 확인자 | 비고 |
|---|---|---|---|---|
| 2026-12-01 | macOS 27 (M2 Max, DELL U3818DW 배율 HiDPI) | master `993f96724` 기준 | 사용자 + Claude | M2 전부 OK. M3-01·03 OK, M3-02 한자 변환 NG, M3-04 시스템 따르기 OK(대비 미확인). 수정 PR #9~#13. M3-04 대비·M3-05~07, M4, M5 남음 |
| 2026-12-02 | macOS 27 (M2 Max) | master `23314bd42` 기준, dmg 0.2.2 재빌드 | 사용자 + Claude | M3-04 대비, M3-05~07, M4-04(표준 계정은 `~/Applications`), M4-05, M5-01·02 OK. 미해결: M3-02 한자 변환. 차후: 번역 일괄 정리, pwsh 터미널 실행 |
