# Technical — C++ 구현

경기 상태를 누가 생성하고 변경하는지, 클라이언트가 어떤 경로로 받아 표현하는지 시스템별로 정리했다. 설계 목표와 변경 이력은 [Design](../Design/README.md)에 있으며, WBP·에셋과 실행 확인 범위는 각 구현 문서에 표시했다.

## 먼저 볼 문서

- **구조와 네트워크** — [아키텍처](01_Architecture.md)에서 클래스 책임을 읽고, [복제와 RPC 기준](04_Replication_RPC.md)에서 공개·소유자 전용 데이터의 전달 범위를 확인한다.
- **게임플레이** — [유물 상호작용](06_Relic_Interaction.md)은 예약과 서버 재검증을, [전투](07_Combat_Death.md)는 입력 예측과 서버 히트 판정을, [크기 증폭](CharacterSizeAmplification.md)은 캡슐 전환과 충돌 실패 복구를 다룬다.
- **입력과 표현** — [입력과 이동](05_Input_Movement.md)과 [스킬](10_Skill_Cooldown_Target.md)에서 요청과 판정 경로를 따라간다. [경기 HUD 개요](11_UMG_UI.md), [경기 HUD 표현](GameplayHUDPresentation.md), [Gameplay Audio](GameplayAudio.md)는 상태 연결과 표시·재생 범위를 다룬다.
- **애니메이션** — [젤리 애니메이션](12_Jelly_Animation_Ragdoll.md)에서 감쇠 스프링과 서브스텝, 사망 시 Ragdoll 전환을 확인한다.

## 전체 목록

01~15는 시스템별 구현 개요다. 개별 기능의 호출·검증·표시 경로는 아래 상세 구현 문서에서 다룬다.

| 번호 | 문서 | 핵심 |
|---:|---|---|
| 01 | [아키텍처](01_Architecture.md) | 상태 원본과 데이터 흐름 |
| 02 | [Steam 세션과 로비](02_Steam_Session_Lobby.md) | 비동기 세션 작업, 실패 복구, 로비 시작 검증 |
| 03 | [경기 흐름과 결과](03_Match_Flow_Result.md) | Phase 전환 규칙, 승패 판정 순수 함수, 결과 ACK |
| 04 | [복제와 RPC 기준](04_Replication_RPC.md) | 복제 범위, RPC 종류별 용도 |
| 05 | [입력과 이동](05_Input_Movement.md) | 입력 Context, Sprint 예측, 둔화와 크기 전환 |
| 06 | [유물 상호작용](06_Relic_Interaction.md) | 서버 검증형 트랜잭션과 예약 |
| 07 | [전투](07_Combat_Death.md) | 예측, 히트 판정, 사망 |
| 08 | [NPC](08_NPC_AI.md) | 인구 확정, 타이머 기반 AI, 집단 반응 |
| 09 | [퀘스트와 랜덤 이벤트](09_Quest_RandomEvent.md) | 서버 일정과 개인 진행도 분리 |
| 10 | [스킬](10_Skill_Cooldown_Target.md) | 서버가 고르는 대상, 종료 시각 복제 |
| 11 | [UI](11_UMG_UI.md) | Root Widget 레이어, 상태 기반 갱신 |
| 12 | [젤리 애니메이션](12_Jelly_Animation_Ragdoll.md) | 절차적 관성 표현, 사망 Ragdoll |
| 13 | [사망 관전](13_Spectator_Respawn.md) | 서버 생명주기와 로컬 카메라 단계 |
| 14 | [음성 채팅](14_Voice_Chat.md) | Steam Voice, 생존 상태별 청취 정책 |
| 15 | [설정과 장애 복구](15_Settings_NetworkRecovery.md) | 로컬 설정 소유자, 실패 상황별 복구 |

### 상세 구현 문서

| 문서 | 핵심 |
|---|---|
| [크기 증폭](CharacterSizeAmplification.md) | 서버 캡슐 전환, 충돌 롤백, 복제와 이동 예측 |
| [경기 HUD 표현](GameplayHUDPresentation.md) | Root 데이터 연결, 가시성, 위젯 갱신과 정리 |
| [Gameplay Audio](GameplayAudio.md) | 소리의 발생 권한, 개인 2D와 위치 3D 재생 |

소스 경로는 저장소 루트의 `Source/DontMelt/`를 기준으로 한다.

[Docs 목차](../README.md)
