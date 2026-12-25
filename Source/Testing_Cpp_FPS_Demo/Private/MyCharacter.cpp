#include "MyCharacter.h"
#include "FootstepComponent.h"
#include "Sound/SoundConcurrency.h"
#include "Sound/SoundWave.h"
#include "AWeaponBase.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "PauseMenu.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "PlayerEconomyComponent.h"
#include "PlayerInteractionComponent.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Engine/DamageEvents.h"

namespace
{
    constexpr float MaxHealthUpgradeAmount = 10.f;
    constexpr float MaxHealthUpgradeLimit = 150.f;
}

// 创建手臂和相机，并设置角色的基础移动参数。
AMyCharacter::AMyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	CreateDefaultSubobject<UFootstepComponent>("Footsteps");
	static ConstructorHelpers::FObjectFinder<USoundConcurrency> GruntLimit(TEXT("/Game/Audio/CON_PlayerGrunts"));
	GruntConcurrency = GruntLimit.Object;
	for (int32 Index = 1; Index <= 4; ++Index)
	{
		const FString Path = FString::Printf(TEXT("/Game/InfimaGames/ArtCore/Audio/_Common/S_IG_Voice_Grunt_%03d"), Index);
		ConstructorHelpers::FObjectFinder<USoundWave> Grunt(*Path);
		if (Grunt.Succeeded()) Grunts.Add(Grunt.Object);
	}
	Economy = CreateDefaultSubobject<UPlayerEconomyComponent>("Economy");
	Interaction = CreateDefaultSubobject<UPlayerInteractionComponent>("Interaction");
	static ConstructorHelpers::FObjectFinder<UInputAction> InteractInput(TEXT("/Game/Input/IA_Interact.IA_Interact"));
	InteractAction = InteractInput.Object;

    ArmMesh = CreateDefaultSubobject<USkeletalMeshComponent>("ArmMesh");
    ArmMesh->SetupAttachment(GetCapsuleComponent());
    ArmMesh->bCastDynamicShadow = false;

    Camera = CreateDefaultSubobject<UCameraComponent>("Camera");
    Camera->SetupAttachment(ArmMesh, FName("Head"));
    Camera->SetUsingAbsoluteRotation(false);
    Camera->bUsePawnControlRotation = false;
    // 默认相机值 50 会把 SSR 限制在中档。放开到高档，实际采样质量由反射设置决定。
    Camera->PostProcessSettings.bOverride_ScreenSpaceReflectionQuality = true;
    Camera->PostProcessSettings.ScreenSpaceReflectionQuality = 60.f;



    UCharacterMovementComponent* MoveComp = GetCharacterMovement();
    if (MoveComp)
    {
        MoveComp->MaxWalkSpeed = 600.f;                     // 最大行走速度[reference:0]
        MoveComp->MaxAcceleration = 2048.f;                 // 最大加速度[reference:1]
        MoveComp->BrakingDecelerationWalking = 2048.f;      // 停止减速度
    }

}

// 注册玩家输入映射，生成初始武器并设置默认视场角。
void AMyCharacter::BeginPlay()
{
	Super::BeginPlay();
    // 将默认 Input Mapping Context 添加到本地玩家子系统
    if (APlayerController* PC = Cast<APlayerController>(Controller))
    {
        if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
        {
            if (DefaultMappingContext)
            {
                PlayerMappings = DuplicateObject<UInputMappingContext>(DefaultMappingContext, this);
                SPauseMenu::LoadSettings(*PlayerMappings);
                Subsystem->AddMappingContext(PlayerMappings, 0);
#if WITH_EDITOR
                // 仅在当前 PIE 视口把 Esc 留给游戏，其他调试快捷键仍交给编辑器。
                if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport(); Viewport && GetWorld()->WorldType == EWorldType::PIE)
                {
                    EditorShortcuts = Viewport->OnGameViewportInputKey();
                    Viewport->OnGameViewportInputKey().BindWeakLambda(this, [this](FKey Key, FModifierKeysState Mods, EInputEvent Event)
                    {
                        if (Key == EKeys::Escape)
                        {
                            if (Event == IE_Pressed) OpenPauseMenu();
                            return true;
                        }
                        return EditorShortcuts.IsBound() && EditorShortcuts.Execute(Key, Mods, Event);
                    });
                }
#endif
            }
        }
    }

    SpawnWeapon();

    if (APlayerController* PC = Cast<APlayerController>(Controller); PC && PC->IsLocalPlayerController() && WeaponUIClass)
    {
        WeaponUI = CreateWidget<UUserWidget>(PC, WeaponUIClass);
        if (WeaponUI)
        {
            WeaponUI->AddToPlayerScreen();
        }
    }

    if (APlayerController* PC = Cast<APlayerController>(Controller); PC && PC->IsLocalPlayerController() && BloodUIClass)
    {
        BloodUI = CreateWidget<UUserWidget>(PC, BloodUIClass);
        if (BloodUI)
        {
            BloodUI->AddToPlayerScreen();
        }
    }

    if (Camera)  Camera->SetFieldOfView(DefaultFOV);

	//初始化血量
	CurrentHealth = MaxHealth;

}

void AMyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    RemovePauseMenu();
#if WITH_EDITOR
    if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport(); Viewport && Viewport->OnGameViewportInputKey().IsBoundToObject(this))
    {
        Viewport->OnGameViewportInputKey() = EditorShortcuts;
    }
#endif
    if (PlayerMappings)
    {
        if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetWorld()->GetFirstLocalPlayerFromController()))
        {
            Subsystem->RemoveMappingContext(PlayerMappings);
        }
    }

    if (BloodUI)
    {
        BloodUI->RemoveFromParent();
        BloodUI = nullptr;
    }

    if (WeaponUI)
    {
        WeaponUI->RemoveFromParent();
    }

	if (HealTimerHandle.IsValid())
	{
		GetWorldTimerManager().ClearTimer(HealTimerHandle);
	}

    Super::EndPlay(EndPlayReason);
}

// 每帧更新后坐力、相机与手臂的朝向，以及角色移动状态。
void AMyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

    UpdateRecoilRecovery(DeltaTime);

    if (Controller)
    {
        const FRotator ViewRotation = GetRecoilViewRotation(Controller->GetControlRotation());
        ArmMesh->SetWorldRotation(ViewRotation);
    }

    UpdatePlayerState();
    UpdateMoveSpeed();
    UpdateCameraFOV(DeltaTime);
}

// 把增强输入动作绑定到角色的回调。
void AMyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
    UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
    if (!EIC) return;

    // 绑定输入动作
    PlayerInputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AMyCharacter::OpenPauseMenu);
    EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMyCharacter::Move);
    EIC->BindAction(MoveAction, ETriggerEvent::Completed, this, &AMyCharacter::MoveCompleted);
    EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMyCharacter::Look);
    EIC->BindAction(AimAction, ETriggerEvent::Started, this, &AMyCharacter::ToggleAim);
    EIC->BindAction(RunAction, ETriggerEvent::Started, this, &AMyCharacter::ToggleRun);
    EIC->BindAction(FireAction, ETriggerEvent::Started, this, &AMyCharacter::StartFire);
    EIC->BindAction(FireAction, ETriggerEvent::Completed, this, &AMyCharacter::StopFire);
    EIC->BindAction(FireAction, ETriggerEvent::Canceled, this, &AMyCharacter::StopFire);
    EIC->BindAction(ReloadAction, ETriggerEvent::Started, this, &AMyCharacter::Reload);
    EIC->BindAction(InteractAction, ETriggerEvent::Started, Interaction.Get(), &UPlayerInteractionComponent::Interact);
    EIC->BindAction(InteractAction, ETriggerEvent::Completed, Interaction.Get(), &UPlayerInteractionComponent::StopInteraction);
    EIC->BindAction(InteractAction, ETriggerEvent::Canceled, Interaction.Get(), &UPlayerInteractionComponent::StopInteraction);
}

//应用后坐力
// 第一发记录或降低开火基准，之后每发只累加偏移。
void AMyCharacter::ApplyRecoil(float PitchRecoil, float YawRecoil)
{
    if (const APlayerController* PlayerController = Cast<APlayerController>(Controller);
        PlayerController && PlayerController->IsLocalPlayerController() && !PlayerController->IsLookInputIgnored())
    {
        if (RecoilState != ERecoilState::Accumulating)
        {
            const double ShotStartPitch = GetRecoilViewRotation(PlayerController->GetControlRotation()).Pitch;
            RecoilStartPitch = RecoilStartPitch.IsSet() ? FMath::Min(RecoilStartPitch.GetValue(), ShotStartPitch) : ShotStartPitch;
        }

        RecoilOffset += FVector2D(PitchRecoil, YawRecoil);
        RecoilState = ERecoilState::Accumulating;
    }
}

