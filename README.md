# 피시키드의 모험

![게임 타이틀](media/title.png)

만든이 QuickBASIC, Ospaggi

[DOS용 게임 다운로드](https://github.com/gcjjyy/pckid_adventure/raw/refs/heads/main/PCKID.ZIP) · [전체 플레이 영상](media/play.mp4) · [hachya 중간보스전](media/hachya.mp4) · [하늘소 보스전](media/hanulso.mp4)

대왕 하늘소가 밤을 영원히 붙잡아 두려고 별을 훔쳐 악마성으로 달아났다. 피시키드는 멈춘 풍차를 되살리기 위해 별을 되찾으러 떠난다.

## 실행

MS-DOS에서는 `PCKID.ZIP`을 풀고 `PCKID` 디렉터리에서 `PCKID.EXE`를 실행한다. 저장소를 내려받았다면 `dist` 디렉터리에서도 바로 실행할 수 있다. 386 이상, VGA 모드 13h, 320×200 256색, AdLib 호환 OPL2 포트 388h를 사용한다. DOS 익스텐더와 한글 드라이버는 필요 없다.

Linux에서는 그래픽 세션에서 `./run.sh`를 실행한다. 시스템의 DOSBox 또는 `~/.cache/pckid/dosbox`를 쓴다. 다른 경로는 `DOSBOX=/path/to/dosbox ./run.sh`로 지정한다. 기본 설정은 `dosbox.conf`에 있다.

| 키 | 기능 |
|---|---|
| Enter | 새 게임, 스테이지 설명과 대화 넘기기 |
| C | 저장한 방부터 이어하기 |
| F1 | 조작법 |
| D | 전 구간 시범 플레이 |
| ← → | 이동 |
| Z, ↑ 또는 Space | 점프 |
| ↓ + Z | 발판 아래로 내려가기 |
| X 또는 Ctrl | 별탄 발사, 길게 눌러 연사 |
| P | 일시정지와 재개 |
| M | 음악과 효과음 켜기 또는 끄기 |
| Esc | 타이틀로 돌아가기, 타이틀에서 DOS로 종료 |

## 모험 안내

* **바람의 언덕**에서 금빛 별을 먹으면 출구에 빛이 들어온다. 열린 문으로 들어가면 다음 방이다. 딸기와 박쥐는 밟아도 된다.
* **수정 동굴**의 용수철을 밟으면 높이 뛴다. 별이 갇힌 방에서는 분홍 종과 같은 높이에서 X를 쏴 봉인을 푼다.
* **별빛 시계탑**부터는 분홍 종을 두 개씩 울려야 한다. 3-4 달빛 종탑에서 hachya가 금방울을 울리면 소리 고리가 두 번 날아온다. 크게 뛰어든 뒤 돌아오는 길도 조심하자.
* **어두운 숲길**에서는 반딧불이 사이로 가지를 건너고 뿌리 아래로 내려가 종을 찾는다. 4-4의 왕박쥐는 급강하한 뒤 메아리 두 발을 날린다.
* **악마성**의 해자와 감옥을 지나 왕좌로 가면 5-4에서 대왕 하늘소를 만난다. 바닥에 붉은 불빛이 늘어서면 곧 돌진한다. 발판으로 피했다가 내려와 반격하자.

다섯 스테이지에 네 방씩 총 20개 방이 있다. 처음 19개 방은 가로 800~1,280픽셀로 이어지고, 마지막 하늘소의 결투장에서는 카메라가 고정된다. 매 스테이지의 마지막 방에서 보스를 만나면 두 사람이 짧게 대화한다. 대사는 자동으로 넘어가며 Enter, Space, Z로도 넘길 수 있다.

상단 화살표는 다음 목표물이 화면 밖에 있을 때 방향을 알려 준다. BELL은 종, STAR는 별, BOSS는 수호자, EXIT는 출구다. 1-4의 여왕벌은 침을 부채꼴로 발사하고, 2-4의 갑옷 기사는 돌진한 뒤 지면을 따라 충격파를 보낸다.

하늘소의 결투장을 제외한 방마다 한 마리씩 숨어 있는 왕관 토끼를 구하면 체력이 가득 차고 약 3초 동안 무적이 된다. 파란 보석은 체력을 하나 회복시킨다. 하늘소를 만나기 전에 보석 57개를 모두 모아 퍼펙트 엔딩에 도전해 보자. 추락하거나 체력을 모두 잃으면 해당 방에서 다시 시작한다.

방을 통과할 때 진행 상황과 보석 수, 구출한 토끼 수를 `PCKID.SAV`에 저장한다. 새 게임도 첫 방을 통과하면 기존 저장을 갱신한다. 직전 저장은 `PCKID.BAK`에 남는다. 시범 플레이와 테스트는 저장을 바꾸지 않는다. 이전 버전에서 하늘소 직전에 저장했다면 3-4 달빛 종탑부터 이어진다.

![바람의 언덕](media/hill.png)
![수정 동굴](media/cave.png)
![별빛 시계탑](media/tower.png)
![달빛 종탑에서 만난 hachya](media/hachya.png)
![어두운 숲길](media/forest.png)
![악마성](media/castle.png)

하늘소는 두 번 뛰며 공중과 지상에서 번갈아 구슬을 던진다. 몸을 낮추면 돌진할 준비를 하는 중이다. 반대편 끝에서 허리에 손을 얹고 멈추는 순간을 노리자.

![악마성 결투장의 하늘소](media/king.png)

## 애드립 음악

사용자가 제공한 `ST0607.zip`의 두 곡은 [원본 VGM](art/music)에 들어 있다. 두 파일의 GD3 태그에 기록된 작곡가는 Ospaggi이며, 제작 도구는 Furnace다.

| 스테이지 | 탐험 | 보스와의 대화 및 전투 |
|---|---|---|
| 바람의 언덕 | ST07 〈~33334~〉 | 여왕벌은 ST07의 9~40마디를 빠르게 편곡한 CHASE |
| 수정 동굴 | ST07의 25~40마디를 느리게 연주하고 메아리 음역을 높인 CAVE | 갑옷 기사는 ST07의 64초부터 |
| 별빛 시계탑 | ST06 〈Serious Advice〉 | hachya는 ST07의 선율과 화음에 ST06의 베이스와 드럼을 더한 MIX |
| 어두운 숲길 | ST06의 9~32마디를 느리게 연주하고 선율을 한 옥타브 내린 FOREST | 왕박쥐는 CHASE 후반부터 |
| 악마성 | MIX 후반부터 | 대왕 하늘소는 ST06의 64초부터 |

`tools/vgm.js`에서 두 원곡과 네 편곡을 각각 OPL 파일로 만든다. 게임은 장면마다 한 파일을 메모리에 올려 YM3812로 보낸다. 타이틀과 엔딩은 `game/music.c`의 내장 악보를 연주한다. 효과음이 끝나면 해당 반주 채널에서 이어질 음을 복구한다. OPL 파일이 없거나 곡을 메모리에 올릴 수 없으면 내장 악보로 전환한다.

## UTF-8 글꼴

한글은 SAMHERO의 `ALL_FONT.16P`를 16×14로 표시하고, 여기에 없는 음절은 DMTD의 조합표와 자소 글꼴로 보완한다. 영문, 숫자, 기호는 DEJAVU의 `ASCII.FNT`에서 8픽셀 너비를 그대로 사용한다. [글꼴 출처와 변환 과정](art/font/README.md)에 세부 내용을 기록했다.

![도움말](media/help.png)

## 다시 빌드하기

소스와 대사는 UTF-8이다. Linux x86-64에서 Open Watcom V2의 16비트 `wcc`와 `wlink`, Node.js 20 이상, ImageMagick 6의 `convert`, 호스트 C99 컴파일러가 필요하다. 글꼴 검사는 Python 3 표준 라이브러리를 사용한다. [Open Watcom V2](https://github.com/open-watcom/open-watcom-v2/releases)의 스냅숏을 풀고 `WATCOM`을 해당 루트로 설정한다. 기본 경로는 `~/.cache/pckid/watcom`이다.

```sh
./build.sh
./tests/check.sh
./run.sh test
```

* `./build.sh`는 리소스 변환, 모든 방의 입력 경로 탐색, DOS 실행 파일 빌드를 수행한다. `./build.sh code`는 C 코드만 빌드한다. 맵이나 물리를 바꾼 뒤에는 전체 빌드를 실행한다.
* `tests/route.sh`는 실제 게임 함수에 매 틱 입력을 넣어 별 19개, 보석 57개, 토끼 19마리, 종 26개와 보스 다섯 명 격파까지 가능한 경로를 찾는다. 성공한 입력만 `DEMO.KEY`에 담는다.
* `./tests/check.sh`는 입력 전체를 재생해 카메라의 이동 경계와 목표 달성 여부를 검사하고 한글·영문 폰트를 확인한다. 변환한 음악의 음표, 드럼, 반복 구간과 보스전 시작 지점도 VGM과 대조한다.
* `./run.sh test`는 별도 폴더에서 화면과 소리 처리를 포함한 DOS 실행 파일을 `PCKID /TEST`로 구동한다. 한 판이 끝나면 `build/check/RESULT.TXT`에 방별 시뮬레이션 횟수, PIT 틱, 갱신이 늦은 횟수와 최종 결과가 기록된다.
* [엔진 사용법](ENGINE.md)과 [그림 생성 기록](art/PROMPTS.md)을 참고한다. 아이템과 로고는 `tools/pack.js`에 있고 악보는 `game/music.c`에 있다.


## 캐릭터 제작 과정

[피시키드 Blender 모델](art/hero/kid.blend)의 관절을 움직여 [동작 12개](art/hero/poses.png)를 렌더링했다. 이 그림과 사용자 원화를 GPT Image에 함께 입력해 [최종 시트](art/hero/sheet.png)를 만들었다. 대기 두 장에 이어 6프레임 달리기, 도약, 낙하, 발사, 피격 순이다. [주인공 생성 기록](art/hero/prompt.md)에 프롬프트를 남겼다.

적도 뼈대를 움직여 만든 [일반 적 포즈](art/foes/enemies-rig.png)를 GPT Image에 전달해 [일반 적 시트](art/foes/enemies.png)를 만들었다.

하늘소는 사용자가 지정한 [20×31픽셀 원화](art/foes/HANULSO.PCX)를 기준으로 [관절 15개짜리 모델](art/foes/king.glb)을 만들었다. 원화와 [여섯 포즈](art/foes/boss-rig.png)를 GPT Image에 함께 입력해 [하늘소 시트](art/foes/boss.png)를 만들었다. 게임은 대기, 도약, 투척, 돌진 준비, 달리기 두 장을 각각 64×74픽셀로 변환해 쓴다. [적 생성 기록](art/foes/prompts.md)에 프롬프트와 GLB 파일을 다시 만드는 방법이 있다.

hachya님의 원화에 있는 W 모자, 안경과 금방울을 살려 [전용 동작 시트](art/foes/hachya.png)를 만들었다. 모자 인사, 웅크리기, 도약, 방울 공격, 달리기 두 장을 56×60픽셀로 변환한다. [생성 기록](art/PROMPTS.md)에 시트와 새 배경의 프롬프트가 있다.

게임을 빌드할 때는 저장된 PNG를 사용한다. Blender 모델을 다시 만들려면 별도 환경에서 다음 명령을 실행한다. 렌더링에는 ImageMagick의 `montage`도 사용한다.

```sh
uv venv --python 3.11 .venv
uv pip install --python .venv/bin/python bpy==4.3.0 numpy==1.26.4
.venv/bin/python tools/hero.py
node tools/foes/build.js
```

아래는 VGA용 공용 팔레트에 맞춘 캐릭터 그림이다. 좌우 반전은 빌드 중에 만들어 별도로 저장한다.

![256색 게임용 캐릭터](media/sprites.png)
