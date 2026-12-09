# Don't Melt — Enhanced Input 설계

Enhanced Input은 일반 조작, 자세, 상자, 스킬 대상 선택, 관전에서 사용할 입력을 Context별로 나눈다. IMC는 상황별 키 매핑을 묶고, IA는 C++ 처리 함수에 연결하는 동작 단위다.

## 1. Mapping Context

아래 Context와 키는 설계 기록이다. 활성 IMC의 구성과 키 매핑은 에디터에서 확인해야 한다.

| Context | 활성 상황 | 주요 입력 |
|---|---|---|
| `IMC_Gameplay` | 평상시 | 이동·전투·유물·스킬·메뉴 |
| `IMC_Pose` | 자세 모드 | 자세 순환·이동·점프 |
| `IMC_Interaction` | 상자 패널 열림 | 등록·탈취·닫기 |
| `IMC_SkillTargeting` | 스킬 대상 선택 | 랜덤·선두 대상·취소 |
| `IMC_RadialMenu` | 감정표현 휠의 초기 Context 설계 | 현행 휠 C++는 입력 모드를 전환한다. 별도 IMC 적용 여부는 미확인 |
| `IMC_Spectator` | 사망 후 관전 | 자유 카메라 이동·회전 |
| `IMC_Voice` | 로비·경기 공통 | PTT·마이크 음소거 |

입력 상태는 로컬 Controller와 Character가 관리한다. UI가 서버 Gameplay 상태를 직접 바꾸지 않는다. Context를 바꿀 때는 눌린 키가 새 Context로 넘어가 한 번 더 처리되지 않도록 `bIgnoreAllPressedKeysUntilRelease`를 쓴다.

## 2. 기본 입력

| Action | 키 | 동작 |
|---|---|---|
| `IA_Move` | WASD | 이동 |
| `IA_Look` | Mouse | 카메라 회전 |
| `IA_View` | RMB | 1인칭 / 3인칭 전환 |
| `IA_Jump` | Space | 점프 |
| `IA_Sprint` | Shift | 누르는 동안 달리기 |
| `IA_Interact` | F | 유물 습득(길게) 또는 상자 열기 |
| `IA_DropRelic` | Q | 운반 중인 유물 내려놓기 |
| `IA_Attack` | LMB | 서버 공격 요청 |
| `IA_Defense` | E | 방어 요청 |
| `IA_Pose` | R | 자세 모드 진입·해제 |
| `IA_EmoteWheel` (초기 설계) | T (설계) | 현행 C++는 설정의 `EmoteAction`을 바인딩한다. 활성 IMC 확인 필요 |
| `IA_Skill_Invisibility` | 1 | 투명화 |
| `IA_Skill_FootstepAmplify` | 2 | 발소리 증폭 대상 선택 |
| `IA_Skill_VisionDistort` | 3 | 시야 교란 대상 선택 |
| `IA_Skill_SizeAmplification` | 활성 IMC 확인 | 크기 증폭 대상 선택 |
| `IA_Skill_SlowMovement` | 활성 IMC 확인 | 이동 둔화 대상 선택 |
| `IA_ShowControls` | 안내 텍스트 F1, 활성 IMC 확인 | 누르는 동안 상세 조작 도움말 |
| `IA_PushToTalk` | V | 누르는 동안 음성 송신 (PTT 모드) |
| `IA_ToggleMicrophoneMute` | M | 마이크 음소거 |
| `IA_Pause` | Esc | 로컬 메뉴 (Listen Server 전체를 멈추지 않음) |

음성 입력은 별도 `IMC_Voice`에 두어, 로비(UI 입력 모드)와 경기 모두에서 같은 키로 동작하게 했다. 초기 설계에서는 `M`을 PTT로 잡았지만, 음소거 키와 함께 정리하면서 PTT를 `V`로 옮겼다. 음성 감지 모드에서는 M으로 마이크 음소거를 전환한다. 실제 키 매핑은 활성 IMC에서 확인한다.

## 3. 자세 모드

기본 → 납작 → 웅크리기 → 대자 → 기본 순서로 바뀐다. `R`로 끝내면 들어갈 때의 카메라 시점을 유지한 채 일반 입력으로 돌아간다.

| 키 | 동작 |
|---|---|
| WASD / Mouse / Space | 자세를 유지한 채 이동·시점 변경·점프 |
| LMB | 다음 자세 |
| RMB | 카메라 시점 변경 |
| R | 자세 해제 |

자세 상태에서는 공격·방어·달리기·스킬·상호작용·감정표현을 쓸 수 없다.

## 4. 상자 상호작용

현재 구현에서 상자 닫기는 입력 Context 복귀에 더해 해당 상자를 서버에 통지한다. 사운드 이벤트 검증과 상호작용 Commit은 별개다.

| 입력 | 처리 |
|---|---|
| `F` | 상자 열기(일반 모드) / 닫기(상자 모드) |
| `Space` 길게 | 자기 상자에 등록 또는 상대 상자에서 탈취 |
| `Space` 떼기 | 진행 중인 동작 취소 |

