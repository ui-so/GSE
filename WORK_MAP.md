# 작업 파일 안내: 원본과 개발 작업물 구분

**현재 게임의 실제 개발 작업물은 `Tutorial/`입니다. 원본 `SimpleGame/`을 직접 수정한 구현이 아니라 같은 저장소에 별도로 추가한 실행 프로젝트입니다.** 검토는 [Tutorial.cpp](Tutorial/Tutorial.cpp)와 [Tutorial.sln](Tutorial.sln)에서 시작하세요.

## 원본과 추가 작업의 경계

| 구분 | 위치 | 판단 기준 |
| --- | --- | --- |
| 원본 학습 샘플 | `SimpleGame/`, `SimpleGame.sln` | 원본 기준 커밋 `d48cc10` 대비 변경 없음 |
| 추가한 게임 구현 | `Tutorial/`의 C++ 소스·헤더, `Tutorial.sln` | 원본에는 없던 별도 실행 타깃 |
| 추가한 모니터 | `Monitor/` | Python 수신 서버·HTML/JS 화면·검사 |
| 최신 게임 아트 | `Tutorial/Assets/ArtV16/`, `ArtV12/` | v16 카툰3D 전신 캐릭터·배경·생물, v12 수첩. 원본·프롬프트·매니페스트 보관 |
| 이전 버전 아트 | `Tutorial/Assets/Characters/` 등 | 이전 작업/기준 포즈/호환·검사용 자산. 현재 주력 아트와 구분 |
| 사용자 제공 입력·레퍼런스 | `Docs/References/`, 스토리 원문 | 구현의 기준 자료이며 자체 작성 코드가 아님 |
| 외부 라이브러리 | `ThirdParty/` | 가져와 빌드에 포함한 외부 소스이며 자체 구현 코드가 아님 |
| 설계·검증·작업 기록 | `Docs/`, 루트의 기획/지침 문서 | 현재 기능과 변경 근거를 설명하는 자료 |
| 원본 공통 설정의 변경 | `.gitattributes`, `.gitignore` | Git·빌드 산출물 관리 설정의 수정 |

이 구분은 Git에 기록된 파일의 추가/변경 범위입니다. 저장소에 있다는 이유만으로 외부 라이브러리·사용자 제공 자료·생성 아트를 직접 작성한 코드와 동일하게 취급하지 않습니다.

## 실제 게임 코드: 파일별 역할

아래 표는 현재 추적 중인 `Tutorial/` C++ 소스·헤더 전체를 포함합니다.

