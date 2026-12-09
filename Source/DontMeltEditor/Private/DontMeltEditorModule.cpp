#include "Modules/ModuleManager.h"
#include "HAL/IConsoleManager.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerState.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "InputAction.h"
#include "Settings/LevelEditorPlaySettings.h"

DEFINE_LOG_CATEGORY_STATIC(LogDMPIEInputProbe, Log, All);

class FDontMeltEditorModule final : public IModuleInterface
{
public:
    virtual void StartupModule() override
    {
        ProbeCommand = IConsoleManager::Get().RegisterConsoleCommand(
            TEXT("DM.PIE.MoveProbe"), TEXT("PIE Instance, duration seconds, forward axis"),
            FConsoleCommandWithArgsDelegate::CreateRaw(this, &FDontMeltEditorModule::StartProbe), ECVF_Default);
        StopCommand = IConsoleManager::Get().RegisterConsoleCommand(
            TEXT("DM.PIE.StopMoveProbe"), TEXT("Stop injected Move input"),
            FConsoleCommandDelegate::CreateRaw(this, &FDontMeltEditorModule::StopProbe), ECVF_Default);
        ActionStartCommand = IConsoleManager::Get().RegisterConsoleCommand(
            TEXT("DM.PIE.ActionStart"), TEXT("PIE Instance, Input Action asset path, seconds, X, Y, Z"),
            FConsoleCommandWithArgsDelegate::CreateRaw(this, &FDontMeltEditorModule::StartAction), ECVF_Default);
        ActionUpdateCommand = IConsoleManager::Get().RegisterConsoleCommand(
            TEXT("DM.PIE.ActionUpdate"), TEXT("PIE Instance, Input Action asset path, X, Y, Z"),
            FConsoleCommandWithArgsDelegate::CreateRaw(this, &FDontMeltEditorModule::UpdateAction), ECVF_Default);
        ActionStopCommand = IConsoleManager::Get().RegisterConsoleCommand(
            TEXT("DM.PIE.ActionStop"), TEXT("PIE Instance, Input Action asset path"),
            FConsoleCommandWithArgsDelegate::CreateRaw(this, &FDontMeltEditorModule::StopActionCommand), ECVF_Default);
        ActionStopAllCommand = IConsoleManager::Get().RegisterConsoleCommand(
            TEXT("DM.PIE.ActionStopAll"), TEXT("Stop all test Action injections"),
            FConsoleCommandDelegate::CreateRaw(this, &FDontMeltEditorModule::StopAllActions), ECVF_Default);
        ActionStopPlayerCommand = IConsoleManager::Get().RegisterConsoleCommand(
            TEXT("DM.PIE.ActionStopPlayer"), TEXT("Stop all injected Actions for a PIE Instance"),
            FConsoleCommandWithArgsDelegate::CreateRaw(this, &FDontMeltEditorModule::StopPlayerActions), ECVF_Default);
    }

    virtual void ShutdownModule() override
    {
        StopProbe();
        StopAllActions();
        if (ProbeCommand) IConsoleManager::Get().UnregisterConsoleObject(ProbeCommand);
        if (StopCommand) IConsoleManager::Get().UnregisterConsoleObject(StopCommand);
        if (ActionStartCommand) IConsoleManager::Get().UnregisterConsoleObject(ActionStartCommand);
        if (ActionUpdateCommand) IConsoleManager::Get().UnregisterConsoleObject(ActionUpdateCommand);
        if (ActionStopCommand) IConsoleManager::Get().UnregisterConsoleObject(ActionStopCommand);
        if (ActionStopAllCommand) IConsoleManager::Get().UnregisterConsoleObject(ActionStopAllCommand);
        if (ActionStopPlayerCommand) IConsoleManager::Get().UnregisterConsoleObject(ActionStopPlayerCommand);
    }

private:
    struct FActiveAction
    {
        int32 PIEInstance = INDEX_NONE;
        TWeakObjectPtr<UWorld> World;
        TWeakObjectPtr<ULocalPlayer> LocalPlayer;
        TWeakObjectPtr<APlayerController> Controller;
        TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> Subsystem;
        TWeakObjectPtr<UInputAction> Action;
        double StopAt = 0;
        double NextSampleAt = 0;
    };

