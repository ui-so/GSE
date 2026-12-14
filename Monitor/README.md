# 로컬 월드 모니터링

## 실행

필요 환경: Windows x64, Python 3.10 이상(`python` 명령), Google Chrome. Python 표준 라이브러리만 사용하며 패키지 설치나 외부 CDN은 필요 없다.

1. `Tutorial/build.cmd`로 게임을 빌드한다.
2. `Tutorial/build/AshenShore.exe`를 실행하면 로컬 서버와 별도의 Chrome 창이 함께 열린다. `Monitor/start.cmd`도 같은 용도로 사용할 수 있다.
3. 브라우저 주소: `http://127.0.0.1:8765/`.

서버만 실행하려면 `python Monitor/server.py`. 기존 게임에 연결하려면 `Monitor/start.cmd -NoGame`. 브라우저도 열지 않으려면 `-NoBrowser`를 추가한다. 이미 같은 서버가 있으면 재사용한다. 서버가 없는 상태로 게임을 먼저 실행해도 나중에 서버를 시작하면 다시 연결된다. 실행 스크립트는 브라우저를 통한 실제 프로젝트 통합이나 외부 배포를 하지 않는다.

Chrome은 PATH, 일반 설치 경로, Windows App Paths에서 자동으로 찾고 `--new-window`로 기존 창과 별도로 연다. Chrome의 일반 사용자 프로필을 사용하며 기본 브라우저 설정을 변경하지 않는다. 별도 설치 위치는 `Monitor/start.cmd -ChromePath "D:\Apps\Chrome\chrome.exe"`처럼 지정한다. Chrome을 찾지 못하면 오류를 표시하며 `-NoBrowser`로 서버·게임만 실행할 수 있다. Chrome 창을 닫아도 서버와 게임은 계속 실행된다.

게임 F3으로 마을 사건을 진행하고 F1으로 사냥터를 전환한다. NPC 이름 검색, 월드·상태 필터, 원본 JSON 열기를 제공한다. Esc 일시정지나 게임 창의 포커스 상실도 시뮬레이션 중지로 표시한다. 서버는 게임과 별도 프로세스로 유지된다. 직접 실행한 서버는 Ctrl+C로 종료한다. 스크립트로 시작한 서버 PID는 `.runtime/server.pid`에 남으며 작업 관리자에서 해당 Python 프로세스를 종료할 수 있다.

게임만 실행하려면 `AshenShore.exe --no-monitor`를 사용한다. `--no-monitor-window`는 JSON 송신을 유지하면서 Chrome 자동 실행만 끈다. 자동 실행은 프로젝트 안의 `Monitor` 폴더를 사용한다.

## 표시와 집계

- 현재 마을: 주민 36명, 전투 몬스터 18마리, 관찰용 야생동물 15마리. 사냥터 수는 실제 생성 결과를 전달한다.
- NPC: 한글 이름, Actor ID, 위치, 대기/이동/대화/정지/비활성 상태, 사건 반응, 서비스, 이야기 기록 여부.
- 마을: 일상/징후/대피/정지 단계. 월드: 현재 플레이 월드, 시뮬레이션 갱신 여부.
- `npc_active`는 활성 Actor 수로, 죽음의 의미를 갖는 탈색 NPC도 Actor 자체가 활성 상태면 포함한다. 정지 상태는 별도 행에서 구분한다.
- `monster_alive`는 살아 있고 활성 상태인 전투 몹, `monster_total`은 현재 월드에 생성된 전체 전투 몹이다. 야생동물은 별도 집계한다.
- 마지막 수신 후 5초가 지나면 오래된 세션으로 표시한다. 상단 합계는 최근 수신 세션만 포함한다. 아래 카드·목록에는 마지막 관측값을 최대 10분간 남긴다.
- 비활성 월드는 마지막 게임 상태를 주기적으로 다시 보고하지만 시뮬레이션은 진행되지 않는다. 수신 중과 시뮬레이션 중은 다른 개념이다.
- 현재 실제 마을은 잿빛 여울 한 곳이다. 임의의 마을을 더 만든 것으로 표시하지 않는다. 여러 프로젝트/세션의 메시지를 함께 수신·구분할 수 있다.

## 구조와 JSON 계약 v1

`게임 메인 스레드에서 상태 복사 → 최신 메시지 슬롯 → 전용 HTTP 스레드 → 로컬 Python 수신기 → HTML의 GET 폴링`.

게임은 500ms마다 `POST /api/snapshots`에 UTF-8 `Content-Type: application/json`으로 전체 스냅샷을 보낸다. 브라우저는 500ms마다 `GET /api/state`를 받아 표시한다. WebSocket이나 게임 서버 통합은 전제하지 않는다. 통신 장애가 게임 프레임을 기다리게 하지 않으며, 적체 시 중간 메시지를 버리고 최신 상태를 우선한다.

[example.json](example.json)은 실제 C++ 송신 메시지에서 만든 예제다.

