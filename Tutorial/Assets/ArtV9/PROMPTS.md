# image_gen 제작 프롬프트 세트

모드: 내장 image_gen, style-transfer/stylized-concept/background-extraction. 별도 API/CLI는 사용하지 않았다. 각 Source/*.png는 아래 자산 제작 결과 중 최종 선택본이다. 캐릭터의 편집 대상은 Assets/Characters/V8의 대응 아틀라스이며 디자인 기준은 Docs/References/ArtV4의 휘/화 설정화다. 분위기 기준은 Docs/References/ArtV9의 달빛 항구/청록 동굴이다. 실행 중 이미지를 생성하지 않는다.

## 공통 캐릭터 편집 지시

Use case: style-transfer. IMAGE1 IS THE EDIT TARGET functional sprite atlas, Image2 is fantasy design/style reference. Redraw every existing sprite as BEAUTIFUL hand-painted 2D fantasy RPG game art, clean delicate dark-blue ink edges, controlled cel-shaded cloth folds and leather/fur detail, jewel highlights, muted midnight blue/teal palette with small warm gold/ivory accents. NOT clay, NOT plastic toy, NOT 3D render, NOT stick figure. STRICT INVARIANTS: preserve EXACT equal cell grid and sprite locations of Image1; same elevated30degree orthographic 2:1 ground projection, same independent poses/alternating feet, same frame order/directions, same proportions and feet anchors. No missing or extra sprites. No text or gridlines or background or cast shadows. Transparent RGBA. Keep padding so nothing touches neighboring cells. High resolution with original atlas aspect ratio. Same coherent painterly ink fantasy world as Hwi design, adapted to readable small sprites.

- hero.png:9 columns x8 rows,72 cells. HWI: handsome young male mercenary, silver-white hair, navy charcoal hood WORN including back views, flowing dark navy cloak with antique GOLD embroidery and clasp, ivory pleated sleeves, fitted layered tunic, belts leather pouches, dark boots and sword. Attractive refined face. Each row different facing, final column idle. Preserve independent alternating-foot poses. Reference hwi-design.png.
- attack.png:8 columns x8 rows,64 sword attack cells. HWI matches hero/design; keep each existing attack pose and direction, both feet planted, sword executes swing. Reference hwi-design.png.
- npca.png:10 columns x16 rows,4 characters in2x2 blocks. Each character5 columns x8 directions,4 walking frames+idle. Top left attractive medieval baker, ivory cap, braided auburn hair and ivory apron over blue clothing; top right rugged handsome blacksmith leather apron/hammer; bottom left pretty green-clad herbalist, auburn braid and basket; bottom right gentle older sage in slate robe with staff. Distinct expressive faces.
- npcb.png: same10x16 grid. Top left handsome village guard silver/blue armor and sword; top right pretty young forest villager in sage hood/linen with basket; bottom left child in warm ochre/brown hair; bottom right dignified priest in ivory/gold robes with staff. Distinct attractive faces, not round featureless toys.

## 화: 별도8방향 제작 후 배경 제거

Production game DIRECTION SPRITE SHEET of HWA the beautiful small white spirit fox from the design reference. EXACTLY8 fox sprites in TWO columns by FOUR rows equal-cell grid. No large illustration, labels or text. Every fox SAME SIZE, entirely inside its cell with spacious transparent margins. Orthographic30degree elevated quarterview camera,2:1 ground axes. Facing order: down,left; right,back; down-left,down-right; up-left,up-right. Hovering gracefully with paws relaxed beneath body, head alert, one long fluffy flowing tail, elegant white fur with lavender/iceblue shadows, bright cyan eyes, blue crystal pendant and forehead ornament, pointed ears. Retain refined beauty/personality of reference, not corgi/cat/clay toy. Fine navy ink contours and layered fur shapes. Fully transparent RGBA, no ground, cast shadow, background, overlapping cells. Eight separate complete small foxes only.

최종 배경 추출 지시: Background extraction ONLY. Preserve all8 white fox sprites exactly unchanged: same positions, same2columns4rows, same size, white fur, blue crystals, eight directions. REMOVE EVERY background pixel, ALL grid/cell borders, ALL rectangular panels, ALL surrounding cloudy haze/glow. Outside fox silhouette FULLY transparent alpha0, empty gutters. Retain thin antialiasing and tiny blue highlights ON fur itself. No diffuse aura or checkerboard painted into image. Do not redraw/restyle foxes. Erase horizontal/vertical separators and pale blue rectangular borders completely.

## 몬스터와 야생 동물

- monsters.png: exact4 columns x4 rows16 frames. Row1 fearsome bristled forest boar with tusks/mossy hide; row2 mysterious spectral forest wraith ragged navy robes, antler branches, cyan eyes; row3 lean dark-blue wolf layered fur/blue crystal markings; row4 ancient mossy slate-stone guardian with teal runes, separated heavy limbs/crystal core. Four slightly varied consecutive walk/idle poses per row,30degree quarterview, exact positions/scale of target. Beautiful2D INK fantasy RPG, finely handpainted detail, sharp silhouettes, not3D clay. Transparent, no floor/shadow/text.
- wildlife.png:4 columns x3 rows12 full animals,4 natural alternating-leg walk poses per row. Brown deer with white throat/delicate antlers/spotted flank; natural gray-brown boar tusks/bristles, no magic; cream-brown rabbit with long ears/fluffy tail. All face right,30degree elevated quarterview,2:1 ground axes. Handpainted fur, navy ink contours, controlled cool teal/slate shadows/warm fur highlights. Equal cells, transparent, no grid/panels/haze/floor/shadows/text.

## 건물15종

Production GAME BUILDING SPRITE ATLAS, FIVE columns xTHREE rows,15 isolated buildings, even square cells/gutters, transparent alpha, no background/text/labels. Native building gallery is exact camera/grid authority:2:1 footprint axes slopes+/-0.5, vertical walls,30degree elevated camera. Mood reference moonlit harbor; fine fantasy-art quality reference Hwi design. Exquisite2D HAND PAINTED fantasy buildings, fine navy outlines, timber grain, irregular slate tiles, ivy, stone foundations, amber windows. No clay/lowpoly/plastic/photorealism. Columns:

1. Lakeside: timber inn/gable/porch/flowers; blacksmith forge/chimney/anvil; small chapel/bell steeple.
2. Harbor: navy-shingled sailor inn/ropes/round windows; shipwright/forge/cargo/lanterns; sea chapel/nautical lantern tower.
3. Forest: curved moss-roof/root-framed inn; herbal/summoner workshop/glass/crystals; living-tree shrine/teal crystals.
4. Canyon: terracotta sandstone caravan inn/arcaded porch; brass/stone artisan forge; sandstone archive/shrine/dome.
5. Snow: steep snowy pine-log inn; stone foundry/copper smokestack/ore tools; snow mountain chapel.

Comparable roughly3m square foundations, readable door, crafted varied silhouettes. Midnight teal/slate shadows, restrained warm gold. Full building per cell, no scenery platform/base diamond. Same orthographic camera throughout.

## 소품18종

Transparent6 columns x3 rows atlas. Exact30degree orthographic2:1 ground axes+/-0.5, no vanishing point. Beautiful handpainted timber/stone, mossy teal greens, navy/slate outline, amber lantern accents, refined fantasy illustration, no toy/clay/simple geometry. Row order:

1. Stone/oak arched gate; giant ancient shrine tree/teal lanterns; rustic windmill; harbor jetty/ropes/pilings; blue-roof lighthouse; striped market/produce baskets.
2. Crates/iron-hooped barrels; natural blue-white-pink wildflower bed/grass; crystal ore cart/short rails; dark teal pine; moss-capped layered slate cliff; plank bridge/rope rails.
3. Blue-violet crystal cluster; navy/gold pennant/iron post; carved fountain/turquoise water; golden wheat/grass; wooden boat; worn ivy stone wall.

Fully inside equal cells with generous transparent padding. No characters/text/grid/ground tile/square platforms/shadows.

## 나무·광산 입구

- tree.png: isolated mature OAK, transparent,30degree2:1 quarterview. Fine inked bark ridges/twisting roots, layered deep teal/sage foliage/leaf details/cool highlights. Asymmetric broad canopy, ancient trunk/moss/grass. Refined detailed medieval-inn material level, midnight outline. No clay/toy/platform/background/text/shadow.
- cave.png: isolated abandoned medieval MINESHAFT ENTRANCE,30degree2:1 quarterview. Squat rocky stone arch/oak supports/iron bolts/tiny amber oil lamps/mossy slate/faint cyan crystal. OPEN dark tunnel, rails into darkness, no closed door. Refined handpainted2D, navy ink, textured slate/wood, cool blue/teal shadows, warm accents. No background/platform/shadow/text/grid/frame, clean cutout.

## 재질과 수면

- terrain.png: opaque3x2 equal-square top-down surface atlas, edge-to-edge seamless/repeatable, no perspective/objects/borders/vignette/labels. Row1 dark emerald mossy grass/natural clustered blades/fine leaves; cool blue-gray irregular slate paving/cracks/moss/narrow mortar/bevels/large stones; packed dirt/scattered slate stepping stones/grass. Row2 cold white-blue snow over stone; muted ochre chipped sandstone; weathered dark harbor timber/grain/nails. Consistent handpainted fantasy material, fine navy ink, broad subdued planes, restrained contrast, not noisy photorealism or flat procedural cells.
- water.png: seamless opaque square moonlit lake surface, flat top-down edge-to-edge. Deep midnight navy/blue-green teal, finely handpainted horizontally elongated slate-blue ripples, subtle turquoise reflection fragments. Moody refined illustrated ink style; restrained contrast for runtime animated glints. No shore/objects/sun/moon/horizon/perspective/text/grid, no bright cyan flat fill or white foam everywhere, no central motif.

실행용 결과의 기계적 크기/여백/발 기준점 정리는 import_painted_v9.py를 따른다. 이미지 수정 자체는 image_gen을 사용했고, 임포터는 창작/리페인트 도구가 아니다.
