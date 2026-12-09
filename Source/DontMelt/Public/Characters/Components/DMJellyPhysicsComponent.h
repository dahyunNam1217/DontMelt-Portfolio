#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DMJellyPhysicsComponent.generated.h"

DECLARE_MULTICAST_DELEGATE(FDMOnDeathPresentationStarted);

/**
 * Jelly Character의 사망 표현과 충돌 정리를 담당한다.
 *
 * 실제 플레이어 사망의 Animation Presentation을 담당하지만,
 * Gameplay 상태의 SSOT는 소유하지 않는다.
 */
UCLASS(ClassGroup = (DontMelt), meta = (BlueprintSpawnableComponent))
class DONTMELT_API UDMJellyPhysicsComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UDMJellyPhysicsComponent();

#pragma region Death Presentation

    /**
     * 서버에서 Death Animation 표현을 시작한다.
     *
     * LifeState를 변경하지 않으며
     * Gameplay Death 판정을 수행하지 않는다.
     */
    bool StartDeathAnimationPresentation();

    /**
     * 이 Client에서 실제 Death Presentation이
     * 이미 시작되었는지 반환한다.
     *
     * Gameplay LifeState의 원본이 아니라
     * Local Presentation 상태다.
     */
    bool IsDeathPresentationActive() const
    {
        return bDeathPresentationActive;
    }

    /**
     * 실제 Death Presentation 시작 Local Event.
     *
     * FakeDeath와 구분하기 위해
     * 실제 Death 시작 이벤트를 수신했을 때만 Broadcast한다.
     */
    FDMOnDeathPresentationStarted& OnDeathPresentationStarted()
    {
        return DeathPresentationStartedDelegate;
    }

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

#pragma endregion

private:
#pragma region Death Presentation Internal

    UFUNCTION(NetMulticast, Reliable)
    void MulticastStartDeathAnimationPresentation();

    UFUNCTION()
    void OnRep_DeathPresentationActive();

    void ApplyDeathAnimationPresentation(bool bEmitStartEvent);

    /**
     * 늦은 relevancy 복구에도 필요한 공개 사망 표현 상태.
     *
     * Gameplay Death SSOT가 아니다.
     */
    UPROPERTY(ReplicatedUsing = OnRep_DeathPresentationActive)
    bool bDeathPresentationActive = false;

    bool bDeathStartEventEmitted = false;

    FDMOnDeathPresentationStarted DeathPresentationStartedDelegate;

#pragma endregion
};
