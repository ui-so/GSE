# 회화풍 아트 v15

내장 image_gen 편집으로 기존 디자인·SD 비율·전신 포즈를 기준으로 표면 렌더링을 갱신했다. 원화는 Source, 편집 입력을 위한 원본 셀 크롭은 References, 프롬프트는 prompts.json, 실제 파일 해시는 manifest.json에 보관한다. NPC 스타일 보조 입력은 Source/walk.png이며 달빛 항구 참고는 Docs/References/ArtV9/moonlit-harbor.jpg다.

- walk:5×8, run:4×8, attack:8×8. 셀96×120.
- npca/npcb:각10×16,8개 의상 유형의 전신4보행+정지,8방향.
- hwa:9×8.8방향 원화를 기존 동료 호버/추종 코드와 함께 사용한다.
- monsters:4×4, wildlife:4×3.
- buildings:5×3, props:6×3. 셀256×256.
- tree/cave:이전 픽셀 크기·투명 경계에 등록.
- grass/paving/path/snow/sandstone/wood/water:256×256 불투명 재질.

패킹은 Tutorial/tools/art/import_painterly_v15.py, 검사는 test_painterly_v15.py다. Python/Pillow는 오프라인 제작에만 필요하다. 게임 빌드는 PNG를 RC에 내장한다. 호환 검사용4901은 과거 자산이며, 실제 휘 보행/달리기는4921/4922를 사용한다. 수첩과 엔딩은 기존 자산을 사용한다.
