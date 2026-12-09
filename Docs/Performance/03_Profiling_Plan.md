# 프로파일링 계획과 최적화 후보 우선순위

> 아래 수치는 이전 개발 작업본에서 수집한 참고 기록입니다. 이번 공개 후보 또는 Shipping 빌드의 성능으로 해석할 수 없습니다.

## P3-9 정정 — 2026-11-17

기준 HEAD `001a08241ecd01dfa1ef565f11c7791eaf73eaeb`. 아래는 당시의 P3 개발 기록이다. 현재 구현과 검증 상태는 기준 체크포인트에서 확인할 수 있다. 소스 경로는 `Source/DontMelt/` 기준이며 빌드·PIE·Steam·에셋 검증은 미실행이다.

30/45/60NPC는 목표이며 실제 배율·스폰 수와60NPC 성능은 미검증이다. 현재 NPC 이동 발소리 정책과 플레이어 발소리 경로는 [Gameplay Audio](../Technical/GameplayAudio.md)에 정리했다. 모든 측정은 계획이며 이번에 실행하지 않았다.

[NPC 성능 분석](01_NPC_Performance_Analysis.md)과 [비용 관리 설계](02_Cost_Design.md)에서 정리한 후보를 실제 수치로 확인하기 위한 측정 조건, 시나리오, 진행 원칙이다.

## 고정할 측정 조건

| 항목 | 기록 값 |
|---|---|
| 코드 버전 | Git 커밋 SHA, 빌드 구성(Development / Shipping) |
| 실행 환경 | CPU·GPU·RAM·OS·드라이버 |
| 렌더링 | 해상도, 스크린 퍼센티지, VSync, Frame Limit, 그래픽 설정 |
| 네트워크 | PIE / 패키지, 호스트 PC, 연결 방식, RTT, 손실률 |
| 레벨·NPC | 맵 이름, 실제 스폰 수, DataAsset 배율, 레벨 스폰 지점 수 |
| 시간 | 워밍업 구간, 캡처 길이, 반복 횟수 |

NPC 수는 C++ 기본 배율 15 기준으로 2인 30명, 3인 45명, 4인 60명이다. 단일 PIE 프로세스는 서버와 클라이언트 비용이 섞이므로, 최종 수치는 패키지 실행에서 호스트와 클라이언트를 따로 캡처한다.

## 측정 시나리오

| ID | 테스트 | 주로 볼 구간 |
|---|---|---|
| PERF-01 | 4인 + NPC 60, 대기·기본 보행 | Game Thread, Animation, Skeletal Mesh |
| PERF-02 | 경기 시작·NPC 일괄 스폰 | 단일 프레임 스파이크, SpawnActor, 첫 경로 요청 |
| PERF-03 | NPC 60명 이동·패닉 이벤트 | PathFollowing, AIController, CharacterMovement |
| PERF-04 | 오인 공격으로 여러 NPC 반응 | `HandleWrongTargetAttack`, 후보 정렬, 경로 요청 |
| PERF-05 | 4인 동시 줍기·등록 | Server RPC, Interaction 검증 타이머 |
| PERF-06 | 스킬·퀘스트·랜덤 이벤트 동시 | GameState 복제, 로컬 UI, 조명 갱신 |
| PERF-07 | 다수 동시 사망·Ragdoll | Physics Thread, Body 수, Collision |
| PERF-08 | 4인 음성 대화 | Network, Audio |
| PERF-09 | 결과 화면 → 로비 복귀 3회 반복 | 레벨 전환, GC, Widget·Timer 잔존 |

### P3-11r 실험 맵 비교

| 구분 | 고정 조건 | 수집 항목 |
|---|---|---|
| `MatchMap_T_A_144` / `MatchMap_T_B_176` | 같은 UE5.5 빌드, 같은 하드웨어와 그래픽 설정, 동일 참가 수·동선 | NPC 실제 배치, 이동 정체·경로 실패, 게임 스레드 프레임 시간 |
| 호스트 / 원격 클라이언트 | 동일 맵과 동일 2인·4인 조건을 각각 반복 | AI와 CharacterMovement 비용, 복제·애니메이션, 프레임 시간 분포 |

개발 자동 진입은 `MatchMap_T`의 단일 프로세스 Listen Server PIE에서 `DMDevPIE=1`과 인원에 맞는 `ExpectedPlayers`를 요구한다. TSV 진단도 `MatchMap_T`의 PIE Listen Server·Client로 제한된다. A/B 맵 비교는 별도 실행·수집 경로를 확인한 뒤 진행한다. 맵 이름의 접미사는 배치 수나 실측 결과를 뜻하지 않는다. [개발 PIE와 이동 진단](../Verification/P3_NPCMovementDiagnostics.md)

## Phase 07-C 측정 기준선

UE 5.5.4 Development Editor의 `/Game/_DontMelt/Maps/Test/MatchMap_T`에서 단일 프로세스 Listen Server PIE를 CSV Profiler로 측정했다. Playing 중 플레이어 정지·NPC 활동 구간의 결과이며, 아래 값은 환경별 각 구간 평균의 산술평균이다.