| 필드 | 의미 |
|---|---|
| schema_version / type | 1 / world_snapshot |
| project_id | 송신 프로젝트 식별자. 현재 gse |
| session_id | 실행 인스턴스. 현재 프로세스 ID와 시작 시점 조합 |
| sequence | 세션 내 증가하는 순번. 같은/이전 순번은 HTTP 409 |
| active_world_id / paused | 플레이 중인 월드와 명시적 일시정지 |
| worlds[] | 현재 송신자가 관측하는 전체 월드 목록. 다음 메시지가 이전 목록을 대체 |
| world_id / village_id | 프로젝트·세션 내 월드와 마을 식별자. 사냥터의 village_id는 빈 문자열 |
| kind / name / phase / simulated | 영역 종류, 표시명, 단계, 실제 시뮬레이션 활성 여부 |
| counts | npc_total, npc_active, monster_alive, monster_total, wildlife |
| npcs[] | entity_id, name, state, behavior, reaction, service, active, recorded, position{x,y} |

NPC의 완전한 관측 키는 `(project_id, session_id, world_id, entity_id)`다. Actor ID는 월드 재생성 시 바뀔 수 있어 영속 인물 ID로 사용하지 않는다. 한 v1 world 항목은 하나의 관측 영역을 나타내며 현재 마을은 해당 영역의 village_id를 함께 보낸다. 다중 마을을 품는 월드 등 최종 통합 계층은 미정이므로 필요 시 다음 스키마 버전으로 확장한다.

`GET /api/state` 응답은 `application=gse-monitor`, `schema_version=1`, `sessions[]`를 포함한다. 각 세션에는 `received_at`(서버 UTC 시각), `age_ms`, `stale`, 원문 `snapshot`이 있다. 수신 시각은 송신 시각이 아니며 전송 지연 측정값으로 쓰지 않는다.

수신기는 버전·필수 필드·중복 ID·수치 범위·카운트 일치를 검증한다. 정상 수신 202, 잘못된 메시지 400, 오래된 순번 409, 크기 초과 413, 잘못된 Content-Type 415, 세션 용량 초과 503이다. 요청 최대 2MiB, 세션 32개, 월드 64개/메시지, NPC 5,000명/영역이다. 127.0.0.1에만 바인딩하고 다른 Origin/Host는 거부한다. 로컬 개발용으로 사용자 인증·원격 접속·장기 저장은 제공하지 않는다.

## 향후 통합 경계

최종 목표는 프로젝트들을 통합해 월드 사이를 이동하는 것이다. 통합 방식은 학기 종료 후 결정될 수 있으므로 이번에는 관측 DTO와 전송기를 게임 규칙에서 분리했다. 다른 프로젝트는 같은 JSON 계약을 구현하는 어댑터로 참여할 수 있다. 현재 F1은 기존 두 레벨의 전환이며 플레이어 상태 이관·네트워크 동기화·저장 병합을 구현했다는 뜻은 아니다.

## 검증과 진단

```
python Monitor/test_monitor.py
python Monitor/test_monitor.py --integration Tutorial/build/AshenShore.exe ../outputs/Monitoring
python Monitor/test_monitor.py --reconnect Tutorial/build/AshenShore.exe ../outputs/Monitoring
Tutorial/build/AshenShore.exe --self-test
```

통합 검사는 8765 포트를 임시 사용하므로 실행 중인 모니터 서버를 먼저 종료한다. 실제 게임 모듈로 4개 사건 단계와 월드 전환을 재현해 수신 JSON의 주민·몹·야생동물 수를 검사한다. `--monitor-test`는 이 검사용으로 약 6초 송신 후 종료한다.

일반 실행은 기본 모니터링 활성화, `--no-monitor`는 비활성화다. 벤치마크와 캡처는 기본 비활성화이며 `--benchmark --monitor`로 계측 비용을 비교할 수 있다. `monitor_collect`, `monitor_serialize_enqueue`, `monitor_snapshot_bytes`, 전송 성공/실패/교체 누적값은 기존 JSONL 프로파일에 기록한다. 전송 실패가 증가하면 서버 실행 여부와 포트 8765를 확인한다.

실제 검증 결과: [MONITOR_VALIDATION.md](../Docs/MONITOR_VALIDATION.md).


## 다섯 마을 확장 (2026-10-21)

현재 확장 월드는 마을5곳(각 소속 주민20명)과 숲길(몬스터100개), 기존 별도 F1 사냥터를 총7개 관측 구역으로 보고한다. `worlds`는 이 구역 목록이며7개의 독립 플레이 월드를 뜻하지 않는다. 게임의 현재 위치가 `active_world_id`가 된다. 확장 지형의6개 구역은 함께 시뮬레이션하고 F1 레벨은 별도다.

v1 기존 키를 유지하며 다음 선택 필드를 추가한다.