| 담당 기능 | 실제 파일 |
| --- | --- |
| 게임 실행·입력·HUD·상호작용 | [Tutorial.cpp](Tutorial/Tutorial.cpp) |
| Actor와 월드 변환 | [Actor.cpp](Tutorial/Actor.cpp) · [Actor.h](Tutorial/Actor.h) |
| 씬 계층·렌더 큐·컬링 | [SceneGraph.cpp](Tutorial/SceneGraph.cpp) · [SceneGraph.h](Tutorial/SceneGraph.h) |
| Actor의 화면 변환 적용 | [SceneRender.h](Tutorial/SceneRender.h) |
| 공통 쿼터뷰 투영 | [Isometric.h](Tutorial/Isometric.h) |
| 8방향·보행 주기·발 교대 | [CharacterMotion.h](Tutorial/CharacterMotion.h) |
| 첫 사냥터: 랜덤 맵·전투·전리품·성장 | [FirstLevel.cpp](Tutorial/FirstLevel.cpp) · [FirstLevel.h](Tutorial/FirstLevel.h) |
| 첫 사냥터 화면 렌더링 | [LevelView.cpp](Tutorial/LevelView.cpp) · [LevelView.h](Tutorial/LevelView.h) |
| 51단계 스토리·퀘스트·진행 조건 | [Journey.cpp](Tutorial/Journey.cpp) · [Journey.h](Tutorial/Journey.h) |
| 마을 시뮬레이션·NPC·몬스터·소문·동료 | [Village.cpp](Tutorial/Village.cpp) · [Village.h](Tutorial/Village.h) |
| 지역별 직업·성격·대사·생활 패턴 | [RegionalLife.cpp](Tutorial/RegionalLife.cpp) · [RegionalLife.h](Tutorial/RegionalLife.h) |
| 마을 배치·길·지역·주민 구성 | [WorldLayout.cpp](Tutorial/WorldLayout.cpp) · [WorldLayout.h](Tutorial/WorldLayout.h) |
| 생태 구역·길의 시각적 전이 | [SurfaceTransitions.h](Tutorial/SurfaceTransitions.h) |
| 캐릭터·텍스처·물/불꽃·후처리 | [Visuals.cpp](Tutorial/Visuals.cpp) · [Visuals.h](Tutorial/Visuals.h) |
| 마을 건물·소품 아틀라스 표시 | [SettlementArt.cpp](Tutorial/SettlementArt.cpp) · [SettlementArt.h](Tutorial/SettlementArt.h) |
| 건물 기준 형상·투영 범위·캐시 | [CottageModel.cpp](Tutorial/CottageModel.cpp) · [CottageModel.h](Tutorial/CottageModel.h) |
| 기본 모델·작은 오브젝트의 기존 경로 | [SceneModels.cpp](Tutorial/SceneModels.cpp) · [SceneModels.h](Tutorial/SceneModels.h) |
| 지형 청크·정적 GPU 데이터·제출 | [TerrainBatch.cpp](Tutorial/TerrainBatch.cpp) · [TerrainBatch.h](Tutorial/TerrainBatch.h) |
| 렌더 명령 배칭·OpenGL 제출 | [RenderBatch.cpp](Tutorial/RenderBatch.cpp) · [RenderBatch.h](Tutorial/RenderBatch.h) |
| 프레임별 draw call 계수 | [DrawStats.cpp](Tutorial/DrawStats.cpp) · [DrawStats.h](Tutorial/DrawStats.h) |
| CPU/GPU 프로파일·구조화 로그 | [Profiler.cpp](Tutorial/Profiler.cpp) · [Profiler.h](Tutorial/Profiler.h) |
| 디스크 자산 캐시 | [AssetCache.cpp](Tutorial/AssetCache.cpp) · [AssetCache.h](Tutorial/AssetCache.h) |
| 내장 이미지 디코딩 | [EmbeddedImage.cpp](Tutorial/EmbeddedImage.cpp) · [EmbeddedImage.h](Tutorial/EmbeddedImage.h) |
| 수첩 삽화·엔딩 이미지 표시 | [JournalArt.cpp](Tutorial/JournalArt.cpp) · [JournalArt.h](Tutorial/JournalArt.h) |
| 로컬 모니터로 보낼 JSON 구성·전송 | [Monitor.cpp](Tutorial/Monitor.cpp) · [Monitor.h](Tutorial/Monitor.h) |

## 빌드·리소스·검사 파일

| 역할 | 파일/폴더 |
| --- | --- |
| 현재 게임 솔루션/프로젝트 | [Tutorial.sln](Tutorial.sln), [Tutorial.vcxproj](Tutorial/Tutorial.vcxproj) |
| 빌드 명령 | [build.cmd](Tutorial/build.cmd) |
| 실행 파일에 내장할 이미지 연결 | [JournalAssets.rc](Tutorial/JournalAssets.rc) |
| 프로파일 지표 목록 | [profile-metrics.json](Tutorial/profile-metrics.json) |
| 최신 아트 임포터와 검사 | [import_cartoon_v10.py](Tutorial/tools/art/import_cartoon_v10.py), [test_cartoon_v10.py](Tutorial/tools/art/test_cartoon_v10.py) |
| 보행 기준 리그/검사와 이전 베이크 | [CharacterMotion.h](Tutorial/CharacterMotion.h), [test_quarterview.py](Tutorial/tools/art/test_quarterview.py), [bake_quarterview.py](Tutorial/tools/art/bake_quarterview.py) |
| 성능 분석·비교·검사 도구 | [Tutorial/tools](Tutorial/tools) |
| 모니터 수신 서버 | [server.py](Monitor/server.py) |
| 모니터 화면 | [index.html](Monitor/index.html), [app.js](Monitor/app.js), [style.css](Monitor/style.css) |
| 모니터 실행/검사 | [Start-Monitor.ps1](Monitor/Start-Monitor.ps1), [start.cmd](Monitor/start.cmd), [test_monitor.py](Monitor/test_monitor.py) |

## 최신 아트에서 실제로 볼 파일

