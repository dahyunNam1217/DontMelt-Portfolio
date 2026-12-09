#include "Characters/Components/DMJellyPhysicsComponent.h"

#include "Characters/DMJellyCharacterBase.h"
#include "Characters/DMPlayerCharacter.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/EngineTypes.h"
#include "Net/UnrealNetwork.h"

DEFINE_LOG_CATEGORY_STATIC(LogDMJellyPhysics, Log, All);

UDMJellyPhysicsComponent::UDMJellyPhysicsComponent()
{
    PrimaryComponentTick.bCanEverTick = false;

    SetIsReplicatedByDefault(true);
}

#pragma region Death Presentation

bool UDMJellyPhysicsComponent::StartDeathAnimationPresentation()
{
    ADMJellyCharacterBase* OwnerCharacter = Cast<ADMJellyCharacterBase>(GetOwner());

    if (OwnerCharacter == nullptr || !OwnerCharacter->HasAuthority())
    {
        return false;
    }

    /*
     * Gameplay Death 상태를 이 Component에서
     * 판단하거나 변경하지 않는다.
     *
     * GameMode가 Death Commit을 완료한 뒤
     * Presentation만 요청한다.
     */
    if (bDeathPresentationActive)
    {
        return true;
    }

    bDeathPresentationActive = true;
    OwnerCharacter->ForceNetUpdate();
    MulticastStartDeathAnimationPresentation();

    UE_LOG(LogDMJellyPhysics, Log, TEXT("[%s] Death animation presentation requested."), *GetNameSafe(OwnerCharacter));

    return true;
}

void UDMJellyPhysicsComponent::MulticastStartDeathAnimationPresentation_Implementation()
{
    bDeathPresentationActive = true;
    ApplyDeathAnimationPresentation(true);
}

void UDMJellyPhysicsComponent::OnRep_DeathPresentationActive()
{
    if (bDeathPresentationActive)
    {
        // 이미 끝난 단발 사운드는 relevancy 복구 시 재생하지 않는다.
        ApplyDeathAnimationPresentation(false);
    }
}

void UDMJellyPhysicsComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UDMJellyPhysicsComponent, bDeathPresentationActive);
}

void UDMJellyPhysicsComponent::ApplyDeathAnimationPresentation(const bool bEmitStartEvent)
{
    ADMJellyCharacterBase* OwnerCharacter = Cast<ADMJellyCharacterBase>(GetOwner());

    if (OwnerCharacter == nullptr)
    {
        return;
    }

    if (bEmitStartEvent && !bDeathStartEventEmitted)
    {
        bDeathStartEventEmitted = true;
        DeathPresentationStartedDelegate.Broadcast();
    }

    if (ADMPlayerCharacter* Player = Cast<ADMPlayerCharacter>(OwnerCharacter))
    {
        Player->StopEmoteMontagesForDeath();
    }

    UCapsuleComponent* CapsuleComponent = OwnerCharacter->GetCapsuleComponent();

    USkeletalMeshComponent* MeshComponent = OwnerCharacter->GetMesh();

    /*
     * Dead Character의 Capsule은
     * Pawn Collision / Attack Query /
     * 이동 충돌에 더 이상 참여하면 안 된다.
     */
    if (CapsuleComponent != nullptr)
    {
        CapsuleComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }

    if (!ensureMsgf(
            MeshComponent != nullptr,
            TEXT("[%s] Death animation presentation failed: SkeletalMeshComponent is null."),
            *GetNameSafe(OwnerCharacter)
        ))
    {
        return;
    }

    // 사망 자세는 AnimGraph가 평가하며 시체는 공격 시야와 이동을 막지 않는다.
    if (MeshComponent->IsSimulatingPhysics())
    {
        MeshComponent->SetSimulatePhysics(false);
    }
    MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    UE_LOG(LogDMJellyPhysics, Log, TEXT("[%s] Death animation presentation active."), *GetNameSafe(OwnerCharacter));
}

#pragma endregion
