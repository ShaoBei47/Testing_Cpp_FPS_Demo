#include "MyCharacter.h"
#include "FireInterface.h"
#include "AWeaponBase.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"

AMyCharacter::AMyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

    ArmMesh = CreateDefaultSubobject<USkeletalMeshComponent>("ArmMesh");
    ArmMesh->SetupAttachment(GetCapsuleComponent());
    ArmMesh->bCastDynamicShadow = false;

    Camera = CreateDefaultSubobject<UCameraComponent>("Camera");
    Camera->SetupAttachment(ArmMesh, FName("Head"));
    Camera->bUsePawnControlRotation = true;



    UCharacterMovementComponent* MoveComp = GetCharacterMovement();
    if (MoveComp)
    {
        MoveComp->MaxWalkSpeed = 600.f;                     // 最大行走速度[reference:0]
        MoveComp->MaxAcceleration = 2048.f;                 // 最大加速度[reference:1]
        MoveComp->BrakingDecelerationWalking = 2048.f;      // 停止减速度
    }

}

void AMyCharacter::BeginPlay()
{
	Super::BeginPlay();
    // 将默认 Input Mapping Context 添加到本地玩家子系统
    if (APlayerController* PC = Cast<APlayerController>(Controller))
    {
        if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
        {
            Subsystem->AddMappingContext(DefaultMappingContext, 0);
        }
    }

    SpawnWeapon();

    if (Camera)  Camera->SetFieldOfView(DefaultFOV);
}

void AMyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

    if (Controller)
    {
        const FRotator Ctl = Controller->GetControlRotation();

        Camera->SetWorldRotation(FRotator(Ctl.Pitch, Ctl.Yaw, 0.f));
        ArmMesh->SetWorldRotation(FRotator(Ctl.Pitch, Ctl.Yaw, 0.f));
    }

    UpdatePlayerState();
    UpdateMoveSpeed();
    UpdateCameraFOV(DeltaTime);
}

void AMyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
    UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
    if (!EIC) return;

    // 绑定输入动作
    EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMyCharacter::Move);
    EIC->BindAction(MoveAction, ETriggerEvent::Completed, this, &AMyCharacter::MoveCompleted);
    EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMyCharacter::Look);
    EIC->BindAction(AimAction, ETriggerEvent::Started, this, &AMyCharacter::ToggleAim);
    EIC->BindAction(RunAction, ETriggerEvent::Started, this, &AMyCharacter::ToggleRun);
    EIC->BindAction(FireAction, ETriggerEvent::Started, this, &AMyCharacter::StartFire);
    EIC->BindAction(FireAction, ETriggerEvent::Completed, this, &AMyCharacter::StopFire);
    EIC->BindAction(FireAction, ETriggerEvent::Canceled, this, &AMyCharacter::StopFire);
}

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

void AMyCharacter::MoveCompleted(const FInputActionValue& Value)
{
    MoveX = 0.f;
    MoveY = 0.f;
    bIsRunning = false;
}

void AMyCharacter::Look(const FInputActionValue& Value) {
    const FVector2D LookAxis = Value.Get<FVector2D>();
    MouseSensitivity = UpdateMouseSensitivity(CurrentState);
    if (!Controller) return;
    AddControllerYawInput(LookAxis.X * MouseSensitivity);
    AddControllerPitchInput(LookAxis.Y * MouseSensitivity);
}

//瞄准
void AMyCharacter::ToggleAim(const FInputActionValue& Value) {
    bIsAiming = !bIsAiming;
}

//奔跑
void AMyCharacter::ToggleRun(const FInputActionValue& Value) 
{
    bIsRunning = !bIsRunning;
}

//开火
void AMyCharacter::StartFire(const FInputActionValue& Value)
{
    if (!bIsFiring && !bIsDead) 
    {
        if (CurrentState != ECharacterState::Run)
        {
            if (IFireInterface* FireInterface =
                Cast<IFireInterface>(CurrentFireTarget.Get()))
            {
                FireInterface->StartWeaponFire();
                bIsFiring = true;
            }
        }
    }
}

void AMyCharacter::StopFire(const FInputActionValue& Value)
{
    if (IFireInterface* FireInterface = Cast<IFireInterface>(CurrentWeapon.Get()))
    {
        FireInterface->StopWeaponFire();
    }

    bIsFiring = false;
    bPendingFire = false;
}

//更新玩家状态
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

//更新速度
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

//更新FOV
void AMyCharacter::UpdateCameraFOV(float DeltaTime)
{
    if (!Camera) return;

    const float TargetFOV = bIsAiming ? AimFOV : DefaultFOV;
    Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, TargetFOV, DeltaTime, AimInterpSpeed));
}

//更新灵敏度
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

//初始化武器
void AMyCharacter::SpawnWeapon()
{
    if (!StartingWeaponClass || !ArmMesh) return;

    FActorSpawnParameters Params;
    Params.Owner = this;
    Params.Instigator = this;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    CurrentWeapon = GetWorld()->SpawnActor<AWeaponBase>(
        StartingWeaponClass, GetActorTransform(), Params);

    CurrentFireTarget = CurrentWeapon.Get();

    if (CurrentWeapon)
    {
        CurrentWeapon->AttachToComponent(ArmMesh, FAttachmentTransformRules::SnapToTargetIncludingScale);
    }
}