- `counts.npc_present`: 실제 해당 마을 안의 NPC 수(방문자 포함). `npc_total`은 소속 인구다.
- `counts.respawns_total`: 숲길에서 세션 중 재생성한 몬스터 누적 수.
- `atmosphere`: 마을에만 제공한다. `mood`는 calm/alert/anxious/mourning. `calm/fear/trust/hope`는 각각0~100. `walking/idle/talking/frozen`은 소속 주민의 상태 집계다.
- `atmosphere.known_rumor_mask`: 0~15 비트마스크. 비트0 짐승,1 탈색 경고,2 대피,3 정지. `deliveries`에는 새 소식별 `carrier`(Actor 문자열), `rumor`(0~3), `simulation_seconds`, `x/y` 도착 증거가 들어간다.
- NPC `home_village/current_village/destination`, `courier`(boolean), `rumor_mask`(0~15): 소속·현재 구역·목적지·순회자·소지 소식. 목적지가 없으면 빈 문자열이다.

분위기 계산식·기준 이동 시간은 `Docs/REGIONAL_WORLD.md`에 있다. 소문은 실제 NPC가 광장에 도착해야 다른 마을의 소식판에 반영되며, 분위기 및 소식은 저장되지 않는다. JSON 확장 필드가 없는 이전 v1 발신기도 계속 수신한다.


## 스토리 v2 진행 관측 (2026-11-02)

기존 JSON v1 계약을 유지하며 최상위 선택 필드 `story`를 추가한다. `version=2`, `stage`는안정적인 영문 단계 키, `step/steps`는0~17/17, `objective`는한국어 목표다. `contracts_completed`, `contract_kills`(0~2), `reward_coins`, `carrying_supplies`(boolean), `family_rescued`(0~2), `repeatable_contract`(boolean)을 보고한다.

`companion_state`는playful/wary(동료의 실제 현재 반응), `disaster_kind`는none/ordinary_signs/rapid(잿빛 여울 사건의 종류)다. 다른 마을로 이동하면 동료는다시 편안해져도 잿빛 여울의 사건 이력은rapid로남는다. 이는원격 마을이 물리적으로 탈색됐음을 뜻하지 않는다. 마을 phase 키는기존 daily/warning/evacuation/stillness를유지하며 UI에서일반 징후/급속 탈색의 긴급 대피를구분한다.

`story`가없는 기존 v1 발신기도 수신한다. 자세한 단계와 수치는`Docs/STORY_V2_PLAYTHROUGH.md`를참고한다.

## 스토리 v3

게임의 story.version=3 메시지는 35단계, journal_pages(0~6), clusters_remaining(0~3), core_health(0~96), hwi_fade(0~1), people_unlocked, ending을 제공합니다. 실베르(stone_spring)가 국소 사건 지역이며 기존 영문 마을 ID는 호환성을 위해 유지합니다. 가족 구조는 이번 서사에서 미엘1명이고 완전 탈색한 에르나는 구조 인원에 넣지 않습니다. v2 메시지 수신도 유지합니다. `python Monitor/test_monitor.py --story-integration Tutorial/build/AshenShore.exe outputs/StoryV3/monitor`로 실제 게임의 처음부터 엔딩까지 JSON 수신을 검증합니다.

## 주민 생활 v4

NPC의 occupation, biography, routine(0~8), schedule_visit, walking_speed_mps, facing(0~3), goal 좌표를 수신합니다. HTML에서 직업·속도·일정 번호를 확인하고 이름 위에 커서를 올리면 성향을 볼 수 있습니다. 새 마을 표기는 리운드·청파도·녹엽·아르덴·베르겐이며 기존 영문 ID는 유지합니다. 스토리 v3의 녹엽 사건은 stone_spring에만 물리적으로 적용됩니다.

## 주민65명 v5

현재 마을당13명, 전체65명의 실제 NPC를 수신합니다. 퀘스트 인물의 위치는 고정이고 일반 이동 속도는 v4의75%입니다. 기존 인물 ID를 보존하는 미배치 데이터 슬롯은 JSON 인원에 포함하지 않습니다. --story-integration 검증은 마을별13명과 마렌·리네·테오·엘리안·바르크·로한·노아의 고정 좌표를 함께 확인합니다.


### v8 확장 여정

v3 서사를 유지하면서 `story.steps=51`로 확장했다. 서버는 기존35단계와 신규51단계 v3 스냅샷을 함께 수신하고 범위를 벗어난 step을 거부한다. NPC facing은0~7의8방향을 허용한다. 정상 최종 상태는 의뢰7건, 보상45닢, 기록6개, 구조1명이다. UI 진행률은 수신한 step/steps를 사용한다. 배치 변경과 탐색 내용은 ../Docs/FORWARD_JOURNEY_V8.md를 참고한다.


v18부터 게임은 `story.steps=56`을 보낸다. 서버는 v3의 35·51·56단계 스냅샷을 모두 받는다. 기본 모니터는 기존과 같이 8765 포트를 사용하며, 스토리 통합 검사는 실행 중인 모니터와 충돌하지 않도록 별도의 로컬 포트에서 진행한다.
