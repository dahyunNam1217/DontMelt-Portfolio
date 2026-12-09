# Design — 기획과 설계

게임 규칙과 화면·입력·시스템의 설계 기준을 정리했다. 주요 설계 문서는 본문 뒤에 P2 변경 이력을 두고, 단계별 문서는 당시 개발 순서와 선택을 보존한다. 현재 클래스, 상태 변경 경로, 구현 검증 범위는 [Technical](../Technical/README.md)에 정리했다.

| 문서 | 내용 |
|---|---|
| [게임 기획서](GameDesign.md) | 게임 목표, 유물·전투·스킬·NPC·이벤트 규칙, 공개 정보 예외 |
| [시스템 아키텍처 설계](SystemArchitecture.md) | Gameplay Framework 책임, 데이터 단일 원본, 복제 범위, 수명 계약 |
| [UI 기획서](UIDesign.md) | Root Widget 계층, 위젯별 데이터 계약, 결과·설정 화면 |
| [Enhanced Input 설계](EnhancedInput.md) | Mapping Context 전환, 키 배치, 상태 복귀 규칙 |
| [단계별 설계](Stages/README.md) | 0~11.5단계 당시의 설계·개발 흐름과 이후 변경 기록 |

[Docs 목차](../README.md)
