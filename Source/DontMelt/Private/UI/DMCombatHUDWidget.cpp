
#include "UI/DMCombatHUDWidget.h"

#include "Characters/Components/DMCombatComponent.h"

#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/Image.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
    // 쿨다운이 진행 중일 때만 약 10Hz로 표시를 갱신한다.
    constexpr float CombatHUDRefreshInterval = 0.1f;

    // 표시값과 진행 바에 사용할 최소 오차 범위.
    constexpr float CombatCooldownEpsilon = 0.01f;

    void ApplyCooldownCircle(UImage* Image, TWeakObjectPtr<UMaterialInstanceDynamic>& CachedMaterial,
        bool& bParameterAvailable, const FName Parameter, const bool bInvert,
        const float Progress, const bool bShow)
    {
        if (!IsValid(Image))
        {
            return;
        }

        if (!bShow)
        {
            Image->SetVisibility(ESlateVisibility::Collapsed);
            return;
        }

        // 설정값이 비어 있으면 사용 중인 원형 머티리얼의 실제 파라미터를 사용한다.
        const FName EffectiveParameter = Parameter.IsNone() ? FName(TEXT("Percentage")) : Parameter;

        // Image별 Brush가 소유하는 Dynamic Material을 최초 한 번만 확보한다.
        if (!CachedMaterial.IsValid())
        {
            CachedMaterial = Image->GetDynamicMaterial();
            bParameterAvailable = false;
            if (UMaterialInstanceDynamic* Material = CachedMaterial.Get())
            {
                TArray<FMaterialParameterInfo> ParameterInfos;
                TArray<FGuid> ParameterIds;
                Material->GetAllScalarParameterInfo(ParameterInfos, ParameterIds);
                bParameterAvailable = ParameterInfos.ContainsByPredicate(
                    [EffectiveParameter](const FMaterialParameterInfo& Info) { return Info.Name == EffectiveParameter; });
            }
        }

        if (UMaterialInstanceDynamic* Material = CachedMaterial.Get(); Material && bParameterAvailable)
        {
            Material->SetScalarParameterValue(EffectiveParameter, bInvert ? 1.0f - Progress : Progress);
            Image->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        }
        else
        {
            Image->SetVisibility(ESlateVisibility::Collapsed);
        }
    }
}

#pragma region Data Source

void UDMCombatHUDWidget::SetCombatComponent(UDMCombatComponent* InCombatComponent)
{
    if (BoundCombatComponent.Get() != InCombatComponent)
    {
        // 이전 Pawn의 CombatComponent 연결을 제거한다.
        if (UDMCombatComponent* OldCombat = BoundCombatComponent.Get())
        {
            OldCombat->OnCombatCooldownChanged().RemoveAll(this);
        }

        BoundCombatComponent = InCombatComponent;

        // 새 Pawn의 CombatComponent 변경 알림을 구독한다.
        if (IsValid(InCombatComponent))
        {
            InCombatComponent->OnCombatCooldownChanged().AddUObject(this, &ThisClass::HandleCooldownChanged);
        }
    }

    // 최초 구독 시점에도 현재 원본 값을 즉시 반영한다.
    RefreshCooldowns();
}

void UDMCombatHUDWidget::SetPresentationActive(const bool bActive)
{
    if (bPresentationActive == bActive)
    {
        return;
    }

    bPresentationActive = bActive;

    if (!bPresentationActive)
    {
        StopDisplayTimer();
        return;
    }

    RefreshCooldowns();
}

#pragma endregion

#pragma region Cooldown Presentation

void UDMCombatHUDWidget::HandleCooldownChanged()
{
    RefreshCooldowns();
}

