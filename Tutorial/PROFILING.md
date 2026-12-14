# 성능 최적화와 프로파일링

## 실행

`Tutorial/build.cmd`로 빌드한다. 일반 실행은 매 프레임 JSON 한 줄을 콘솔에 표시하고 현재 작업 디렉터리의 `profiles/<session-id>/profile-*.jsonl`에 기록한다. 로그 출력은 별도 스레드에서 수행한다.

```powershell
.\build\AshenShore.exe
.\build\AshenShore.exe --benchmark --quiet-profile --validate-render
.\build\AshenShore.exe --benchmark --tutorial --quiet-profile --validate-render
python tools/analyze_profile.py profiles/<session-id> --output summary.json --assert-clean
python tools/compare_profiles.py before-summary.json after-summary.json
```

- `--benchmark`: 시드 42, 고정 1/60초 시뮬레이션, 20프레임 워밍업 후 120프레임 측정, 숨김 실행 후 종료. 이 모드에만 GPU 완료 대기(glFinish)가 있다.
- `--quiet-profile`: 콘솔만 끄고 파일 프로파일은 유지한다. 동일 조건 비교에 권장한다.
- `--no-profile`: 계측 출력 비활성화. 계측 오버헤드 비교용이다.
- `--no-post`: 후처리 제외 비교용이다.
- `--validate-render`: 프레임 마지막에 OpenGL 오류 검사. 드라이버 호출 비용이 있어 검증할 때 사용한다.
- `--capture-level`, `--capture`: 실제 이미지 검증. 한 메인 루프에서 여러 draw를 실행하므로 같은 frame_id에 렌더 수치가 누적된다. 성능 비교 시나리오로 사용하지 않는다.
- `tools/benchmark.ps1`: 별도 실행 폴더에서 검증·벤치마크를 실행하고 JSON 요약을 만든다.

## 적용 구조

- 16×16 타일 청크, 재질별 정적 VBO, 카메라 영역 밖 청크 제외.
- 모델 부품을 초기화 때 삼각형 메시로 변환해 GPU에 저장. 반복 모델은 인스턴싱으로 처리하고 애니메이션은 버텍스 셰이더가 수행한다.
- 깊이 순서를 유지한 인접 명령 배칭. 다른 메시나 텍스처, 상태 경계에서는 배치를 분리한다. 알파 객체를 재질순으로 무조건 재배열하지 않는다.
- 한글 글리프 페이지 아틀라스, 캐릭터 팔레트 아틀라스, 그림자·단색 도형 공유 텍스처, 미니맵 지형 텍스처 캐시.
- SceneGraph의 하위 트리 경계 합집합·카메라 컬링과 월드 변환 캐시. 정적 배치를 공간 그룹으로 묶는다.
- 후처리 FBO 직접 렌더, 절반 해상도 블룸, uniform 위치 캐시. FBO 불가 시 기존 화면 복사 경로로 fallback하고 이벤트를 기록한다.
- 풍경 스프라이트의 색상과 무채색 버전은 단일 아틀라스에 업로드한다. `scenery_atlas_load`와 `scenery_atlas_upload_bytes`는 시작할 때만 기록한다. 물가 암석과 포말은 기존 지형 패스에서 컬링되는 정적 메시다. `terrain_shore_edges_built`는 지형 생성 시에만 기록한다.
- 집은 `CottageModel`이 지형과 같은 투영식으로 만든 정적 메시다. `cottage_model_load`와 기존 캐시 이벤트로 초기 로딩을 확인하고, `cottage_models_drawn`과 기존 정적 드로우·업로드 지표로 제출 비용을 확인한다. 컬러·무채색 메시를 초기화 때 업로드한다.
- 튜토리얼 충돌은 4단위 공간 격자 사용. 정적 장애물의 Actor 월드 위치·활성 상태를 시뮬레이션 단계마다 갱신한 스냅샷이며 캐릭터 위치의 별도 원본이 아니다.
- 매 프레임 고정 Sleep(8) 제거. GPU 드라이버의 화면 동기화 정책은 강제로 변경하지 않는다.

