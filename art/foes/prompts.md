# 적 캐릭터 스프라이트 생성 기록

내장 image_gen으로 3D 포즈 시트를 픽셀 아트로 변환했다.

## 하늘소 · HANULSO.PCX와 boss-rig.png → boss.png

내장 GPT Image로 [하늘소 스프라이트 시트](boss.png)를 만들 때 두 이미지를 순서대로 참조했다.

1. 사용자가 제공한 [HANULSO.PCX](HANULSO.PCX)는 20×31픽셀 원화다. [dmtd 저장소의 BUILD/HANULSO.PCX](https://github.com/gcjjyy/dmtd/blob/main/BUILD/HANULSO.PCX)와 바이트 단위로 일치한다. 원화의 짧은 뿔과 큰 눈, 가느다란 다리, 긴 노란 신발을 기준으로 캐릭터의 비율과 색을 맞췄다.
2. [boss-rig.png](boss-rig.png)는 [king.glb](king.glb)의 여섯 자세를 3열 2행으로 배치한 포즈 시트다. 각 칸의 자세와 배치를 지정하는 데 사용했다.

### 생성 프롬프트 원문

```text
Create a final polished VGA pixel-art sprite sheet of my original mischievous two-legged little red imp Hanulso, using my two provided references. The FIRST reference is the exact character design from my 20x31 pixel PCX. Keep that particular character's proportions, expression and colors, make it a faithful Hi-res pixel upgrade. The SECOND reference is my 3D pose guide ONLY for the 6 poses and the layout. Use bold, clean, deliberate chunky pixels, thick midnight aubergine ink outline, warm maroon shadows, small bright highlights, playful 90s arcade platformer art. The output must be a landscape 3:2 image, exactly SIX fully separate full-body game sprites, in three columns and two rows, equal square cells with a generous margin of solid flat CHROMA GREEN #00FF00 on ALL sides of each. No labels, no lines between cells, no shadows, no floor or FX.
He has a warm medium reddish brown flat-topped head with just TWO short red horns with tiny bright yellow tips, TWO oversized pointy ears sticking out, two enormous side-by-side tall white eyes with small black pupils looking to the LEFT, heavy dark brown arched brows, small peach-tan nose, a wide tan jaw, a very simple straight dark mouth with a small cheeky smirk. Cute lanky, comically annoyed and expressive. BOTH eyes always visible. A plain red long-sleeve one-piece bodysuit with a short brown belt, thin red legs, two arms, two hands, two long flat golden yellow shoes turned outward. NO gloves, NO wings, NO tail, no hat, no crown, no mustache, no other items. Match first reference, preserve distinctive long feet, short horns, thin legs and big white eyes.
Top row: (1) standing arms akimbo hands on hips near-frontal just like the first reference glancing left, both feet wide apart, annoyed deadpan expression. (2) leaping upward with one knee raised, arms up. (3) Throwing attack pose, one arm thrust straight LEFT, fingers extended, no projectile. Bottom row: (4) low crouch winding up to sprint, knees flexed. (5) fast running LEFT long exaggerated stride both feet off ground. (6) running LEFT passing pose with other knee forward, weight down on one foot. All face viewer's LEFT except near-frontal first pose. Match head size across all 6 frames. Each sprite occupies 75 to 80% of each cell's height. Entire shoes and horns fully in frame. No text anywhere.
```

## enemies-rig.png → enemies.png

Use case: style-transfer. Repaint the supplied original 3D animation pose grid as a polished PROFESSIONAL GAME SPRITE SHEET in vibrant old-school hand-pixelled VGA pixel art. Maintain this precise 4:3 layout: FOUR COLUMNS, THREE ROWS, twelve separate sprites paired horizontally. Each sprite centered in its own square with a generous clean margin. Every creature looks LEFT in all poses. Two frames per enemy with distinct motions shown in the supplied rig reference. Preserve each character's scale and colors within its pair. Top row: first two are a red strawberry monster stepping with its left foot then right foot and swaying little yellow-chartreuse leaves, second pair round purple vampire bats with two white fangs and hot pink wings up then down. Middle row: a pair of shiny blue cannon turrets with a single red visor and silver cannon barrels tilted DOWN then UP, then a pair of gold-and-black striped bees with icy blue wings flapping up then down. Bottom row: first two are walking cream mushroom monsters with purple caps with pink rims and white spots, alternating their magenta feet, then two marching tiny silver clockwork knights with blue shields and red plumes, sword lowered then raised as shown. Charming, expressive, impish, bold, clear cartoon eyes glancing to the left. Crisp dark midnight navy outlines all around every sprite, chunky distinct clusters of pixels, intentional stepped shading with bright highlights, appealing late 1990s side scrolling DOS platformer quality. Each sprite must read beautifully at just 32 x 30 pixels. UNIFORM VIVID CHROMA GREEN #00ff00 BACKGROUND throughout for easy extraction. No pure green within characters. No shadows on background, no grid lines or separators, no gradients, no extra pixels or sparkles, no effects, no text or numerals. Do not output the 3D render itself.

## 모델과 포즈 시트 재생성

저장소 루트에서 Node.js와 ImageMagick이 설치된 상태로 `node tools/foes/build.js`를 실행한다. 이 명령은 7개 GLB와 두 장의 `*-rig.png`를 갱신한다. 내장 이미지 생성 도구가 만든 `enemies.png`와 `boss.png`는 유지한다.

- `tools/foes/enemies.js`와 `king.js`에 본의 계층과 피벗, 키프레임 회전, 3D 메시를 기록했다.
- `rig.js`는 본마다 로컬 메시를 붙이고 회전을 부모 좌표계에 누적한다. 정사영 카메라와 깊이 버퍼로 가려진 면을 제거한 후 포즈마다 같은 배율로 렌더링한다.
- GLB는 본마다 정점 가중치가 1인 강체 스킨과 한 개의 반복 동작을 포함한다. 하늘소 모델 `king.glb`에는 관절이 15개 있다. 0초부터 0.17초 간격으로 대기, 도약, 던지기, 돌진 준비, 보폭을 넓힌 달리기, 발을 디딘 달리기의 여섯 자세를 거친 뒤 1.02초에 첫 자세로 돌아온다. 일반 적은 0초와 0.16초에 두 포즈를 취하고 0.32초에 처음으로 돌아온다.
- 일반 적 시트는 각 행에 두 캐릭터가 한 쌍씩 들어간다. 위에서부터 딸기·박쥐, 포탑·벌, 버섯·기사 순서다.