void AMyCharacter::ClosePauseMenu()
{
    if (!PauseMenu) return;
    RemovePauseMenu();
    if (APlayerController* PC = Cast<APlayerController>(Controller))
    {
        // 重新注册时忽略仍按住的按键，直到玩家松开。
        auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
        FModifyContextOptions Options;
        Options.bForceImmediately = true;
        Input->AddMappingContext(PlayerMappings, 0, Options);
        PC->SetShowMouseCursor(false);
        PC->SetInputMode(FInputModeGameOnly());
        UGameplayStatics::SetGamePaused(this, false);
    }
}

void AMyCharacter::Die()
{
    ClosePauseMenu();
    bIsDead = true;

    if (BloodUI)
    {
        BloodUI->RemoveFromParent();
        BloodUI = nullptr;
    }

    if (WeaponUI)
    {
        WeaponUI->RemoveFromParent();
    }

    if (HealTimerHandle.IsValid())
    {
        GetWorldTimerManager().ClearTimer(HealTimerHandle);
    }

    //断开控制器连接
    GetCharacterMovement()->DisableMovement();
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        DisableInput(PC);
    }

	PlayDeathEffect();
}

FKey AMyCharacter::GetInteractionKey() const
{
    if (PlayerMappings)
    {
        for (const auto& Mapping : PlayerMappings->GetMappings())
        {
            if (Mapping.Action == InteractAction) return Mapping.Key;
        }
    }
    return EKeys::E;
}

float AMyCharacter::GetMaxHealthUpgradeAmount() const
{
    return FMath::Clamp(MaxHealthUpgradeLimit - MaxHealth, 0.f, MaxHealthUpgradeAmount);
}

void AMyCharacter::GetShotView(FVector& OutLocation, FVector& OutDirection)
{
    OutLocation = Camera->GetComponentLocation();
    OutDirection = Controller
        ? GetRecoilViewRotation(Controller->GetControlRotation()).Vector()
        : Camera->GetForwardVector();
}

// 将控制器朝向与后坐力偏移合成，并应用相机的俯仰限制。
FRotator AMyCharacter::GetRecoilViewRotation(const FRotator& ControlRotation) const
{
    FRotator ViewRotation(FRotator::NormalizeAxis(ControlRotation.Pitch) + RecoilOffset.X,
        FRotator::ClampAxis(ControlRotation.Yaw + RecoilOffset.Y), 0.0);
    if (const APlayerController* PlayerController = Cast<APlayerController>(Controller))
    {
        if (const APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager)
        {
            ViewRotation.Pitch = FMath::Clamp<double>(ViewRotation.Pitch, CameraManager->ViewPitchMin, CameraManager->ViewPitchMax);
        }
    }
    return ViewRotation;
}

//自动回血
void AMyCharacter::Heal()
{
	if (CurrentHealth < MaxHealth)
	{
		CurrentHealth += HealAmount;
		CurrentHealth = FMath::Clamp(CurrentHealth, 0.f, MaxHealth);
	}

	if (CurrentHealth >= MaxHealth)
	{
		GetWorldTimerManager().ClearTimer(HealTimerHandle);
	}
}

// 将按当前状态缩放后的鼠标输入交给控制器。
void AMyCharacter::Look(const FInputActionValue& Value) {
    const FVector2D LookAxis = Value.Get<FVector2D>();
    MouseSensitivity = UpdateMouseSensitivity(CurrentState);
    if (!Controller) return;
    AddControllerYawInput(LookAxis.X * MouseSensitivity);
    AddControllerPitchInput(LookAxis.Y * MouseSensitivity);
}

// 按控制器的水平朝向，将输入轴换算成前后和左右移动。
void AMyCharacter::Move(const FInputActionValue& Value)
{
    const FVector2D Input = Value.Get<FVector2D>();
    if (!Controller) return;

    MoveY = Input.Y;
    MoveX = Input.X;

    const FRotator YawRotation(0, Controller->GetControlRotation().Yaw, 0);
    const FVector ForwardDir = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
    const FVector RightDir = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

    AddMovementInput(ForwardDir, Input.Y);
    AddMovementInput(RightDir, Input.X);
}

// 松开移动输入时清掉移动轴值并结束奔跑。
void AMyCharacter::MoveCompleted(const FInputActionValue& Value)
{
    MoveX = 0.f;
    MoveY = 0.f;
    bIsRunning = false;
}