## AI 분석 규약

JSONL은 한 줄마다 완전한 JSON이며 `schema_version=1`이다. 영어 snake_case 키를 유지한다. 구체적인 계측 이름 목록은 `profile-metrics.json`을 참고한다.

| type | 용도 |
|---|---|
| session | 시나리오, 시드, 해상도, GL 버전, GPU, 빌드 식별자, 논리 CPU 수, GPU 타이머 지원 |
| frame | frame_id, frame_start_ms, frame_ms, frame_interval_ms, warmup, over_budget, cpu_ms, counters |
| gpu_span | 원래 frame_id, name, gpu_ms. 결과가 준비된 뒤 비동기로 기록 |
| startup_span | 초기화·로딩 등 프레임 외 CPU 구간 시간 |
| event | 캐시 적중·생성·실패, 렌더러 오류, fallback, 실행 옵션 |
| session_end | 처리 프레임 수, 유실 기록, 미회수 GPU 결과 수 |

`cpu_ms`/`gpu_ms`는 밀리초, `_bytes`는 바이트, `_calls`/`_count` 및 tested/visible/culled는 횟수다. `scene_mode`는 0=tutorial, 1=level1이며 프레임 중 전환도 기록한다. 여러 패스에서 반복되는 카운터는 고유 객체 수가 아닌 수행 횟수다.

- `frame_ms`: 프레임 시작부터 화면 출력 대기 및 수치 수집까지의 시간. 마지막 JSON 직렬화·큐 삽입 비용은 제외된다.
- `frame_interval_ms`: 연속 프레임 시작 사이의 실제 시간으로 로그 생성 비용도 포함한다. 실제 루프 처리율은 이 값을 사용한다.
- `cpu_ms`의 중첩 구간과 GPU 구간은 inclusive다. 부모와 자식을 더하지 않는다. GPU와 CPU 시간도 서로 겹칠 수 있다.
- GPU 결과는 원래 frame_id로 조인한다. 결과 없음은 0ms가 아니다. 미지원, query pool 부족, 종료 시 미완료는 각각 메타데이터·gpu_spans_skipped·pending_gpu_spans로 확인한다.
- 알려진 작업량 카운터는 매 프레임 0으로 시작한다. 조건부 CPU 구간과 120프레임마다 측정하는 프로세스 메모리는 값이 없을 때 미측정이다.
- draw_calls는 실제 glDrawArrays 및 인스턴싱 제출 수다. 과거 표시 목록 기반 primitive_batches와는 정의가 다르다. submitted_vertices는 인스턴스 수를 곱한 정점 제출량이다.
- P50/P95/P99/최댓값을 평균과 함께 사용한다. 워밍업은 기본 20프레임 제외한다. 16.6667ms 초과는 60 FPS 예산 초과 관측이며 원인을 단정하는 라벨이 아니다.
- 분석기는 OpenGL 오류, 로그 유실, GPU 결과 누락, 프레임 예산 초과를 flags로 표시한다. `--assert-clean`은 GL 오류·로그 유실에 실패한다. 임계 성능은 `--max-frame-p95-ms`, `--max-draw-calls`로 별도 지정한다.

## 주요 관측 지점

입력 디스패치, 전체 시뮬레이션, 씬 갱신, AI 길찾기, 충돌 후보·시야 검사, 전투·획득, 맵 생성, 캐시 로딩·생성, 씬 경계 갱신, 렌더 큐 정렬, 지형·그림자·모델·UI·후처리, VBO 업로드·제출, 표시 대기, 주기적 프로세스 메모리, 프로파일러 GPU 폴링·직렬화·로그 큐를 계측한다.

병목 후보 판단 예: draw_calls와 batch_break_texture가 함께 증가하면 텍스처 배칭을 확인한다. game_update와 collision_candidates_tested가 증가하면 공간 분할을 확인한다. CPU 시간은 안정적인데 GPU postprocess만 증가하면 픽셀 처리 비용을 확인한다. 이는 관측에 따른 조사 방향이며 자동 확정 진단은 아니다.

