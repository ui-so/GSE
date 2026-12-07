# 승인한 카툰 3D 그래픽 v16

사용자가 승인한 [마을 시안](../Tutorial/Assets/ArtV16/References/cartoon-3d-direction.png)을 기준으로, 회화풍의 붓 질감 대신 매끈한 색면·정돈된 둥근 볼륨·부드러운 툰 명암을 적용했다. 작업 루트는 C:/GSE다.

## 적용 범위와 방식

휘·화·8가지 NPC 의상 유형·몬스터·야생동물과5마을의 건물/소품/지형/수면을 같은 카툰3D 스타일로 편집했다. 기존 디자인과 SD 비율, 후드·은발·금 테두리 망토·화의 청색 가슴 수정은 기준 원화로 유지한다.

엔진의 쿼터뷰2.5D·전신 스프라이트 구조에서 입체 명암이 포함된 사전 렌더링 원화를 사용한다. 기존 셀 크기·월드 배치·건물 투시·접지 기준·SpriteMotion의 걷기/Shift 달리기/공격 흐름을 유지한다. 물리·퀘스트·한국어 UI/대사·NPC 수와 생활 패턴은 변경하지 않았다. 화의 추종/호버와 수첩의 기존 회화풍 삽화도 유지한다.

월드 후처리는 안료 노이즈를 제거하고 채도/음영을 새 색면에 맞췄다. UI는 기존처럼 후처리 이후에 그린다. 런타임의 렌더 패스나 텍스처 해상도를 늘리지 않았다.

## 자산 제작과 등록

- [ArtV16](../Tutorial/Assets/ArtV16/)의 Source는 내장 image_gen 편집 결과이며, [프롬프트](../Tutorial/Assets/ArtV16/prompts.json)에 각 입력의 역할·포즈/방향/투시 불변 조건을 저장했다.
- 승인한 시안을 스타일 입력으로 사용했다. 레이아웃/동작 입력은 기존 전신 시트와 건물·재질 원화다.
- [패커](../Tutorial/tools/art/import_cartoon3d_v16.py)는 전신 셀 추출, 주 몸체의 불투명 연결 영역 선택, 인접2픽셀 안티앨리어싱 보존, 기존 픽셀 경계에 등록하는 오프라인 작업을 한다. 몸의 일부만 분리하거나 다리만 합성하지 않는다.
- 반투명 회색 매트와 떨어진 알파 노이즈가 그림의 경계로 인식되는 사례를 실제 화면에서 확인해 보완했다. 기존 엔진의 불투명 실루엣 기준과 같은 alpha>160을 사용한다.
- 게임용 PNG는 ArtV16 루트에 있으며 Source를 직접 사용하지 않는다. SHA-256과 원본 경계·등록 조건은 manifest.json에 기록한다. 원화/도구는 일반 빌드와 게임 실행에 필요하지 않으며19개 PNG가 RC에 내장된다.

## 검증 결과

- MSVC Release /W4 /WX:경고0,오류0. clang-format 검사 통과.
- test_cartoon3d_v16.py:19개 이미지와589개 셀의 해시·원본 크기·픽셀 경계·투명 여백·불투명 재질 및 사각 배경 매트 회귀 검사 통과.
- --exe 검사는 Windows 자원에서 읽은19개 PNG 바이트가 디스크의 최종 PNG와 정확히 같은지 확인한다. 실제 빌드에서 통과했다.
- --self-test:내장 아트,기존 게임 규칙·51단계 스토리·도달 가능성·NPC 가림 회피 등 검사 통과.
- --capture, --capture-natural, --capture-story, --capture-level, --capture-region, --capture-art-v8:실제 화면·동작·검 공격·5지역 시설 검토 및 종료 코드0.
- 실제 걷기/달리기 프레임과 전투·회색 숲/후반 스토리 화면을 확인했다. 메타데이터/해시 검사를 그림의 미감이나 다리 그림 내용의 증명으로 해석하지 않는다.
- 알파 보완 후 자체 검사·모든 캡처·성능 측정을 갱신했다. 최종 원본 로그와 PNG는 outputs/Cartoon3DV16의 이름이 -final인 폴더 및 perf-final에 보관한다.

## 실제 적용 화면

![실제 마을 화면](Images/cartoon3d-v16-village.png)

[전후 비교](Images/cartoon3d-v16-comparison.png) · [호수](Images/cartoon3d-v16-lake.png) · [시설15종](Images/cartoon3d-v16-buildings.png) · [검 공격](Images/cartoon3d-v16-combat.png) · [걷기/달리기 GIF](Images/cartoon3d-v16-motion.gif)

시안과 실제 화면은 구분한다. 위 이미지는 실제 EXE의 framebuffer 캡처다. 실행 파일은 C:/GSE/Tutorial/build/AshenShore.exe다.

## 성능 비교

Intel Iris Plus,1280×800,seed42, --benchmark --tutorial --quiet-profile --validate-render.20프레임 준비 후120프레임 측정. 이전 실행 파일과 최종 실행 파일 각1회다.

| 지표 | 이전 회화풍 | 최종 카툰3D |
|---|---:|---:|
| CPU frame_ms 평균 |12.8290ms|9.1292ms|
| CPU frame_ms p95 |18.4844ms|11.9391ms|
| GPU render_total 평균 |3.1944ms|2.2866ms|
| draw_calls 평균 |143.0833|141.0833|
| GL 검증 오류/유실 로그 |0/0|0/0|

이 측정에서 GPU/드로우콜 회귀는 관측되지 않았다. 새 아트 알파에 따라 NPC 가림 회피와 인접 배칭 작업량이 달라지므로 감소를 최적화 성과나 전체 월드 FPS 보장으로 단정하지 않는다. 아틀라스 크기·컬러/무채색 텍스처 수와 패스 수는 유지한다. 원화 생성·알파 분리·PNG 편집은 프레임에서 실행하지 않는다. baseline-summary.json·final-summary.json과 각 profiles 원본을 참고한다.
