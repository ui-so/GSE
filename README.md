# GSE — 잿빛 여울

중세 다크 판타지의 쿼터뷰 2.5D 오픈 월드 RPG를 위한 C++ / OpenGL 프로토타입입니다. 떠돌이 용병 휘와 동료 여우 화의 여정을 통해 생명의 신비와 죽음의 의미를 다룹니다. 현재 개발 중이며 그래픽과 콘텐츠에는 추가 개선이 필요합니다.

## 실제 작업 파일

**추가한 게임 코드는 `Tutorial/`, 원본은 `SimpleGame/`입니다.** 원본 샘플은 기준 커밋 대비 변경 없이 보존되어 있습니다.

| 확인할 대상 | 위치 |
| --- | --- |
| 게임 진입점·기능별 코드 | [Tutorial.cpp](Tutorial/Tutorial.cpp), [Tutorial/](Tutorial/) |
| 최신 플레이어·배경 아트 | [플레이어 ArtV14](Tutorial/Assets/ArtV14/) · [배경 ArtV13](Tutorial/Assets/ArtV13/) · NPC/공격은 ArtV11, 화/몬스터는 ArtV10, 수첩은 ArtV12 |
| 별도 모니터 구현 | [Monitor/](Monitor/) |
| 원본·추가 파일·외부 라이브러리 구분과 파일별 역할 | **[작업 파일 안내](WORK_MAP.md)** |

## 제출 정보

| 항목 | 값 |
| --- | --- |
| 저장소 | [ui-so/GSE](https://github.com/ui-so/GSE) |
| HTTPS 클론 주소 | `https://github.com/ui-so/GSE.git` |
| 평가할 현재 브랜치 | `master` |
| 실행 프로젝트 | `Tutorial.sln` |

[제출 준비·검토 안내](Docs/REVIEW_GUIDE.md)에서 교수자 초대 절차, 클론·빌드 방법과 검토 순서를 확인할 수 있습니다. 초대 발송·수락 상태는 저장소 소유자가 GitHub에서 별도로 확인해야 합니다.

## 빌드와 실행

1. Windows에서 Visual Studio 2022의 **C++를 사용한 데스크톱 개발**, MSVC x64 도구와 Windows SDK를 준비합니다.
2. 저장소 루트에서 `Tutorial/build.cmd`를 실행합니다.
3. 생성된 `Tutorial/build/AshenShore.exe`를 실행합니다.

또는 `Tutorial.sln`을 Visual Studio에서 열어 Release / x64로 빌드합니다. GLFW 소스와 필요한 게임 아트는 저장소에 포함되어 있습니다. GLFW는 정적으로 링크하며 일반 빌드 중 별도 다운로드가 필요하지 않습니다. 실행 파일·중간 빌드 결과·로컬 프로파일 로그는 Git에 포함하지 않습니다.

`SimpleGame.sln`과 `SimpleGame/Renderer`는 원본 학습 샘플로 보존되어 있습니다. 현재 게임은 같은 저장소의 별도 `Tutorial` 실행 타깃이며 기존 Renderer 클래스를 직접 확장한 구현은 아닙니다.

## 현재 구현

- 다섯 마을, 마을당 주민13명(총65명), 마을 사이 몬스터100마리와 야생 동물15마리.
- 51단계 스토리, 실제 전투·호위·풍경 기록, 경험치와 능력치 성장.
- WASD 이동, E 대화/상호작용, SPACE 대화 넘기기/검 공격, F 동료 지원, P 기록, J 수첩. F1은 별도 첫 사냥터 전환입니다.
- Actor / SceneGraph, GLFW / OpenGL, 스프라이트 애니메이션, 정적 캐시·컬링·배칭, 수면·불꽃 셰이더와 후처리.
- 실제 NPC 이동으로 전달되는 소문, 지역 분위기 통계, 로컬 HTML/JSON 모니터와 성능 프로파일링.

스토리 v3를 유지하며 최신 플레이어 전신 보행/달리기는 v14, 배경은 v13, NPC 가시성·UI·수첩은 v12, 마을 배치·확장 퀘스트는 v8 기준입니다. 과거 문서의 주민 수·단계 수는 해당 버전의 기록입니다.

## 검토할 문서

- [게임 개발 기본 지침](GAME_GUIDELINES.md)
- [최신 전신 보행·실제 화면·검증](Docs/FULLBODY_SPRITES_V14.md)
- [전진하는 마을 배치·51단계 퀘스트](Docs/FORWARD_JOURNEY_V8.md)
- [스토리 기준 원문](Docs/openworld_rpg_story_v3.md)
- [첫 사냥터의 전투·성장 기능](FIRST_LEVEL.md)
- [GLFW 빌드 환경](Docs/GLFW_MIGRATION.md)
- [프로파일링 방법](Tutorial/PROFILING.md)
- [로컬 모니터 실행 안내](Monitor/README.md)

## 폴더 구조

| 위치 | 내용 |
| --- | --- |
| `Tutorial/` | 현재 게임 소스·프로젝트·아트·검증 도구 |
| `ThirdParty/` | 저장소에 포함한 외부 라이브러리 |
| `Docs/` | 스토리·설계·레퍼런스·검증 기록 |
| `Monitor/` | 로컬 HTML/JSON 모니터 |
| `SimpleGame/` | 원본 학습 샘플 |

## 확인 방법과 남은 작업

빌드한 실행 파일의 `--self-test`로 게임 규칙 검사를 실행하고, `--benchmark --tutorial --quiet-profile --validate-render`로 시작 구간의 렌더링을 측정할 수 있습니다. 기존 검증 결과와 측정 조건은 각 작업 문서에 기록되어 있습니다.

게임은 완성 제품이 아닌 개발 중인 프로토타입입니다. 그래픽·연출·콘텐츠를 계속 조정할 예정이며 진행 저장과 청크 스트리밍은 아직 구현하지 않았습니다.