## 새 기능에 계측 추가

```cpp
Profiler::Scope cpu("inventory_update");
Profiler::Add("inventory_items_tested", items.size());
// GPU 명령을 실제 제출하는 구간에서만 사용. 지연 배치를 끝까지 Flush한 뒤 Scope를 닫는다.
Profiler::GpuScope gpu("particles");
Profiler::Event("asset_stream_failure", "region_12");
```

이름은 수명이 유지되는 문자열 리터럴을 사용한다. Add/Time/Scope/GpuScope는 메인 스레드 API다. Event는 로그 큐가 동기화되지만 frame_id 접근 때문에 작업 스레드에서 직접 호출하지 않는다. 새 비동기 작업은 결과를 메인 스레드로 전달하거나 명시적 job_id/thread_id 기반 계측을 추가한다.

새 시스템은 CPU 실행 시간, 작업량, 캐시 적중/실패, 예상 밖 대기, 오류를 기록한다. 새 GPU 패스는 시간과 제출 횟수·정점/업로드량을 기록한다. `profile-metrics.json`에 이름·단위를 추가하고 동일 조건 벤치마크와 이미지 검증을 남긴다. 개인 데이터·대화 내용은 로그에 넣지 않는다.

## 비용과 한계

로그 큐는 최대 256개 레코드다. 초과 시 렌더 스레드를 I/O로 막지 않고 기록을 버리며 유실 수를 남긴다. 한 세션은 16MiB 파일 4개를 순환하므로 장시간 실행에서는 최근 기록만 남는다. session.json은 별도 보존한다. 세션 폴더 자체는 자동 삭제하지 않는다. stdout 수신기가 느리면 유실이 발생할 수 있으므로 벤치마크에는 quiet 모드를 쓴다.

GPU 타이밍은 결과 준비 여부를 확인한 후 읽으며 일반 프레임을 glFinish로 막지 않는다. 프로세스 메모리는 Working Set/Private Bytes이며 GPU VRAM이나 개별 할당 추적이 아니다. 드라이버 내부 stall, 하드웨어 카운터, OS 스케줄링, 아직 없는 오디오·네트워크 시스템은 자동으로 측정되지 않는다. 앞으로 해당 기능을 추가할 때 위 API로 계측해야 한다.

컬링 경계는 현재 모델에 맞춘 보수적인 범위이며, 새 대형 모델은 경계 정책을 확장해야 한다. 첫 레벨의 지형 충돌/길찾기는 기존 고정 격자다. GPU 배칭에는 VBO·GLSL·인스턴싱을 지원하는 OpenGL 호환 컨텍스트가 필요하다. 미지원 시 조용히 잘못 그리지 않고 초기화 실패를 표시한다.


## 스토리 마을 계측

주민 36명과 확장된 숲의 시뮬레이션은 `village_simulation`, 경로 탐색은 `npc_pathfinding`으로 분리한다. `npc_path_requests`, `npc_path_cells_visited`, `npc_path_failures`, `npc_entities_tested`, `npc_frozen`, `village_monsters_tested`는 매 프레임 0에서 시작한다. 초기 탐색 격자·이동 간선 검증은 `village_initialize`, 거래는 `village_trade`에 포함된다. 이벤트와 테스트 흐름은 `Docs/VILLAGE_TEST.md`를 참고한다.

마을의 기본 140프레임 벤치마크는 초기 일상 화면 비교다. F3 사건의 집단 경로 변경은 이 짧은 실행에 포함되지 않으므로 실제 플레이 로그에서 `village_story_phase`와 경로 탐색 스파이크를 함께 확인한다. 캡처 모드의 대피 가속 갱신은 동작·이미지 검증용이며 실제 1프레임 성능으로 해석하지 않는다.


## 로컬 상태 모니터링

