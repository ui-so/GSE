> v15 회화풍 작업 기록이다. 사용자가 새로 승인한 최신 스타일은 [카툰3D v16](CARTOON3D_GRAPHICS_V16.md)이다.

# 절제된 회화풍 그래픽 v15

작업 루트는 C:/GSE다. 기존 전신 캐릭터 디자인과 SD 체형을 기준으로 카툰의 굵은 검은 선·단색 명암을 줄이고, 유색 경계·부드러운 재질 음영·절제된 색감으로 통일했다.

## 적용 내용

- 휘: 걷기40칸(정지8칸 포함), 별도 달리기32칸, 검 공격64칸을 전신 그림으로 편집했다. 흰 머리·후드·금 테두리 망토·의상과 기존 방향/프레임 순서를 기준으로 삼았다.
- 화:8방향의 흰 털·푸른 눈·청색 수정 디자인을 회화풍으로 편집했다. 뒤쪽에 잘못 그려진 수정은 추가 편집으로 제거했다.
- NPC:8개 의상 유형의 각40칸을 별도로 편집해 두 아틀라스로 패킹했다. 몬스터16칸과 야생동물12칸도 같은 표면 표현을 사용한다.
- 배경:5마을×3시설, 소품18종, 나무·광산, 바닥6재질과 수면을 편집했다. 기존 건물 투시·정적 배치·충돌·화면 투영을 기준으로 같은 픽셀 경계에 등록했다.
- 월드 후처리:채도 증폭과 강한 블룸을 낮추고,63단계 색 양자화를 제거했다. 미세한 안료감만 남기며 UI는 후처리 이후에 그린다.
- 수면:격자 단위의 각진 반짝임을 연속적인 흐름·반사로 교체했다. 호숫가의 방사형 검은 이음선과 강한 조각별 명암을 줄였다.

## 원화와 등록 방식

[새 아트](../Tutorial/Assets/ArtV15/)의 Source는 내장 image_gen의 편집 결과다. [프롬프트](../Tutorial/Assets/ArtV15/prompts.json)에 입력 역할과 불변 조건을 기록했다. 기존 달빛 항구·청록 동굴 자료를 다시 확인했으며, 생성 호출에는 달빛 항구를 재질/색감 보조 입력으로 사용했다. NPC의 보조 스타일 입력은 새 휘 걷기 원화와 같다.

[패커](../Tutorial/tools/art/import_painterly_v15.py)는 셀 추출·보이지 않는 알파 노이즈 제거·전신 크기/위치 등록만 한다. 신체 파츠를 분리하거나 다리만 합성하지 않는다. 모든 게임용 아틀라스의 해상도·셀 경계와 접지 기준은 이전 버전과 동일하다. 런타임에서 원화를 생성하거나 PNG를 매 프레임 편집하지 않는다.

원화의 의미와 실제 동작은 시각 검토 대상이다. 셀 경계/해시 검사만으로 좌우 다리 그림이나 미감을 증명한다고 해석하지 않는다. 걷기·달리기 타이밍은 기존 SpriteMotion을 사용한다.

## 재현과 검증

- Tutorial/build.cmd로 Release 빌드:경고0·오류0.
- test_painterly_v15.py:19개 런타임 이미지,589개 셀,원본 픽셀 경계,투명 여백,불투명 재질 및 SHA-256 검사 통과.
- --self-test: 실제 내장된 걷기/달리기/NPC/화/공격/생물 셀과 기존 게임 규칙 검사 통과.
- --capture, --capture-natural, --capture-story, --capture-level, --capture-region:실제 렌더링 확인, 종료 코드0.
- 최종 호숫가 수정 후 자체 검사·마을 화면·벤치마크를 다시 확인했다.
- 원본 로그와 화면은 outputs/PainterlyV15에 보관한다. 화면은 PNG로 보관하며 정리 가능한 BMP와 비교용 이전 실행 파일은 제거한다.

## 실제 화면

![마을](Images/painterly-v15-village.png)

[호수](Images/painterly-v15-lake.png) · [전후 비교](Images/painterly-v15-comparison.png) · [전신 걷기/달리기](Images/painterly-v15-motion.gif) · [마을별 건물](Images/painterly-v15-buildings.png)

게임 실행 파일은 C:/GSE/Tutorial/build/AshenShore.exe다. Source/References와 Python/Pillow는 아트 재패킹 도구이며 일반 빌드·실행에 필요하지 않다.


## 동일 조건 성능 기록

Intel Iris Plus /1280×800/seed42, --benchmark --tutorial --quiet-profile --validate-render,20프레임 준비 후120프레임 측정. 이전 실행 파일과 최종 실행 파일 각1회다.

| 지표 | 이전 | 최종 |
|---|---:|---:|
| CPU frame_ms 평균 |13.2759ms|10.5813ms|
| GPU render_total 평균 |3.0725ms|2.3650ms|
| draw_calls 평균 |143.0833|143.0833|
| GL 검증 오류/유실 로그 |0/0|0/0|

드로우콜·텍스처 해상도·런타임 패스 수 증가는 없다. GPU 회귀는 관측되지 않았지만 단일 순차 표본의 CPU/GPU 감소를 최적화 효과나 전체 월드 FPS 보장으로 해석하지 않는다. 측정 원본은 baseline/profiles 및 perf-shore-final/profiles, 요약은 baseline-summary.json·final-summary.json이다.
