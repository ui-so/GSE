# 승인한 카툰 3D 아트 v16

References/cartoon-3d-direction.png는 사용자가 승인한 스타일 시안이다. Source는 내장 image_gen의 원본 편집 결과, 루트 PNG는 게임용으로 등록한 아틀라스다. prompts.json에 입력 역할·포즈/방향/투시 불변 조건을 보관하며 manifest.json에 원화/시안/게임용 PNG의 해시·셀 계약·알파 등록 기준을 기록한다.

- walk:5×8(4보행+정지), run:4×8, attack:8×8. 전신 그림, 셀96×120.
- npca/npcb:각10×16.8개 의상 유형×8방향×5자세.
- hwa:9×8.8방향 원화를 기존 동료 추종/호버와 함께 사용한다.
- monsters:4×4, wildlife:4×3.
- buildings:5×3, props:6×3. 셀256×256.
- tree/cave:이전 이미지 크기·픽셀 경계 유지.
- grass/paving/path/snow/sandstone/wood/water:256×256 불투명 재질.

import_cartoon3d_v16.py로 전신 원화를 기존 경계에 등록한다. 주 불투명 연결 영역(alpha>160)과 인접2픽셀의 안티앨리어싱만 보존하여 떨어진 노이즈와 반투명 사각 매트를 제거한다. 다리만 분리·변형하지 않으며 픽셀 RGB를 그려 넣지 않는다. 기존 셀 레이아웃 입력은 ArtV14/11/10/13과 ArtV15/References에 보관되어 있다.

test_cartoon3d_v16.py는 이미지 계약과 사각 배경 회귀를 확인한다. 선택 옵션 --exe <AshenShore.exe>로 실제 내장된19개 PNG 바이트를 비교한다. Python/Pillow는 오프라인 제작용이며 일반 빌드·실행에는 필요하지 않다. 게임은2.5D 전신 스프라이트에 사전 렌더링된 카툰3D 명암을 사용한다. 호환 자원4901은 이전 이미지이고 실제 휘 보행/달리기는4921/4922다.

실제 화면과 검증 기록: Docs/CARTOON3D_GRAPHICS_V16.md.