일반 게임 실행은 500ms 간격으로 `Monitor/server.py`에 JSON 스냅샷을 전송한다. `--no-monitor`로 끌 수 있다. 벤치마크와 캡처는 기본 비활성화이며 벤치마크에 `--monitor`를 추가하면 비용을 비교할 수 있다.

`monitor_collect`는 Actor 상태 복사와 메시지 준비의 inclusive CPU 시간이다. 그 안의 `monitor_serialize_enqueue`는 UTF-8 JSON 직렬화와 최신 메시지 슬롯 갱신 비용이다. `monitor_snapshot_bytes`, `monitor_snapshots_built`는 해당 프레임의 제출량이다. `monitor_sent_total`/`monitor_failed_total`/`monitor_replaced_total`은 세션 누적 전송 성공/실패/미전송 메시지 교체 횟수로 매 프레임 델타가 아니다. 조건부 지표가 없는 프레임은 0회 제출이다.

HTTP 전송은 전용 스레드에서 수행한다. 미전송 슬롯은 1개이며 밀리면 최신 스냅샷으로 교체한다. 서버를 실행하지 않아도 게임은 계속 진행하며 다음 제출 때 재시도한다. 네트워크 전송 시간은 CPU Scope에 포함되지 않는다. 자세한 JSON 계약과 월드 활성 상태 해석은 `Monitor/README.md`를 따른다.


## 첫 장과 그림 수첩 계측

`journey_update`/`journey_interaction`/`journey_record`는 목표 갱신·대화·기록의 CPU 구간이다. `journey_stage_changed`의 0~11 값은 첫 장 단계, `journey_page_unlocked`의 0~2 값은 호수/꽃길/정지 숲이다.

`journal_art_load`는 시작 시 내장 PNG 디코딩과 GPU 업로드 시간이다. `journal_art_loaded`에는 페이지와 원본 크기가 기록되며 실패는 `journal_art_load_failed`로 구분한다. 세 장은 1536×1024 RGBA로 디코딩되어 약 18MiB의 텍스처 데이터가 상주한다(드라이버 내부 메모리는 제외). 파일 I/O·생성 서비스 호출은 게임 프레임마다 수행하지 않는다.

`journal_ui_cpu`/GPU `journal_ui`는 수첩 표시, `journal_art_submit`는 이미지 제출이다. 이들은 기존 UI 구간에 포함되므로 합산하지 않는다. `journal_images_drawn`, `journal_open`, `journal_pages_unlocked`, `journey_stage`는 매 프레임 0에서 시작하고 해당 프레임 값을 기록한다. 수첩 중 마을 시뮬레이션은 정지하며 모니터 JSON도 정지로 보고한다.

`--capture-story --quiet-profile --validate-render`는 실제 목표 순서로 첫 장을 진행하고 잠긴 페이지·세 그림·빵 대사·대피·완료·1000×720 수첩을 캡처한다. 여러 draw와 가속 시뮬레이션이 한 프레임에 포함되므로 성능 수치로 비교하지 않는다.


## 다섯 마을 계측 (2026-10-21)

현재 주민100명·몬스터100개가 확장 월드에서 시뮬레이션된다. `npc_pathfinding`은 전처리된 간선 위의 A* 탐색이다. 방문 셀·실패·요청 수는 기존 키를 유지한다. 화면 밖 Actor도 순회와 소문 시뮬레이션을 계속하며 렌더는 SceneGraph 공간 컬링·배칭을 사용한다.

`monster_spawn_select`는 유효 재생성 후보 탐색, `monster_spawn_candidates`는 검사 후보 수, `monster_respawns`는 해당 프레임 재생성 수, `monster_respawn_retries`는 후보 없음 재시도 수다. 초기 배치도 같은 탐색 Scope에 포함되고 프레임 시작 전 초기화 구간과 정상 프레임을 구분한다. 한 프레임 최대4개, 드롭 풀 최대128개이며 `loot_pool_full`은 드롭 생략 횟수다.

