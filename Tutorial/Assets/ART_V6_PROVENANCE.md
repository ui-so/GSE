# 그래픽 v6 제작 기록

2026-12-01. 내장 image_gen 도구를 사용했습니다. 최종 파일 기준 폴더는 C:/GSE/Tutorial/Assets다. 모든 PNG를 프로젝트에 복사해 RCDATA로 포함하며 실행 중 생성 서비스나 API 키를 사용하지 않습니다.

| 자산 | 최종 경로 | 용도 |
| --- | --- | --- |
| lead | Characters/lead-directions-v6.png | 휘·화 걷기, 후드를 쓴 실제 뒷모습 |
| attack | Characters/hwi-attack-v6.png | 전후좌우 각각 준비·베기·후속·회수 4프레임 |
| bestiary | Characters/bestiary-v6.png | 멧돼지·망령·늑대·돌 생물 4프레임 |
| journal | Journal/illustrations-v6.png | 화면 캡처가 아닌 독립 삽화 여섯 장 |
| tree | Scenery/oldwood-v6.png | 단순한 색면·남색 윤곽의 나무 |
| terrain | Materials/terrain-v6.png | 풀·돌길·협곡·눈 재질 |

lead는 lead-directions-v5.png를 수정 대상으로 사용했고 attack/bestiary는 같은 파일을 캐릭터·화풍 참고로 사용했습니다. 나머지는 설명으로 새로 생성했습니다. 원본 v5는 보관합니다. 런타임 아틀라스 격리·투명 여백·발 접점 계산과 재질의 밝기 조정은 C++ 로더가 수행합니다.

## lead

Edit target image: existing lead-directions-v5 sheet. Produce a clean production transparent 8 columns x 4 rows game sprite sheet. Keep EXACT same two characters, simple chibi dark navy outlines, two-tone flat shading, gold hem ivory shirt, same scale and structure. Left 4 columns Hwi walking, right 4 columns white fox Hwa walking. Rows FRONT, LEFT, RIGHT, BACK. CRITICAL: Hwi wears his navy gold-trimmed hood UP OVER HIS HEAD in ALL views including BACK row; back view shows navy hood, no exposed ponytail/hair at back. Improve cell spacing: each sprite entirely within its own EXACT 1/8 width x1/4 height cell with at least 12% transparent margins on all sides. Fixed feet baseline 85% down in each cell. No detached fragments, no shadows, no labels, no glow pixels. Each row four distinct walk poses. Flat simplified line art matches existing identity. True alpha background.

## attack

Use case: stylized-concept. Production transparent game sprite atlas EXACT 4 columns by 4 rows, sixteen equally sized square cells. Same chibi Hwi hero from reference: dark navy hood UP over white hair, simple gold hem clasp, ivory shirt brown belt boots. Match clean chunky navy outlines and simple two-tone flat shading. Each row SAME hero in consecutive four sword attack poses: anticipation drawing arm back, full sword slash, follow-through across body, recovery. ROW1 front/down view, ROW2 left view, ROW3 right view, ROW4 BACK/up view with HOOD UP covering back of head. Weapon a short silver steel sword with gold crossguard and brown grip, same design in every cell. Dynamic actual torso and arm rotation, no idle duplicates. Stable feet grounded, NO jump. Each figure and entire sword inside its cell with 12% empty margin. No labels grid background shadows or disconnected motion effects. Transparent alpha.

## bestiary

Use case: stylized-concept. Production game sprite atlas transparent, EXACT 4 columns x4 rows of sixteen evenly spaced square cells. Simple clean chunky navy outlines and two-tone flat cel shading, chibi dark medieval RPG matching reference hero, restrained teal brown ivory palette. FOUR MONSTER species, each row four sequential walking animation poses facing RIGHT. Row1 brown forest boar, stout quadruped tusks; row2 cloaked teal wraith with pale blue glowing eyes ragged hem; row3 slate gray wolf quadruped small ivory teeth; row4 squat mossy dark rock creature with turquoise cracks. Full bodies, walking alternates legs naturally or wraith cloth sways. Each sprite fully inside cell with15% transparent margins, fixed grounded baseline85%, no shadow no particles no text no grid. Avoid realistic fur, detailed painting or pixel noise.

## journal

Use case: illustration-story. A square atlas of SIX DISTINCT hand-drawn landscape illustrations arranged EXACT2 columns x3 rows, each panel wide3:2, edge-to-edge no gutters no labels no border no lettering. This is a traveler's illustrated sketchbook in a medieval dark fantasy world, ink outlines watercolor/gouache on warm ivory paper, simplified inviting storybook shapes matching the provided chibi character palette, NOT game screenshots, NOT maps, NO HUD NO UI, eye-level scenic compositions. Panel top-left: quiet lakeside village Lynwood at evening, rustic slate roof cottages, jetty, reeds, warm lamps reflected in teal lake. Top-right: blue flower path beneath forest trees, tiny white fox and hooded dark navy cloaked traveler seen from behind. Middle-left: the same forest after irreversible desaturation, silent gray trees and motionless empty path, restrained haunting sadness no ghosts. Middle-right: Cheongpado medieval coastal harbor at blue hour, sailboats moorings lighthouse amber windows turquoise reflections. Bottom-left: Arden red sandstone canyon archive, old open handwritten book on desk, sunlit terracotta walls and distant stone bridge, NO readable text. Bottom-right: Bergen snowy mountain mine entrance, carts rails lanterns snow-laden pines and pale lavender crystal glow. All six clearly different narrative illustrations, coherent navy teal amber muted palette.

## tree

Use case: stylized-concept. One single full medieval fantasy broadleaf forest tree game sprite, quarter view 2:1 isometric, transparent alpha background. SIMPLE clean navy outline two-tone CEL SHADING matching a chibi storybook RPG. Big readable rounded teal foliage clusters, muted sage highlights, sturdy gray-brown trunk, a few simple roots. Full trunk base at bottom center clearly visible, all branches and foliage inside frame,15% transparent margin. Restrained slate navy emerald teal palette. No fine painted texture or realistic leaves, no speckle, no grass patch, no ground shadow, no glow, no text.

## terrain

Use case: stylized-concept. Production square texture atlas EXACT2 columns x2 rows, each quadrant fills EXACT quarter of image edge-to-edge, orthographic TOP DOWN materials no perspective objects no margins no borders. Simple chibi medieval RPG terrain, clean large flat two-tone cel-shaded shapes, dark navy outlines, restrained muted slate teal sage amber palette matching simple outlined characters. Top-left soft moss green grass with sparse large broad leafy tufts, no tiny flecks. Top-right irregular large blue-gray slate cobblestones, dark navy narrow seams and simple broad highlights, NO perspective. Bottom-left warm muted terracotta sandstone cracked blocks, broad two-tone areas. Bottom-right pale blue-gray snow drifts, clean simple flowing large shapes. Each material seamless tile-like, NO text, no shadows from objects, no realistic painted high-frequency texture. Opaque.