바닥 유물은 `IMC_Interaction`에 들어가지 않고, `IMC_Gameplay`에서 `F`를 길게 누른다. 상자를 여는 `F`가 닫기 `F`로 바로 인식되지 않도록 Context 전환 시 눌린 키를 무시한다.

## 5. 스킬 대상 선택

현재 C++의 상대 대상 선택 경로는 기존 발소리·시야 교란과 새 크기 증폭·이동 둔화에 연결된다. 아래 키는 설계 기록이며 실제 매핑은 에디터 확인 대상이다.

| 키 | 처리 |
|---|---|
| LMB | 서버가 유효 상대 중 무작위 1명 선택 |
| RMB | 서버가 등록 유물이 가장 많은 상대 선택 |
| Cancel | 사용 취소, 쿨다운 미소모, 기본 입력 복귀 |

1번(투명화)은 대상 선택 없이 바로 요청한다. 클라이언트는 대상 Actor를 보내지 않고 선택 정책만 보낸다.

## 6. 감정표현

초기 휠 설계는 `T`로 Dance, Laugh, Cheer, FakeDeath 등의 항목을 고르고, 새 항목은 Action 대신 데이터로 추가하는 구성이었다. P2에서는 FakeDeath를 별도 동작으로 관리하도록 정리했다.

`ADMPlayerCharacter::BindPoseAndEmoteInput`은 설정된 `EmoteAction`을 다음과 같이 연결한다.

| 입력 이벤트 | 현행 C++ 처리 |
|---|---|
| `Started` | `InputEmoteStarted`가 로컬 조작, 생존 및 경기 단계, 메뉴·상자·관전·스킬·자세·기절 등 제한을 검사한다. Root의 휠 열기가 성공하면 `GameAndUI`로 전환하고 커서를 표시한다. |
| `Completed` | `InputEmoteCompleted`가 현재 제한을 다시 확인하고 휠을 닫는다. Root의 Blueprint 이벤트에서 확정된 인덱스를 받아 사용한다. |
| `Canceled` | `CancelEmoteWheel`이 확정 없이 닫는다. 닫기 경로는 플레이 조작의 마우스 캡처를 복구한다. |


`DefaultEmoteId`는 `ADMPlayerCharacter`의 기존 Blueprint 호환용 속성이다. C++ 기본값은 `Scream`이며 현행 휠 선택은 이 값을 읽지 않는다. 실제 키·캐릭터 BP 기본값·휠 화면·AnimBP는 미검증이다. [당시 홀드 구현과 현행 변경](../Debugging/Gameplay/11_Quest_Emote_Input.md)

## 7. 상태 복귀 규칙

- 상자·스킬·자세·감정표현이 끝나면 일반 입력으로 돌아오되 중복 등록하지 않는다.
- 사망 시 일반 입력을 내려놓고 관전 입력만 받는다. 리스폰 후 `PawnClientRestart`에서 Mapping을 다시 등록한다.
- 일반 조작으로 돌아오는 지점(경기 진입, 리스폰, 메뉴 닫기)마다 `GameOnly` 입력 모드와 마우스 캡처를 다시 맞춘다.

관련 문서: [3단계 이동·자세](Stages/03_MovementPose.md) · [8단계 스킬](Stages/08_Skills.md) · [입력과 이동 구현](../Technical/05_Input_Movement.md)

## P2 승인 동기화 — 2026-11-13

2026-11-13의 P2 설계 변경에서 아래 항목을 확정했다. 결정의 근거와 당시 승인 범위는 설계 이력에, 기준 커밋의 C++ 구현과 미검증 범위는 구현 상태에 정리했다.

### E4 — 선택 휠과 지속형 Emote, 별도 FakeDeath

**설계 승인:** 휠은 Emote 선택 UI, 홀드는 선택한 지속형 Emote 실행·유지 방식이다. 입력 종료·취소·상태 전환에서 종료하고, Emote 퀘스트 시작·지속·종료 계약을 유지한다. FakeDeath는 별도 동작 기능으로 관리한다. 기존 문서의 휠 항목 목록만으로 FakeDeath를 일반 Emote와 같은 구현으로 확정하지 않는다.

**당시 구현 기록:** `9c869b5`의 C++은 `DefaultEmoteId=Scream`을 사용하는 홀드 입력을 연결했다. 당시의 시작·종료 요청과 서버 상태 경로는 [감정표현 퀘스트 사례](../Debugging/Gameplay/11_Quest_Emote_Input.md)에 남아 있다. 현행 확정·취소와 슬롯 선택 처리는 [감정표현](#6-감정표현) 절을 따른다.

**검증 상태:** BP/DataAsset/Animation 실제 적용은 에셋 미검증, 빌드·PIE·Steam은 실행 미검증이다. 아래 완료 기준은 향후 검증 시나리오이며 통과 기록이 아니다. C++·WBP·Config 변경은 이번 문서 승인에 포함되지 않는다. 공통 게임 규칙 · 네트워크 정책를 상호 참조한다.
