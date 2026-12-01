# SD 화풍 제작 기록 v10

내장 image_gen 도구의 편집 모드를 사용했다. 편집 대상은 ArtV9의 대응 원본이며 스타일 기준은 [사용자 첨부 이미지](../../../Docs/References/ArtV10/style-reference.png)다. 별도 API나 CLI 이미지 생성은 사용하지 않았다.

- [generation-prompts.json](generation-prompts.json): 캐릭터/마을/소품/재질/수첩/엔딩 제작에 사용한 전체 프롬프트. target 경로는 당시 로컬 작업 경로이며 재사용할 때 저장소 위치에 맞춘다.
- [npc-grid-correction-prompts.json](npc-grid-correction-prompts.json): 첫 NPC A 출력의15행 오류를 폐기하고8행씩 두 묶음으로 재제작한 프롬프트.
- [ending-color-fix-prompt.json](ending-color-fix-prompt.json): 화만 유채색으로 남기고 휘와 배경을 중립 회색으로 정리한 지시.

최종 선택한 원본만 Source에 보관했다. 처음의15행 NPC A 출력은 사용하지 않는다. npca_upper와 npca_lower를 합쳐 게임용 npca.png를 만든다. 게임용 그림을 새로 그리는 대신 임포터는 투명 픽셀 정리·완전한 실루엣 추출·발 기준점 정렬·아틀라스 패킹만 수행한다.

공통 핵심 스타일: bold smooth dark navy outlines; large clear flat color shapes; only2-3 crisp cel-shadow bands; appealing2.5-3head chibi proportions; no fine painted grain, ornate filigree, realistic anatomy, clay/plastic/3D rendering or hatching.