- 휘: [hero.png](Tutorial/Assets/ArtV10/hero.png), [attack.png](Tutorial/Assets/ArtV10/attack.png).
- 화: [hwa.png](Tutorial/Assets/ArtV10/hwa.png).
- NPC: [npca.png](Tutorial/Assets/ArtV10/npca.png), [npcb.png](Tutorial/Assets/ArtV10/npcb.png).
- 몬스터/야생 동물: [monsters.png](Tutorial/Assets/ArtV10/monsters.png), [wildlife.png](Tutorial/Assets/ArtV10/wildlife.png).
- 건물/소품: [buildings.png](Tutorial/Assets/ArtV10/buildings.png), [props.png](Tutorial/Assets/ArtV10/props.png).
- 나무·광산·바닥·물: 같은 ArtV10 폴더의 `tree.png`, `cave.png`, `grass.png`, `paving.png`, `path.png`, `snow.png`, `sandstone.png`, `water.png` 등.
- 제작 원본은 [Source](Tutorial/Assets/ArtV10/Source), 제작 지시는 [PROMPTS.md](Tutorial/Assets/ArtV10/PROMPTS.md), 파일 해시/셀 정보는 [manifest.json](Tutorial/Assets/ArtV10/manifest.json).

리소스에 포함된 파일과 실제 표시 경로는 구분해야 합니다. 예를 들어 `wood.png`는 포함된 재질 중 하나이며, 주요 부두 표면은 소품 아틀라스 자체의 그림으로 표현합니다. 이전 아트도 일부 내장/검사 경로에 남아 있으므로 파일 날짜만으로 현재 사용 여부를 판단하지 않습니다.

## 최근 작업과 전체 개발 범위를 나눠 보는 방법

최신 SD 화풍 작업의 상세 내용은 [v10 안내](Docs/CLEAN_CARTOON_ART_V10.md)를 참고하세요.

- [원본 기준 d48cc10 이후 전체 변경](https://github.com/ui-so/GSE/compare/d48cc10...master)
- [이전 v9 아트 교체 55200f4: 정확한 변경 파일과 diff](https://github.com/ui-so/GSE/commit/55200f44953fcee963d07191bcdabe4247a3c401)
- [마을 동선·확장 퀘스트 a1433b7](https://github.com/ui-so/GSE/commit/a1433b7af35efd7ca762d1611bb880fd2f34656d)
- [제출 안내 문서 정리 fd83e7d](https://github.com/ui-so/GSE/commit/fd83e7d2ea352117d49c505c2aed211442299e37): README와 검토 안내만 변경했으며 게임 기능 작업과 구분합니다.

로컬에서도 다음 명령으로 원본 대비 전체 파일과 최근 아트 작업 파일을 확인할 수 있습니다.

```powershell
git diff --name-status d48cc10..master
git show --stat 55200f4
git diff d48cc10..master -- SimpleGame SimpleGame.sln
```

마지막 명령은 현재 원본 샘플에 변경이 없음을 확인하기 위한 것입니다. 이후 원본을 수정하면 결과가 달라질 수 있습니다.

이번 파일 안내 정리는 문서만 변경합니다. 기존 파일 이동·이름 변경·게임 수정은 하지 않으며, `gamePlay/`, `lookAndFeel/`, `Tutorial/Assets/ArtKit_LowPoly_v1/` 같은 별도 로컬 자료는 이 안내 정리 커밋에 포함하지 않습니다.

최신 체형/보행·UI·대화·삽화 변경과 확인할 파일은 [v11 작업 기록](Docs/VISUAL_POLISH_V11.md)을 따른다.

최신 보행·NPC 가시성·왼쪽 퀘스트·화 삽화 변경은 [v12 작업 기록](Docs/MOTION_PLACEMENT_V12.md)을 따른다. 게임용 새 자산은 Tutorial/Assets/ArtV12다.

최신 전신 보행·Shift 달리기는 [v14 작업 기록](Docs/FULLBODY_SPRITES_V14.md), SpriteMotion.h·Visuals.cpp·Assets/ArtV14를 따른다. 배경은 ArtV13이다. v13 파츠 리그는 폐기했다.

최신 그래픽은 [절제된 회화풍 v15](Docs/PAINTERLY_GRAPHICS_V15.md), Tutorial/Assets/ArtV15와 Visuals.cpp·TerrainBatch.cpp를 따른다. v14의 전신 방식과 이동 타이밍을 유지하며 아트 표면을 갱신했다.

최신 그래픽은 [승인한 카툰3D v16](Docs/CARTOON3D_GRAPHICS_V16.md), Tutorial/Assets/ArtV16, Visuals.cpp와 import_cartoon3d_v16.py를 따른다. 기존 전신 구조를 유지하며 원화의 입체 명암과 알파 등록을 갱신했다.