void UDMCombatHUDWidget::RefreshCooldowns()
{
    // 표시되지 않는 HUD는 쿨다운 게이지를 갱신하지 않는다.
    if (!bPresentationActive)
    {
        StopDisplayTimer();
        return;
    }

    if (IsValid(TXT_AttackCooldown)) TXT_AttackCooldown->SetText(FText::GetEmpty());
    if (IsValid(PB_AttackCooldown)) PB_AttackCooldown->SetVisibility(ESlateVisibility::Collapsed);
    if (IsValid(TXT_DefenseCooldown)) TXT_DefenseCooldown->SetText(FText::GetEmpty());
    if (IsValid(PB_DefenseCooldown)) PB_DefenseCooldown->SetVisibility(ESlateVisibility::Collapsed);

    const UDMCombatComponent* Combat = BoundCombatComponent.Get();

    if (!IsValid(Combat))
    {
        ApplyCooldownCircle(IMG_AttackCooldownCircle, AttackCooldownMaterial, bAttackCooldownParameterAvailable,
            AttackCooldownProgressParameter, bInvertAttackCooldownProgress, 0.0f, false);
        ApplyCooldownCircle(IMG_DefenseCooldownCircle, DefenseCooldownMaterial, bDefenseCooldownParameterAvailable,
            DefenseCooldownProgressParameter, bInvertDefenseCooldownProgress, 0.0f, false);

        StopDisplayTimer();
        return;
    }

    // 쿨다운 계산은 기존 CombatComponent Query를 사용한다.
    const float AttackRemaining = Combat->GetRemainingAttackCooldown();

    const float DefenseRemaining = Combat->GetRemainingDefenseCooldown();

    const float AttackDuration = Combat->GetAttackCooldownDuration();

    const float DefenseDuration = Combat->GetDefenseCooldownDuration();

    const bool bAttackCoolingDown = AttackRemaining > CombatCooldownEpsilon;

    const bool bDefenseCoolingDown = DefenseRemaining > CombatCooldownEpsilon;

    // 1.0은 사용 준비 완료, 0.0은 방금 사용한 상태다.
    const float AttackPercent = bAttackCoolingDown
        ? FMath::Clamp(1.0f - AttackRemaining / FMath::Max(AttackDuration, CombatCooldownEpsilon), 0.0f, 1.0f)
        : 1.0f;

    const float DefensePercent = bDefenseCoolingDown
        ? FMath::Clamp(1.0f - DefenseRemaining / FMath::Max(DefenseDuration, CombatCooldownEpsilon), 0.0f, 1.0f)
        : 1.0f;

    ApplyCooldownCircle(IMG_AttackCooldownCircle, AttackCooldownMaterial, bAttackCooldownParameterAvailable,
        AttackCooldownProgressParameter, bInvertAttackCooldownProgress, AttackPercent, true);
    ApplyCooldownCircle(IMG_DefenseCooldownCircle, DefenseCooldownMaterial, bDefenseCooldownParameterAvailable,
        DefenseCooldownProgressParameter, bInvertDefenseCooldownProgress, DefensePercent, true);

    // 쿨다운이 모두 끝났으면 로컬 표시 Timer도 종료한다.
    if (!bAttackCoolingDown && !bDefenseCoolingDown)
    {
        StopDisplayTimer();
        return;
    }

    UWorld* World = GetWorld();

    if (!IsValid(World))
    {
        return;
    }

    FTimerManager& TimerManager = World->GetTimerManager();

    // 변경 알림이 중복되어도 Timer는 하나만 유지한다.
    if (!TimerManager.IsTimerActive(DisplayTimerHandle))
    {
        TimerManager.SetTimer(DisplayTimerHandle, this, &ThisClass::RefreshCooldowns, CombatHUDRefreshInterval, true);
    }
}

void UDMCombatHUDWidget::StopDisplayTimer()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(DisplayTimerHandle);
    }

    DisplayTimerHandle.Invalidate();
}

#pragma endregion

#pragma region Lifecycle

void UDMCombatHUDWidget::NativeDestruct()
{
    AttackCooldownMaterial.Reset();
    DefenseCooldownMaterial.Reset();
    bAttackCooldownParameterAvailable = false;
    bDefenseCooldownParameterAvailable = false;
    SetPresentationActive(false);

    SetCombatComponent(nullptr);

    StopDisplayTimer();

    Super::NativeDestruct();
}

#pragma endregion
