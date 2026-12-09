
#include "UI/DMSkillSlotWidget.h"

#include "Skills/DMSkillTypes.h"

#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

#pragma region Presentation

void UDMSkillSlotWidget::ApplyDefinition(const FDMSkillDefinition* Definition, const FText& InputKey)
{
    if (IsValid(TXT_SkillKey))
    {
        TXT_SkillKey->SetText(InputKey);
    }

    // 스킬 아이콘은 Data Asset의 정의를 사용한다.
    if (IsValid(IMG_SkillIcon))
    {
        UTexture2D* IconTexture = Definition ? Definition->Icon.Get() : nullptr;

        if (IsValid(IconTexture))
        {
            IMG_SkillIcon->SetBrushFromTexture(IconTexture);

            IMG_SkillIcon->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        }
        else
        {
            IMG_SkillIcon->SetVisibility(ESlateVisibility::Collapsed);
        }
    }
}

void UDMSkillSlotWidget::UpdateCooldown(
    const float RemainingSeconds, const float CooldownDuration, const bool bDataReady
)
{
    if (IsValid(TXT_Cooldown)) TXT_Cooldown->SetText(FText::GetEmpty());
    if (IsValid(PB_Cooldown)) PB_Cooldown->SetVisibility(ESlateVisibility::Collapsed);

    if (!bDataReady)
    {
        ApplyCooldownCircle(0.0f, false);
        return;
    }

    const float Remaining = FMath::Max(0.0f, RemainingSeconds);

    const bool bCoolingDown = Remaining > 0.01f;

    const float Percent =
        bCoolingDown ? FMath::Clamp(1.0f - Remaining / FMath::Max(CooldownDuration, 0.01f), 0.0f, 1.0f) : 1.0f;

    ApplyCooldownCircle(Percent, true);
}

void UDMSkillSlotWidget::ApplyCooldownCircle(const float Progress, const bool bShow)
{
    if (!IsValid(IMG_CooldownCircle))
    {
        return;
    }

    if (!bShow)
    {
        IMG_CooldownCircle->SetVisibility(ESlateVisibility::Collapsed);
        return;
    }

    // 설정값이 비어 있으면 사용 중인 원형 머티리얼의 실제 파라미터를 사용한다.
    const FName EffectiveParameter = CooldownProgressParameter.IsNone()
        ? FName(TEXT("Percentage")) : CooldownProgressParameter;

    if (!CooldownMaterial.IsValid())
    {
        CooldownMaterial = IMG_CooldownCircle->GetDynamicMaterial();
        bCooldownParameterAvailable = false;
        if (UMaterialInstanceDynamic* Material = CooldownMaterial.Get())
        {
            TArray<FMaterialParameterInfo> ParameterInfos;
            TArray<FGuid> ParameterIds;
            Material->GetAllScalarParameterInfo(ParameterInfos, ParameterIds);
            bCooldownParameterAvailable = ParameterInfos.ContainsByPredicate(
                [EffectiveParameter](const FMaterialParameterInfo& Info) { return Info.Name == EffectiveParameter; });
        }
    }

    if (UMaterialInstanceDynamic* Material = CooldownMaterial.Get(); Material && bCooldownParameterAvailable)
    {
        Material->SetScalarParameterValue(EffectiveParameter,
            bInvertCooldownProgress ? 1.0f - Progress : Progress);
        IMG_CooldownCircle->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    }
    else
    {
        IMG_CooldownCircle->SetVisibility(ESlateVisibility::Collapsed);
    }
}

#pragma endregion
