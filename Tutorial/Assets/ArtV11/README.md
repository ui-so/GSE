# 캐릭터 정렬·수첩 v11

게임용 hero.png, npca.png, npcb.png, attack.png는 ArtV10의 원본 그림을 오프라인으로 정렬·리사이즈·패킹한 결과다. 새로 그리지 않는다. 자세한 원본/추출 방식은 [임포터](../../tools/art/import_stable_v11.py)를 따른다. 각 인물의 높이/머리 중심/발 접점과 SHA256은 manifest.json에 기록한다.

journal.png는 a1433b7에서 사용하던 [illustrations-v6.png](../Journal/illustrations-v6.png)를 내장 image_gen 편집 모드로 개선한 최종 삽화다. [사용한 전체 프롬프트](journal-prompt.json)를 보관한다. 지도 캡처가 아니다. six-panel2×3 순서와 무채색 숲을 유지한다.

나머지 배경·소품·몬스터·화와 엔딩은 ArtV10을 사용한다. [변경/실제 화면/검증 기록](../../../Docs/VISUAL_POLISH_V11.md)을 참고한다. 일반 빌드/실행에는 Python·Pillow·이미지 생성 도구가 필요하지 않다.