`rumor_contacts_tested`는 위치/소식 비교 횟수다. `rumor_contact`는 지식이 실제로 달라진 순회자 도착/현지 소식판 교환 CPU 구간, `rumor_deliveries`는 새로운 마을 소문 도착 건수다. `rumor_delivered` 이벤트는 `village=N;rumor=N;carrier=ActorId`이며 메시지 본문이나 개인정보를 기록하지 않는다. `village_atmosphere`는0.5초 간격 분위기 집계 CPU다. 각 Scope는 inclusive라 village_simulation과 합산하지 않는다.

`--benchmark --tutorial`은 기존 초기 마을과 비교한다. `--benchmark-region --quiet-profile --validate-render`는60초 순회를 준비한 뒤 숲길에서140프레임을 기록한다. 준비 갱신은 프레임 시작 전 구간이므로 정상 프레임 평균에 포함되지 않는다. `--capture-region`의 여러 뷰·가속 갱신은 성능 비교로 해석하지 않는다.


## 스토리 v2 · 동료와 실제 대피 (2026-11-02)

현재 서장은0~17단계다. `journey_stage_changed` detail은 v2 영문 단계 키이며 이전 0~11 숫자와 구분한다. `contract_reward_claimed`는 완료 의뢰 수와 보수, `companion_support_cast`는 대상 Actor, `npc_rescued`는 집결한 Actor다.

`companion_update`는 동료 위치/반응/자동 지원, 그 안의 `companion_support_select`는 재사용 대기 완료 후에만 대상/시야를 탐색한다. `companion_candidates_tested`, `companion_line_of_sight_samples`, `companion_spells_cast`로 작업량과 발동을 확인한다. `companion_render_submit`는 캐시한 여우 메시·광휘·연결선 제출이며 `companion_models_drawn`은 모델 제출 횟수다. 새 여우/용병 장비는 기존 AssetCache/정적 메시 경로를 사용한다.

`npc_escort_update`는 안내 대상만 경로를 0.8초 간격으로 갱신하고, `npc_rescues_completed`는 실제 집결 완료 횟수다. `desaturation_overlay_rebuild`는 반경이 0.25m 경계를 넘을 때만 작은 국소 지형 오버레이를 다시 만들고 `desaturation_overlay_tiles`에작업량을 기록한다. 나머지 대규모 지형 캐시를 재생성하지 않는다. `contract_rewards_claimed`는 실제 보수 지급 횟수다. 새 counter는 프레임마다 0에서 시작하며 Scope는 inclusive다.

정상 비교는 수정 전/후 동일한 `--benchmark --tutorial --quiet-profile --validate-render`, 시드42·1280×800·후처리 켬·모니터 끔에서 진행한다. 급속 확산/대피/전투는 짧은 초기 화면 벤치마크에 모두 포함되지 않으므로 가속 캡처와 실제 플레이 로그의 해당 구간을 함께 확인한다.

`--benchmark --tutorial --benchmark-rapid --quiet-profile --validate-render`는 2초 진행한 국소 급속 확산에서140프레임을 측정한다. `story_contracts_completed`, `story_family_rescued`, `companion_wary`, `desaturation_radius_m`는 프레임별 현재 값이다. `--story-monitor-test`는 실제 상호작용 시나리오를 진행하며18개 체크포인트를 모니터에 보낸다.


## GLFW 창 백엔드 (2026-11-11)

`window_backend=glfw` 이벤트가 현재 백엔드를 식별한다. `input_dispatch`는 `glfwPollEvents`와 콜백, `present_wait`는 `glfwSwapBuffers`를 포함한다. 일반 실행에서 최소화하면 이벤트를 기다리며 렌더링을 쉬고, 복원 시 대기 시간을 게임 시간에 합산하지 않는다. 벤치마크의 숨김 창은 기존처럼 고정 시간 간격으로 시뮬레이션과 렌더링을 진행한다. 스왑 간격을 강제로 변경하지 않는다.

## 스토리 v3