    bool ResolveAction(const TArray<FString>& Args, FActiveAction& Out)
    {
        if (Args.Num() < 2 || !LexTryParseString(Out.PIEInstance, *Args[0])
            || !Args[1].StartsWith(TEXT("/Game/_DontMelt/Input/")) || !GEngine) return false;
        const ULevelEditorPlaySettings* Settings = GetDefault<ULevelEditorPlaySettings>();
        EPlayNetMode NetMode = PIE_Standalone;
        bool bOneProcess = false;
        int32 Players = 0;
        FString Options;
        if (!Settings || !Settings->GetPlayNetMode(NetMode) || NetMode != PIE_ListenServer
            || !Settings->GetRunUnderOneProcess(bOneProcess) || !bOneProcess
            || !Settings->GetPlayNumberOfClients(Players) || Players < 2 || Players > 4
            || !Settings->GetAdditionalServerGameOptions(Options)
            || !Options.Contains(TEXT("?DMDevPIE=1"), ESearchCase::IgnoreCase)
            || !Options.Contains(FString::Printf(TEXT("?ExpectedPlayers=%d"), Players), ESearchCase::IgnoreCase)) return false;
        UWorld* Found = nullptr;
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            if (Context.WorldType == EWorldType::PIE && Context.PIEInstance == Out.PIEInstance && Context.World())
            {
                if (Found) return false;
                Found = Context.World();
            }
        }
        if (!Found || !Found->IsGameWorld()
            || UWorld::RemovePIEPrefix(Found->GetPackage()->GetName()) != TEXT("/Game/_DontMelt/Maps/Test/MatchMap_T")) return false;
        UGameInstance* GI = Found->GetGameInstance();
        if (!GI || GI->GetLocalPlayers().Num() != 1) return false;
        ULocalPlayer* LP = GI->GetLocalPlayers()[0];
        APlayerController* PC = LP ? LP->GetPlayerController(Found) : nullptr;
        auto* Subsystem = LP ? LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
        auto* PlayerInput = Subsystem ? Subsystem->GetPlayerInput() : nullptr;
        if (!PC || !PC->IsLocalController() || PC->GetWorld() != Found || !PC->GetPawn()
            || !Subsystem || !PlayerInput || PC->PlayerInput != PlayerInput) return false;
        UInputAction* Action = LoadObject<UInputAction>(nullptr, *Args[1]);
        if (!Action) return false;
        Out.World = Found;
        Out.LocalPlayer = LP;
        Out.Controller = PC;
        Out.Subsystem = Subsystem;
        Out.Action = Action;
        return true;
    }

    static FInputActionValue MakeValue(const UInputAction* Action, const TArray<FString>& Args, int32 Offset)
    {
        const float X = Args.IsValidIndex(Offset) ? FCString::Atof(*Args[Offset]) : 0;
        const float Y = Args.IsValidIndex(Offset + 1) ? FCString::Atof(*Args[Offset + 1]) : 0;
        const float Z = Args.IsValidIndex(Offset + 2) ? FCString::Atof(*Args[Offset + 2]) : 0;
        switch (Action->ValueType)
        {
        case EInputActionValueType::Boolean: return FInputActionValue(X > 0.5f);
        case EInputActionValueType::Axis1D: return FInputActionValue(X);
        case EInputActionValueType::Axis2D: return FInputActionValue(FVector2D(X, Y));
        case EInputActionValueType::Axis3D: return FInputActionValue(FVector(X, Y, Z));
        default: return FInputActionValue(false);
        }
    }

    void LogAction(const FActiveAction& Active, const TCHAR* Stage) const
    {
        APlayerController* PC = Active.Controller.Get();
        APawn* Pawn = PC ? PC->GetPawn() : nullptr;
        auto* Subsystem = Active.Subsystem.Get();
        auto* PlayerInput = Subsystem ? Subsystem->GetPlayerInput() : nullptr;
        const auto* Action = Active.Action.Get();
        const FInputActionInstance* Instance = PlayerInput && Action ? PlayerInput->FindActionInstanceData(Action) : nullptr;
        UE_LOG(LogDMPIEInputProbe, Display, TEXT("Action %s PIE=%d action=%s playerId=%d trigger=%d value=%s location=%s velocity=%s controlRotation=%s"),
            Stage, Active.PIEInstance, *GetNameSafe(Action), PC && PC->PlayerState ? PC->PlayerState->GetPlayerId() : -1,
            Instance ? (int32)Instance->GetTriggerEvent() : -1,
            Instance ? *Instance->GetValue().ToString() : TEXT("none"),
            Pawn ? *Pawn->GetActorLocation().ToString() : TEXT("none"),
            Pawn ? *Pawn->GetVelocity().ToString() : TEXT("none"),
            PC ? *PC->GetControlRotation().ToString() : TEXT("none"));
    }

    void StartAction(const TArray<FString>& Args)
    {
        FActiveAction Active;
        if (Args.Num() < 4 || Args.Num() > 6 || !ResolveAction(Args, Active))
        {
            UE_LOG(LogDMPIEInputProbe, Error, TEXT("ActionStart rejected: use <PIEInstance> <asset path> <seconds> <X> [Y] [Z]"));
            return;
        }
        const float Seconds = FCString::Atof(*Args[2]);
        if (Seconds < 0.05f || Seconds > 10.0f) return;
        const FInputActionValue Value = MakeValue(Active.Action.Get(), Args, 3);
        if (Value.GetMagnitude() < 0.01f) return;
        StopAction(Active.PIEInstance, Active.Action.Get());
        Active.StopAt = FPlatformTime::Seconds() + Seconds;
        Active.NextSampleAt = FPlatformTime::Seconds();
        Active.Subsystem->StartContinuousInputInjectionForAction(Active.Action.Get(), Value, {}, {});
        Actions.Add(Active);
        LogAction(Actions.Last(), TEXT("start"));
        if (!ActionTicker.IsValid()) ActionTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this, &FDontMeltEditorModule::TickActions));
    }

    void UpdateAction(const TArray<FString>& Args)
    {
        FActiveAction Resolved;
        if (Args.Num() < 3 || Args.Num() > 5 || !ResolveAction(Args, Resolved)) return;
        for (FActiveAction& Active : Actions)
        {
            if (Active.PIEInstance == Resolved.PIEInstance && Active.Action == Resolved.Action && Active.World == Resolved.World)
            {
                const FInputActionValue Value = MakeValue(Active.Action.Get(), Args, 2);
                Active.Subsystem->UpdateValueOfContinuousInputInjectionForAction(Active.Action.Get(), Value);
                LogAction(Active, TEXT("update"));
                return;
            }
        }
    }

    void StopAction(int32 Instance, const UInputAction* Action)
    {
        for (int32 Index = Actions.Num() - 1; Index >= 0; --Index)
        {
            if (Actions[Index].PIEInstance == Instance && Actions[Index].Action.Get() == Action)
            {
                if (Actions[Index].Subsystem.IsValid() && Actions[Index].Action.IsValid())
                {
                    Actions[Index].Subsystem->StopContinuousInputInjectionForAction(Actions[Index].Action.Get());
                    LogAction(Actions[Index], TEXT("stop"));
                }
                Actions.RemoveAtSwap(Index);
            }
        }
        if (Actions.IsEmpty() && ActionTicker.IsValid())
        {
            FTSTicker::GetCoreTicker().RemoveTicker(ActionTicker);
            ActionTicker.Reset();
        }
    }

    void StopActionCommand(const TArray<FString>& Args)
    {
        FActiveAction Resolved;
        if (Args.Num() == 2 && ResolveAction(Args, Resolved)) StopAction(Resolved.PIEInstance, Resolved.Action.Get());
    }

    void StopPlayerActions(const TArray<FString>& Args)
    {
        int32 Instance = INDEX_NONE;
        if (Args.Num() != 1 || !LexTryParseString(Instance, *Args[0])) return;
        for (int32 Index = Actions.Num() - 1; Index >= 0; --Index)
        {
            if (Actions[Index].PIEInstance == Instance)
                StopAction(Instance, Actions[Index].Action.Get());
        }
    }

    bool TickActions(float)
    {
        const double Now = FPlatformTime::Seconds();
        for (int32 Index = Actions.Num() - 1; Index >= 0; --Index)
        {
            const FActiveAction& Active = Actions[Index];
            if (Now >= Active.NextSampleAt && Active.World.IsValid() && Active.Subsystem.IsValid() && Active.Action.IsValid() && Active.Controller.IsValid())
            {
                LogAction(Active, TEXT("during"));
                Actions[Index].NextSampleAt = Now + 0.2;
            }
            if (!Active.World.IsValid() || !Active.Subsystem.IsValid() || !Active.Action.IsValid()
                || !Active.Controller.IsValid() || Now >= Active.StopAt)
            {
                if (Active.Subsystem.IsValid() && Active.Action.IsValid())
                    Active.Subsystem->StopContinuousInputInjectionForAction(Active.Action.Get());
                Actions.RemoveAtSwap(Index);
            }
        }
        if (Actions.IsEmpty())
        {
            ActionTicker.Reset();
            return false;
        }
        return true;
    }

    void StopAllActions()
    {
        for (const FActiveAction& Active : Actions)
            if (Active.Subsystem.IsValid() && Active.Action.IsValid()) Active.Subsystem->StopContinuousInputInjectionForAction(Active.Action.Get());
        Actions.Reset();
        if (ActionTicker.IsValid()) FTSTicker::GetCoreTicker().RemoveTicker(ActionTicker);
        ActionTicker.Reset();
    }

    void StartProbe(const TArray<FString>& Args)
    {
        StopProbe();
        if (Args.Num() < 1 || Args.Num() > 3)
        {
            UE_LOG(LogDMPIEInputProbe, Error, TEXT("Usage: DM.PIE.MoveProbe <PIEInstance> [seconds=1] [forward=1]"));
            return;
        }
        int32 Instance = INDEX_NONE;
        if (!LexTryParseString(Instance, *Args[0])) return;
        const float Duration = Args.Num() > 1 ? FCString::Atof(*Args[1]) : 1.0f;
        const float Forward = Args.Num() > 2 ? FCString::Atof(*Args[2]) : 1.0f;
        if (Duration <= 0 || Duration > 5 || FMath::Abs(Forward) < 0.01f || FMath::Abs(Forward) > 1.0f) return;

        UWorld* SelectedWorld = nullptr;
        int32 WorldMatches = 0;
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            if (Context.WorldType == EWorldType::PIE && Context.PIEInstance == Instance && Context.World())
            {
                SelectedWorld = Context.World();
                ++WorldMatches;
            }
        }
        if (WorldMatches != 1 || !SelectedWorld || !SelectedWorld->IsGameWorld()
            || UWorld::RemovePIEPrefix(SelectedWorld->GetPackage()->GetName()) != TEXT("/Game/_DontMelt/Maps/Test/MatchMap_T")) return;
        const ULevelEditorPlaySettings* PlaySettings = GetDefault<ULevelEditorPlaySettings>();
        EPlayNetMode NetMode = PIE_Standalone;
        bool bOneProcess = false;
        int32 PlayerCount = 0;
        FString ServerOptions;
        if (!PlaySettings || !PlaySettings->GetPlayNetMode(NetMode) || NetMode != PIE_ListenServer
            || !PlaySettings->GetRunUnderOneProcess(bOneProcess) || !bOneProcess
            || !PlaySettings->GetPlayNumberOfClients(PlayerCount) || PlayerCount < 2 || PlayerCount > 4
            || !PlaySettings->GetAdditionalServerGameOptions(ServerOptions)
            || !ServerOptions.Contains(TEXT("?DMDevPIE=1"), ESearchCase::IgnoreCase)
            || !ServerOptions.Contains(FString::Printf(TEXT("?ExpectedPlayers=%d"), PlayerCount), ESearchCase::IgnoreCase)) return;
        UGameInstance* GI = SelectedWorld->GetGameInstance();
        if (!GI || GI->GetLocalPlayers().Num() != 1) return;
        ULocalPlayer* LP = GI->GetLocalPlayers()[0];
        APlayerController* PC = LP ? LP->GetPlayerController(SelectedWorld) : nullptr;
        if (!PC || !PC->IsLocalController() || PC->GetWorld() != SelectedWorld || !PC->GetPawn()) return;
        auto* Subsystem = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
        auto* PlayerInput = Subsystem ? Subsystem->GetPlayerInput() : nullptr;
        if (!Subsystem || !PlayerInput || PC->PlayerInput != PlayerInput) return;
        UInputAction* Action = LoadObject<UInputAction>(nullptr, TEXT("/Game/_DontMelt/Input/GamePlay/Move/IA_Move.IA_Move"));
        if (!Action || Action->ValueType != EInputActionValueType::Axis2D) return;

        World = SelectedWorld;
        Controller = PC;
        InputSubsystem = Subsystem;
        MoveAction = Action;
        StartedAt = FPlatformTime::Seconds();
        StopAt = StartedAt + Duration;
        LastSampleAt = StartedAt;
        Sample(TEXT("before"));
        Subsystem->StartContinuousInputInjectionForAction(Action, FInputActionValue(FVector2D(0, Forward)), {}, {});
        UE_LOG(LogDMPIEInputProbe, Display, TEXT("Start PIE=%d world=%s local=%s controller=%s subsystem=%s action=%s"),
            Instance, *GetNameSafe(SelectedWorld), *GetNameSafe(LP), *GetNameSafe(PC), *GetNameSafe(Subsystem), *GetNameSafe(Action));
        Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this, &FDontMeltEditorModule::TickProbe));
    }

    bool TickProbe(float)
    {
        if (!World.IsValid() || !Controller.IsValid() || !InputSubsystem.IsValid() || !MoveAction.IsValid())
        {
            StopProbe();
            return false;
        }
        const double Now = FPlatformTime::Seconds();
        if (Now - LastSampleAt >= 0.2)
        {
            Sample(TEXT("during"));
            LastSampleAt = Now;
        }
        if (Now >= StopAt)
        {
            StopProbe();
            return false;
        }
        return true;
    }

    void Sample(const TCHAR* Stage) const
    {
        APlayerController* PC = Controller.Get();
        UEnhancedInputLocalPlayerSubsystem* Subsystem = InputSubsystem.Get();
        UEnhancedPlayerInput* EnhancedInput = Subsystem ? Subsystem->GetPlayerInput() : nullptr;
        APawn* Pawn = PC ? PC->GetPawn() : nullptr;
        const FInputActionInstance* Instance = EnhancedInput && MoveAction.IsValid() ? EnhancedInput->FindActionInstanceData(MoveAction.Get()) : nullptr;
        const FVector Location = Pawn ? Pawn->GetActorLocation() : FVector::ZeroVector;
        const FVector Velocity = Pawn ? Pawn->GetVelocity() : FVector::ZeroVector;
        const FVector Pending = Pawn ? Pawn->GetPendingMovementInputVector() : FVector::ZeroVector;
        const auto* Character = Cast<ACharacter>(Pawn);
        const int32 MovementMode = Character && Character->GetCharacterMovement() ? (int32)Character->GetCharacterMovement()->MovementMode : -1;
        const FVector2D Value = EnhancedInput && MoveAction.IsValid() ? EnhancedInput->GetActionValue(MoveAction.Get()).Get<FVector2D>() : FVector2D::ZeroVector;
        UE_LOG(LogDMPIEInputProbe, Display, TEXT("%s time=%.3f world=%s pc=%s pawn=%s actionInstance=%d trigger=%d value=%s location=%s velocity=%s pending=%s movementMode=%d inputIgnored=%d"),
            Stage, FPlatformTime::Seconds() - StartedAt, *GetNameSafe(World.Get()), *GetNameSafe(PC), *GetNameSafe(Pawn), Instance != nullptr,
            Instance ? (int32)Instance->GetTriggerEvent() : -1, *Value.ToString(), *Location.ToString(), *Velocity.ToString(), *Pending.ToString(), MovementMode,
            PC ? PC->IsMoveInputIgnored() : -1);
        if (GEngine)
        {
            for (const FWorldContext& Context : GEngine->GetWorldContexts())
            {
                UWorld* PeerWorld = Context.World();
                if (Context.WorldType != EWorldType::PIE || !PeerWorld
                    || UWorld::RemovePIEPrefix(PeerWorld->GetPackage()->GetName()) != TEXT("/Game/_DontMelt/Maps/Test/MatchMap_T")) continue;
                UGameInstance* PeerGI = PeerWorld->GetGameInstance();
                if (PeerGI && PeerGI->GetLocalPlayers().Num() == 1)
                {
                    ULocalPlayer* PeerLP = PeerGI->GetLocalPlayers()[0];
                    APlayerController* PeerPC = PeerLP ? PeerLP->GetPlayerController(PeerWorld) : nullptr;
                    auto* PeerSubsystem = PeerLP ? PeerLP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
                    auto* PeerInput = PeerSubsystem ? PeerSubsystem->GetPlayerInput() : nullptr;
                    APawn* PeerPawn = PeerPC ? PeerPC->GetPawn() : nullptr;
                    const FInputActionInstance* PeerAction = PeerInput && MoveAction.IsValid() ? PeerInput->FindActionInstanceData(MoveAction.Get()) : nullptr;
                    const FVector2D PeerValue = PeerInput && MoveAction.IsValid() ? PeerInput->GetActionValue(MoveAction.Get()).Get<FVector2D>() : FVector2D::ZeroVector;
                    UE_LOG(LogDMPIEInputProbe, Display, TEXT("local %s PIE=%d net=%d playerId=%d pc=%s pawn=%s trigger=%d value=%s location=%s velocity=%s"),
                        Stage, Context.PIEInstance, (int32)PeerWorld->GetNetMode(), PeerPC && PeerPC->PlayerState ? PeerPC->PlayerState->GetPlayerId() : -1,
                        *GetNameSafe(PeerPC), *GetNameSafe(PeerPawn), PeerAction ? (int32)PeerAction->GetTriggerEvent() : -1,
                        *PeerValue.ToString(), PeerPawn ? *PeerPawn->GetActorLocation().ToString() : TEXT("none"),
                        PeerPawn ? *PeerPawn->GetVelocity().ToString() : TEXT("none"));
                }
                if (PeerWorld->GetNetMode() == NM_ListenServer)
                {
                    for (FConstPlayerControllerIterator It = PeerWorld->GetPlayerControllerIterator(); It; ++It)
                    {
                        const APlayerController* ServerPC = It->Get();
                        const APawn* ServerPawn = ServerPC ? ServerPC->GetPawn() : nullptr;
                        if (ServerPC && ServerPawn)
                        {
                            UE_LOG(LogDMPIEInputProbe, Display, TEXT("serverpawn %s playerId=%d pc=%s pawn=%s location=%s velocity=%s"),
                                Stage, ServerPC->PlayerState ? ServerPC->PlayerState->GetPlayerId() : -1,
                                *GetNameSafe(ServerPC), *GetNameSafe(ServerPawn),
                                *ServerPawn->GetActorLocation().ToString(), *ServerPawn->GetVelocity().ToString());
                        }
                    }
                }
            }
        }
    }

    void StopProbe()
    {
        if (InputSubsystem.IsValid() && MoveAction.IsValid())
        {
            InputSubsystem->StopContinuousInputInjectionForAction(MoveAction.Get());
            Sample(TEXT("stopped"));
        }
        if (Ticker.IsValid()) FTSTicker::GetCoreTicker().RemoveTicker(Ticker);
        Ticker.Reset();
        World.Reset(); Controller.Reset(); InputSubsystem.Reset(); MoveAction.Reset();
    }

    IConsoleObject* ProbeCommand = nullptr;
    IConsoleObject* StopCommand = nullptr;
    IConsoleObject* ActionStartCommand = nullptr;
    IConsoleObject* ActionUpdateCommand = nullptr;
    IConsoleObject* ActionStopCommand = nullptr;
    IConsoleObject* ActionStopAllCommand = nullptr;
    IConsoleObject* ActionStopPlayerCommand = nullptr;
    TArray<FActiveAction> Actions;
    FTSTicker::FDelegateHandle ActionTicker;
    FTSTicker::FDelegateHandle Ticker;
    TWeakObjectPtr<UWorld> World;
    TWeakObjectPtr<APlayerController> Controller;
    TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> InputSubsystem;
    TWeakObjectPtr<UInputAction> MoveAction;
    double StartedAt = 0;
    double StopAt = 0;
    double LastSampleAt = 0;
};

IMPLEMENT_MODULE(FDontMeltEditorModule, DontMeltEditor)
