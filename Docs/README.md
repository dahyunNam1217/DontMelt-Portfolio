# Docs — 개발 문서

Don't Melt는 2~4명이 NPC 사이에 숨어 정체를 감추고 유물을 쟁탈하는 온라인 게임이다. 이 문서 모음은 UE5.5 C++과 Steam Listen Server 환경에서 서버 판정, 상태 복제, 로컬 UI를 어떻게 나눴는지 설명한다. 설계와 구현 외에도 문제 해결 기록, 성능 분석, 검증 계획을 담고 있다.

[게임 기획서](Design/GameDesign.md)에서 NPC 위장과 유물 쟁탈 규칙을, [구현 아키텍처](Technical/01_Architecture.md)에서 GameMode의 판정과 GameState·PlayerState를 거치는 상태 전달을 확인할 수 있다.

## 대표 기술 문서

| 문서 | 다루는 내용 |
|---|---|
| [크기 증폭](Technical/CharacterSizeAmplification.md) | 서버에서 충돌 캡슐의 확대 가능 여부를 검사하고, 전환이 막힐 때 위치와 크기를 되돌린다. 복제 상태에 맞춰 이동 예측과 카메라 표현을 갱신하는 경로를 설명한다. |
| [유물 상호작용](Technical/06_Relic_Interaction.md) | 여러 플레이어가 같은 유물에 접근할 때 예약을 잡고, 진행 중과 완료 직전에 서버에서 요청을 다시 검증한다. |
| [경기 HUD 표현](Technical/GameplayHUDPresentation.md) | Pawn이 바뀔 때 기존 상태 구독을 정리하고, 새 Pawn과 경기 상태를 위젯에 연결한다. |
| [상호작용 시야 오류](Debugging/Gameplay/03_Interaction_LOS_Pawn.md) | NPC 때문에 상호작용이 막힌 원인을 추적한다. 첫 수정안에서 상자 주변 트리거가 시야를 가릴 수 있었던 이유와 서버·클라이언트가 공유하는 시야 검사 경로를 설명한다. |
| [복제와 RPC 기준](Technical/04_Replication_RPC.md) | 공개 경기 상태와 소유자 전용 상태를 나누고, 지속되는 상태와 개별 사건을 서로 다른 경로로 전달한다. |
| [매치 책임 분리](Refactoring/01_Match_Responsibility_Split.md) | 서버의 리스폰 처리, 로컬 관전 연출, 승패 계산을 분리하고 기존 호출 경계를 보존한 과정을 기록한다. |

구현 설명은 C++ 경로를 기준으로 한다. 위젯과 에셋의 실제 적용값, 실행 결과는 별도로 확인한다.

## 문서 분류

| 폴더 | 내용 | 먼저 볼 문서 |
|---|---|---|
| [Design](Design/README.md) | 게임 규칙, 시스템 아키텍처, UI·입력 설계, 0~11.5단계 설계 | [시스템 아키텍처 설계](Design/SystemArchitecture.md) |
| [Technical](Technical/README.md) | 시스템별 C++ 구현 — 상태 원본, 전달 경로, 실패 복구 | [복제와 RPC 기준](Technical/04_Replication_RPC.md) |
| [Refactoring](Refactoring/README.md) | 책임 분리, 실패 경로 정리, 데이터 의미 분리, 코드 위생 | [GameMode·PlayerController 책임 분리](Refactoring/01_Match_Responsibility_Split.md) |
| [Performance](Performance/README.md) | NPC 성능 판단, 시스템별 비용 관리, 프로파일링 계획 | [NPC 성능 분석](Performance/01_NPC_Performance_Analysis.md) |
| [Verification](Verification/README.md) | 전체 소스 정적 검수 방법, 패키징 체크리스트, 회귀 시나리오 | [정적 검수와 묶음 단위 적용](Verification/01_Static_Review_Process.md) |

## 개발 기록과 검증

문제 해결 기록은 사례에 따라 증상, 원인 추적, 수정 과정과 검증 방법을 다룬다. 코드 링크는 저장소 루트의 `Source/DontMelt/`를 가리킨다. 성능 문서는 당시 측정과 이후 계획을, 검증 문서는 정적 검수 기록과 실행 예정 시나리오를 구분한다.

[포트폴리오 첫 화면](../README.md) · 개발 일지

## 개발 보조 자료

AI 코드 작업에 필요한 권한과 구현 상태는 CodexContext에서 관리한다.