journey_update, journey_stage_changed, crystal_physical_hit, crystal_magic_resisted로 진행과 결정 전투를 관측한다. journal_capture(ms), journal_capture_bytes(bytes)는 P를 누를 때만 발생하는 GPU 읽기/텍스처 업로드다. 캡처는 여섯 장을 메모리에 유지하며 현장 재기록 때 같은 텍스처를 갱신한다. --capture-story는 렌더 검증 전용이고 반복 draw가 한 frame_id에 누적되므로 성능 표본으로 쓰지 않는다. v3 실베르 재해 벤치마크는 위치가 바뀌었으므로 v2 재해 수치와 직접 비교하지 않는다.

## 아트·생활 v4

초기 character_sheet_loaded/painted_materials_loaded/settlement_art_loaded 이벤트는 CPU 소요 시간과 업로드량·변형 수를 제공합니다. 프레임의 npc_schedule_update, npc_schedule_decisions, npc_schedule_blocked_goals, npc_distance_walked_m으로 일정 비용과 실제 이동량을 비교합니다. regional_buildings_drawn, regional_props_drawn, character_sprites_drawn을 실제 DrawStats/GPU 시간과 함께 읽습니다. --capture-region의 여러 draw 누적은 성능 비교 표본으로 사용하지 않습니다. 동일 카메라·시드·해상도에서 --benchmark --tutorial --quiet-profile --validate-render를 비교합니다. 시작 구역의 인접물과 NPC 일정이 바뀌어 워크로드가 늘었음을 함께 기록합니다.

## 플레이 표현 v6 (2026-12-01)

NPC65명과 기존 씬그래프·배칭을 유지한다. character_sheet_load에서 연결 실루엣 추출·칸 격리·발 접점을 준비하며 character_sheet_loaded의 isolated_foot_pivots=1과 upload_bytes를 확인한다. 프레임마다 픽셀 처리를 하지 않는다.

dialogue_advance(ms), monster_sprite_submit(ms)는 UI 전환과 마물 제출 CPU 구간이다. dialogue_pages_advanced, sword_attack_sprites_drawn, monster_sprites_drawn, minimap_objective_markers는 프레임별 수행 횟수다. 캐릭터 전체 제출은 기존 character_sprites_drawn에도 포함되므로 합산하지 않는다.

journal_illustrations_loaded는 여섯 삽화의 시작 업로드량이다. v6의 P 기록은 framebuffer를 읽지 않으므로 위 v3 journal_capture/journal_capture_bytes 경로는 제거되었다. journal_art_submit와 journal_images_drawn은 유지한다. captures 폴더의 BMP를 만드는 검증용 glReadPixels와 실제 플레이의 기록 동작은 구분한다.

비교 조건과 측정 결과는 Docs/PLAY_VISUALS_V6.md에 기록한다.

## 자연스러운 이동·지형 전이 v7

companion_flight_motion(ms)는 companion_update의 하위 구간이다. companion_follow_error_m(m), companion_speed_mps(m/s), companion_reanchors(count)는 실제 추종과 불연속 위치 복구를 관측한다. npc_path_smoothing(ms)는 npc_pathfinding의 하위 구간이며 npc_path_smoothing_samples(count)는 충돌 질의 작업량이다.

terrain_blend_tiles_built(count)는 초기 지형 생성 시 제출된 혼합 타일 횟수다. 매 프레임 혼합 메시를 재생성하지 않으며 기존 terrain 구간·청크 컬링·드로우콜·정점 제출량으로 비용을 확인한다. 부모 구간과 하위 구간은 합산하지 않는다. --capture-natural의 여러 갱신/캡처는 성능 비교용이 아니며 실제360개 상태는 flight-motion.csv에 남긴다. 최종 동일 조건 측정과 증가 비용은 Docs/NATURAL_MOTION_V7.md를 참고한다.


## v8 스프라이트와 현장 조사