void AMyCharacter::OpenPauseMenu()
{
    APlayerController* PC = Cast<APlayerController>(Controller);
    UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
    if (bIsDead || PauseMenu || !PC || !Viewport || !PlayerMappings || UGameplayStatics::IsGamePaused(this)) return;
    if (!UGameplayStatics::SetGamePaused(this, true)) return;

    if (bIsFiring) StopFire(FInputActionValue());
    Interaction->StopInteraction();
    MoveCompleted(FInputActionValue());
    // 菜单期间卸下玩法映射，避免改键时触发开火或交互。
    auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
    Input->RemoveMappingContext(PlayerMappings);
    PC->FlushPressedKeys();
    PauseMenu = SNew(SPauseMenu, PC, DefaultMappingContext.Get(), PlayerMappings.Get())
        .OnResume(FSimpleDelegate::CreateUObject(this, &AMyCharacter::ClosePauseMenu));
    Viewport->AddViewportWidgetContent(PauseMenu.ToSharedRef(), 100);
    PC->SetShowMouseCursor(true);
    PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(PauseMenu).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
}

//换弹
void AMyCharacter::Reload()
{
	bIsAiming = false;

    CurrentWeapon->WeaponReload();
}

void AMyCharacter::RemovePauseMenu()
{
    if (!PauseMenu) return;
    PauseMenu->CancelPreview();
    if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
    {
        Viewport->RemoveViewportWidgetContent(PauseMenu.ToSharedRef());
    }
    PauseMenu.Reset();
}

// 按停火时的可见角度算出可回正的俯仰量，并把水平偏移并入控制器。
void AMyCharacter::SettleRecoilRecovery()
{
    RecoilState = ERecoilState::Idle;

    if (Controller && RecoilStartPitch.IsSet())
    {
        FRotator ControlRotation = Controller->GetControlRotation();
        const FRotator StopViewRotation = GetRecoilViewRotation(ControlRotation);
        const double VisibleKick = FMath::Max(0.0, StopViewRotation.Pitch - FRotator::NormalizeAxis(ControlRotation.Pitch));
        const double DistanceToStart = FMath::Max(0.0, StopViewRotation.Pitch - RecoilStartPitch.GetValue());
        const double RecoverPitch = FMath::Min(VisibleKick, DistanceToStart);

        const bool bShouldRecover = RecoverPitch > RecoilRecoveryTolerance;
        RecoilState = bShouldRecover ? ERecoilState::Recovering : ERecoilState::Idle;
        RecoilOffset = FVector2D(bShouldRecover ? RecoverPitch : 0.0, 0.0);
        ControlRotation.Pitch = FRotator::ClampAxis(StopViewRotation.Pitch - RecoilOffset.X);
        ControlRotation.Yaw = StopViewRotation.Yaw;
        Controller->SetControlRotation(ControlRotation);
    }
    else
    {
        RecoilOffset = FVector2D::ZeroVector;
    }

    if (RecoilState == ERecoilState::Idle)
    {
        RecoilStartPitch.Reset();
    }
}

//初始化武器
// 生成并挂载初始武器。
void AMyCharacter::SpawnWeapon()
{
    if (!StartingWeaponClass || !ArmMesh) return;

    FActorSpawnParameters Params;
    Params.Owner = this;
    Params.Instigator = this;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    CurrentWeapon = GetWorld()->SpawnActor<AWeaponBase>(
        StartingWeaponClass, GetActorTransform(), Params);

    if (CurrentWeapon)
    {
        CurrentWeapon->AttachToComponent(ArmMesh, FAttachmentTransformRules::SnapToTargetIncludingScale);
    }
}

//开火
// 检查角色能否开火，再让当前武器开火。
void AMyCharacter::StartFire(const FInputActionValue& Value)
{
    if (!bIsFiring && !bIsDead && CurrentWeapon->CanFire())
    {
		if (CurrentState == ECharacterState::Run)
		{
			bIsRunning = false;
		}

        bIsFiring = true;
        CurrentWeapon->StartWeaponFire();
    }
}

void AMyCharacter::StartHealTimer()
{
    GetWorldTimerManager().SetTimer(HealTimerHandle, this, &AMyCharacter::Heal, HealRate, true, HealDelay);
}

// 立即停掉连发；本轮打过才安排结算，等本帧鼠标输入生效。
void AMyCharacter::StopFire(const FInputActionValue& Value)
{
    if (CurrentWeapon)
    {
        CurrentWeapon->StopWeaponFire();
    }

    bIsFiring = false;
    bPendingFire = false;
    if (RecoilState == ERecoilState::Accumulating)
    {
        RecoilState = ERecoilState::PendingSettlement;
    }

    //如果没子弹了，自动尝试换弹
	if (CurrentWeapon && CurrentWeapon->GetCurrentAmmo() <= 0)
	{
        Reload();
	}
}

