# Don’t Melt

NPC 군중에 섞여 정체를 숨기고 유물을 차지하는 2~4인 온라인 심리전 게임입니다. Unreal Engine 5.5, C++, Blueprint, Win64, Listen Server 및 Steam OnlineSubsystem을 사용합니다.

## 기술 검토

- [아키텍처](Docs/Technical/01_Architecture.md) · [Steam 세션과 로비](Docs/Technical/02_Steam_Session_Lobby.md)
- [복제와 RPC](Docs/Technical/04_Replication_RPC.md) · [유물 상호작용](Docs/Technical/06_Relic_Interaction.md)
- [NPC AI](Docs/Technical/08_NPC_AI.md) · [문제 해결 기록](Docs/Debugging/README.md)

서버 GameMode와 게임플레이 관리 객체가 소유권·경기 결과를 확정합니다. 위젯과 Blueprint 연출은 상태를 표시하고, 숨김 정보는 필요한 범위에서만 복제합니다. Editor 모듈에는 분리된 PIE 입력 진단 도구가 있습니다.

## 실행 및 공개 범위

이 후보는 기술 검토용입니다. 전체 개발 Content, Blueprint 및 데이터 에셋을 제공하지 않으므로 이 구성만으로 맵과 게임 플레이를 재현할 수 없습니다. 제3자 에셋의 재배포 권리는 별도로 확인해야 합니다.

비공개 전체 개발본에서 Win64 Development 패키지의 타이틀 로드와 2~4인 Listen Server PIE 초기 흐름을 확인했습니다. 플레이 가능한 최종 Shipping 배포, 실제 Steam 세션과 별도 PC 검증은 남아 있습니다. 실제 Steam 멀티플레이 검증에는 로그인한 Steam 클라이언트와 참가자별 독립 실행 환경이 필요합니다. 향후 배포본 실행 절차와 다운로드 주소는 출시 검증 후 추가합니다.
