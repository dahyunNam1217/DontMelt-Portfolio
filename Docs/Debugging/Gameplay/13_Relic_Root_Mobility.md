# 유물을 내려놓으면 최초 스폰 위치에 남는 문제

| 항목 | 내용 |
|---|---|
| 문제 | 공용 유물을 들고 이동한 뒤 드롭해도 현재 위치에 나타나지 않았다 |
| 원인 | `BP_DMRelic`의 `SceneRoot`가 이동 불가 Mobility라 Actor 이동이 거부됐다 |
| 해결 | Blueprint에서 루트 Mobility를 이동 가능으로 수정했다. 드롭 알고리즘은 변경하지 않았다 |
| 확인 | 수정 후 직접 PIE에서 유물 드롭 위치 정상화를 확인했다 |

## 원인 추적

`ADMRelicManager::BuildDropTransform`은 운반자 앞쪽의 드롭 좌표를 계산했다. `TryDropCarriedRelic` 로그에도 새 좌표가 남았지만, 같은 시각 PIE 로그는 `SceneRoot`가 이동하려면 Movable이어야 한다고 경고했다. `SetActorTransform`이 유물을 옮기지 못한 뒤 `LastValidWorldTransform`에는 계산한 좌표가 저장됐다. 1초 주기 복구 감시는 실제 Actor 위치와 저장 좌표의 차이를 비정상 이동으로 판단해 복구 지점을 반복 적용했다.

처음 스폰 좌표를 드롭에 재사용하거나 `Dropped` 전환이 `PublicSpawn`으로 되돌리는 문제는 아니었다. 메시만 화면에서 옮기는 방식도 유물 Actor와 상호작용 범위의 불일치를 남긴다. [서버 드롭과 복구 경로](../../Technical/06_Relic_Interaction.md)

## 해결과 확인 범위

`BP_DMRelic`의 루트 Mobility를 수정해 서버의 기존 Actor 이동 경로를 사용할 수 있게 했다. 직접 PIE에서 드롭 위치가 정상화된 것을 확인했다. 일반 유물·사망 드롭, 모든 Client의 좌표 일치, 다른 플레이어 재획득에 대해서는 항목별 결과가 남아 있지 않다. Blueprint의 세부 저장값과 메시·Marker의 상대 Transform은 별도로 확인하지 않았다.

---

[Debugging 목차](../README.md)