//受伤逻辑
float AMyCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
    if (DamageAmount <= 0.f || bIsDead)
    {
        return 0.f;
    }

	float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
    ActualDamage = FMath::Min(ActualDamage, CurrentHealth);
	

	CurrentHealth -= ActualDamage;
	if (ActualDamage > 0.f && !Grunts.IsEmpty())
	{
		UGameplayStatics::PlaySound2D(this, Grunts[FMath::RandHelper(Grunts.Num())], .8f, 1.f, 0.f, GruntConcurrency, this);
	}

    if (CurrentHealth <= 0)
    {
        CurrentHealth = 0.f;
        bIsDead = true;
        OnPlayerDeath.Broadcast();

		Die();

        return ActualDamage;
    }


    if (ActualDamage > 0.0f)
    {
        OnPlayerHit(ActualDamage);

        StartHealTimer();
    }

    return ActualDamage;
}

//瞄准
// 切换瞄准开关，由每帧更新应用瞄准状态和视场角。
void AMyCharacter::ToggleAim(const FInputActionValue& Value)
{
	if (!CurrentWeapon || CurrentWeapon->GetCurrentWeaponState() == EWeaponState::Reload)
	{
		return;
	}

    bIsAiming = !bIsAiming;
}

//奔跑
// 切换奔跑开关，由每帧更新判断当前能否进入奔跑。
void AMyCharacter::ToggleRun(const FInputActionValue& Value)
{
    bIsRunning = !bIsRunning;
}

bool AMyCharacter::TryUpgradeMaxHealth()
{
    const float Amount = GetMaxHealthUpgradeAmount();
    if (IsDead() || Amount <= 0.f)
    {
        return false;
    }

    MaxHealth += Amount;
    StartHealTimer();
    return true;
}

//更新FOV
// 在默认视场角和瞄准视场角之间平滑过渡。
void AMyCharacter::UpdateCameraFOV(float DeltaTime)
{
    if (!Camera) return;

    const float TargetFOV = bIsAiming ? AimFOV : DefaultFOV;
    Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, TargetFOV, DeltaTime, AimInterpSpeed));
}

//更新灵敏度
// 为当前角色状态返回鼠标灵敏度，瞄准时使用较低的值。
float AMyCharacter::UpdateMouseSensitivity(ECharacterState State)
{
    float MS = 0.7f;

    switch (State)
    {
    case ECharacterState::Aim: MS = 0.4f; break;
    default: MS = 0.7f; break;
    }

    return MS;
}

//更新速度
// 根据角色状态设置移动组件的最大速度。
void AMyCharacter::UpdateMoveSpeed()
{
    float Speed = 1.f;
    switch (CurrentState)
    {
    case ECharacterState::Walk: Speed = 400.f; break;
    case ECharacterState::Run:  Speed = 600.f; break;
    case ECharacterState::Aim:  Speed = 250.f; break;
    default:                    Speed = 1.f;   break;
    }

    if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
    {
        MoveComp->MaxWalkSpeed = Speed;
    }
}

//更新玩家状态
// 根据瞄准、奔跑和移动情况决定本帧的角色状态。
void AMyCharacter::UpdatePlayerState()
{
    if (bIsAiming)
    {
        CurrentState = ECharacterState::Aim;
        return;
    }

    if (MoveY > 0.f)
    {
        if (bIsRunning && !(bIsFiring || bPendingFire))
            CurrentState = ECharacterState::Run;
        else
            CurrentState = ECharacterState::Walk;
    }
    else
    {
        CurrentState = (GetVelocity().Size() > 0.f) ? ECharacterState::Walk : ECharacterState::Idle;
    }
}

// 在本帧鼠标生效后结算；之后每帧只减少垂直偏移，回完清掉基准。
void AMyCharacter::UpdateRecoilRecovery(float DeltaTime)
{
    if (RecoilState == ERecoilState::PendingSettlement)
    {
        SettleRecoilRecovery();
        return;
    }

    if (RecoilState != ERecoilState::Recovering) return;

    RecoilOffset.X *= FMath::Exp(-RecoilRecoverySpeed * DeltaTime);
    if (RecoilOffset.X <= RecoilRecoveryTolerance)
    {
        RecoilOffset.X = 0.0;
        RecoilState = ERecoilState::Idle;
        RecoilStartPitch.Reset();
    }
}