`quarterview_sprite_load`는 내장 베이크 시트 로딩 CPU ms다. `quarterview_sprite_loaded`에 resource/camera_elevation_deg/fixed_root/upload_bytes를 기록하며 `quarterview_sprite_failed`는 로딩 실패다. `journey_site_inspected`는 현재 영문 단계 키를 기록한다. 오프라인 베이크는 런타임 프로파일에 포함하지 않는다. 재현 가능한 v7/v8 시작 구간3회 비교는 Docs/FORWARD_JOURNEY_V8.md와 outputs/ForwardJourneyV8/perf에 보관한다.


## v9 일러스트 아트

painted_world_load는 초기 공유 아틀라스 로딩 CPU ms, painted_world_atlas_loaded는 atlas/upload_bytes 이벤트, painted_art_failed는 내장 아트 디코딩 실패다. wildlife_sprites_drawn은 야생 동물 스프라이트 제출 횟수다. 기존 quarterview_sprite_load와 terrain/cache/characters/GPU/draw_calls 계측을 유지한다. 아트 원본 생성/패킹은 오프라인이며 게임 프레임 비용에 포함하지 않는다. 실제 화면 검증과 동일 시작 구간3회 비교는 Docs/ART_RESTORE_V9.md 및 outputs/ArtRestoreV9에 기록한다.


## v11 정렬과 미세 질감

quarterview_sprite_loaded의 registration=stable_v11은 고정 체형/머리 중심/발 접점의 인물 자원을 뜻한다. native_v10은 화/몬스터/야생 동물의 기존 시트다. 오프라인 정렬 비용은 런타임에 발생하지 않는다. 후처리 안료 질감은 기존 GPU postprocess에 포함하며 UI는 이후에 그려진다. 대화 페이지와 UI는 기존 dialogue_advance/ui_cpu/ui 및 드로우콜로 비교한다. 검증과 동일 조건 전후 비교는 Docs/VISUAL_POLISH_V11.md를 따른다.


## v12 NPC 건물 가림 회피

npc_occlusion_queries는 NPC 배치/탐색/이동의 가림 검사 수, npc_occlusion_candidates는 투영된 경계가 겹쳐 알파를 검사한 건물 후보 수다. npc_visible_homes에는 시작 때 재배치한 주민 수, npc_visible_home_failed에는 실패한 NPC id를 기록한다. 알파 마스크는 settlement_art_load 초기화에서만 만들며 navigation 생성은 village_initialize에 포함된다. NPC 길찾기는 npc_pathfinding과 기존 경로 요청/노드 수를 함께 확인한다. 최종 전후 측정은 Docs/MOTION_PLACEMENT_V12.md를 따른다.

npc_visibility_prepare는 GL과 분리된 건물 알파/투영 경계 초기 준비 CPU 구간이다. 건물 Actor의 활성/위치 스냅샷 갱신은 기존 collision_grid_rebuild에 포함된다. 경로 샘플마다 Actor/부모 변환을 재조회하지 않는다.


## v13 플레이어 분리 파츠

player_puppet_load는 초기 로딩 CPU 구간이며 loaded/load_failed 이벤트를 기록한다. player_puppet_submit은 런타임 파츠 제출 CPU 구간이다. player_puppet_parts는 실제 제출 파츠 수(탈색2패스 포함), player_walk_poses/player_run_poses는 상체 모드 제출 수다. player_run_weight는0~1, player_left/right_foot_forward는 몸 기준 m, player_left/right_foot_lift는 elevation px다. 같은 아틀라스의 인접 쿼드는 기존 배칭을 사용한다. 기존 world/characters/render_total GPU와 draw_calls/submitted_vertices/초기 upload_bytes로 비용을 확인한다. 캡처의 발 CSV는 동작 검증용이며 성능 비교는 Docs/STRIDE_BACKGROUND_V13.md를 따른다.

## 전신 스프라이트 v14

v13 파츠 지표를 폐기하고 player_fullbody_submit(ms), player_walk_sprites/player_run_sprites/player_idle_sprites(count), player_sprite_frame(0~3, idle4), player_support_foot(0=idle/flight,1=left,2=right)를 기록한다. support와 sprite-motion-trace.csv는 선택된 원화의 의미이며 물리 발 위치 측정값이 아니다.