| 인원 / NPC | 구간 | 평균 FrameTime | P95 평균 | 평균 FrameTime 역수 |
|---|---:|---:|---:|---:|
| 2인 / 30 | 3 | 22.62ms | 27.63ms | 44.22FPS |
| 3인 / 45 | 2 | 40.70ms | 47.42ms | 24.57FPS |
| 4인 / 60 | 3 | 61.11ms | 70.79ms | 16.37FPS |

프레임 시간은 인원과 함께 증가했지만 서버·클라이언트 World가 한 프로세스에 합쳐져 있다. 창 배치와 렌더링 조건도 같지 않고 3인은 두 구간만 측정했다. `CharacterMovement`와 NPC Tick 비용 증가는 관측했으나 특정 제품 코드의 병목이나 최적화 효과로 확정하지 않았다. GPU·연결별 네트워크·장시간 수명과 실제 Steam/패키지 성능은 이 값으로 판정할 수 없다. 원본 CSV와 런별 통계는 프로젝트 외부 `DontMelt_QA_Phase07/Phase07C_Performance_Profiling/Evidence/CSVProfiler/` 및 `Data/Frame_Statistics_By_Run.csv`에 보존했다. 아래 후보는 여전히 변경 전 측정과 동일 조건 재측정이 필요한 계획이다.

## 도구

| 목적 | 도구 |
|---|---|
| 빠른 확인 | `stat unit`, `stat game`, `stat anim`, `stat net`, `stat audio`, `stat slate` |
| 프레임 타임라인 | Unreal Insights, `-trace=cpu,frame,bookmark` |
| 네트워크 | Networking Insights, `-trace=net -NetTrace=1` |
| 애니메이션·물리·UI | Animation Insights, Chaos 디버그, Slate Insights |

`stat fps` 하나로 판단하지 않는다. 프레임 시간과 병목 스레드(GT/RT/GPU)를 함께 본다. 평균 외에 P95와 최댓값을 기록해 스폰·이벤트 순간의 스파이크를 확인한다.

## 최적화 후보 우선순위

| 순위 | 대상 | 근거 | 실험 |
|---|---|---|---|
| 1 | NPC 애니메이션 | NPC 수만큼 `NativeUpdateAnimation()`과 포즈 평가 | NPC만 URO를 적용한 조건과 기준 조건의 애니메이션 비용 및 아래 회귀 항목 비교 |
| 1 | NPC 이동 복제 | Pawn 기본 NetUpdateFrequency 100 | NPC만 30/10으로 낮춘 전후 Network Insights 비교 |
| 1 | 초기 NPC 스폰 | 한 초기화 단계에서 SpawnActor 일괄 실행 | 스파이크가 크면 프레임 분산 스폰 실험 |
| 2 | NPC 이동 | 서버의 CharacterMovement 바닥 판정 | NPC만 NavWalking |
| 2 | Ragdoll | 사망 후 물리 Body 유지 | Sleep·정리 시점 조정 |
| 2 | UI 타이머 | 0.05~0.25초 타이머가 화면별로 존재 | Slate Insights로 중복 갱신 병합 필요성 판단 |
| 3 | 블랙아웃 조명 | LightComponent 다수 갱신 | GPU·그림자 비용 확인 |
| 3 | 유물 복구 검사 | 1초 주기 위치·바닥 검사 | Trace 비용 확인 후 간격 조정 |

당시에는 NPC 군집 이동의 동시 재생 수를 줄이기 위해 사운드 Concurrency를 검토했다. 현행 이동 발소리 경로는 플레이어만 허용하므로 이 후보는 과거 검토 기록으로 남긴다.

## 진행 원칙

1. 최적화 전에 기준선을 기록한다.
2. CVar·DataAsset·코드 옵션을 **한 번에 하나씩** 바꾸고, 같은 빌드·맵·시점·NPC 수로 다시 측정한다.
3. 개선율은 `(기존 FrameTime − 수정 후 FrameTime) / 기존 FrameTime`으로 계산하고, 조건이 다르면 비교하지 않는다.
4. 게임플레이 단서(발소리, NPC 이동의 자연스러움, 스턴 표현, 관전 카메라)가 유지되는지 같이 확인한다.
5. 트레이스, 로그, 커밋을 함께 남긴다.

| 바꿀 때 특히 볼 회귀 | 이유 |
|---|---|
| NPC Anim 갱신을 줄임 | 플레이어와 NPC의 위장 일관성, 보행·정지와 화면 재진입 시 포즈·이동 표현, 패닉·오인 공격 반응을 호스트와 원격 화면에서 비교한다 |
| 플레이어 애니메이션 또는 오디오를 변경함 | 화면 밖 접근과 투명 상태에서도 플레이어 이동 발소리의 재생 시점, 청취 범위와 증폭 표현이 유지되는지 따로 확인한다 |
| 복제 빈도를 낮춤 | 도주·패닉에서 NPC 위치가 끊겨 보일 수 있다 |
| Ragdoll을 일찍 정리함 | 관전 카메라의 시체 중심 구간과 충돌할 수 있다 |
| UI 타이머를 늦춤 | 진행바가 끊겨 보일 수 있다 |

---

[Performance 목차](README.md)