## 회화풍 아트 v15

painterly_art_loaded 이벤트는 새 자원의 로딩 시도 완료 시 아트 버전·기존 레이아웃·전신 프레임 정책을 기록한다. quarterview_sprite_loaded의 registration=painterly_v15 및 기존 upload_bytes/로딩 CPU 구간을 사용한다. 바닥 캐시 키는 painterly-ground-v15이며 이전 재질 캐시를 재사용하지 않는다. 아틀라스 해상도·컬러/무채색 텍스처 수는 동일하다. 프레임마다 이미지 디코딩·생성 작업을 추가하지 않았다. 월드 후처리/수면은 기존 패스에서 동작한다. 전후 수치는 Docs/PAINTERLY_GRAPHICS_V15.md와 outputs/PainterlyV15의 요약/원본 JSONL을 참고한다.

## 카툰 3D 아트 v16

cartoon3d_art_loaded 이벤트의 version=16, full_body=1, prerendered_cartoon3d=1로 아트 표현을 구분한다. quarterview_sprite_loaded의 registration=cartoon3d_v16 및 기존 로딩 CPU/업로드량/프레임 제출 구간을 사용한다. 재질 캐시 키는 cartoon3d-ground-v16이다. 아틀라스 해상도·컬러/무채색 텍스처 수·렌더 패스 수는 동일하며 원화 생성·알파 분리/등록은 오프라인 작업이다. 프레임별 셰이더/캐릭터/지형/render_total GPU와 draw_calls를 동일 장면에서 비교한다. 측정 방법과 결과는 Docs/CARTOON3D_GRAPHICS_V16.md, 원본은 outputs/Cartoon3DV16에 보관한다.

일반 시작의 `monitor_window_launch` 이벤트는 Chrome 모니터를 시작하는 보조 프로세스의 생성 여부를 기록한다. 실제 JSON 전송은 기존 `monitor_sent_total`로 확인한다.

## 쿼터뷰 깊이 v17

depth_art_loaded는 아트 버전을 표시한다. 지형은 depth-ground-v17 캐시를 사용한다. 석벽 단면과 정점 명암은 terrain_chunk_build에서 생성한다. 기존 terrain 및 render_total GPU 구간과 draw_calls를 사용해 비용을 비교한다. 측정은 Docs/DEPTH_GRAPHICS_V17.md에 기록한다.


## 현장 조사와 숲 미술 v18

`journey_site_inspected`는 조사 직전 단계 키를 저장한다. `forest_art_loaded`는 아트 정책과 캐릭터 셀의 논리 해상도를 기록한다. 스프라이트의 픽셀 변환과 풀밭 경계 혼합은 오프라인에서 수행하며 월드 UV 조정은 지형 청크 생성 때 적용한다. 지면은 `forest-ground-v18-seamless` 캐시를 사용한다. 비교 결과는 Docs/FOREST_CHRONICLE_V18.md에 기록한다.

v19 캐릭터의 색 정리는 시작 시 `quarterview_sprite_load` 안에서 수행하며, `quarterview_sprite_loaded`의 `registration=soft_pixel_v19`로 구분한다. 기존 아틀라스 크기와 렌더 패스 수를 유지하며 색상/무채색 텍스처에 동일한 윤곽을 사용한다.

v20 주민 아틀라스 두 장은 `quarterview_sprite_loaded`의 `registration=resident_art_v20`으로 기록한다. 시트 규격과 기존 컬러·무채색 텍스처 경로를 사용한다.

Release x64 빌드와 320개 프레임의 경계·발 기준점 검사, 다섯 마을·이동·스토리 렌더 검사를 통과했다. 시드 42와 1280×800의 동일 시작 장면에서 각 120프레임을 한 번 측정했다. 평균 드로우콜은 144.08회로 같았고, GPU 시간은 3.05ms에서 3.19ms로, 전체 프레임 시간은 16.41ms에서 15.84ms로 바뀌었다. 로그는 outputs/ResidentArtV20에 보관한다.
