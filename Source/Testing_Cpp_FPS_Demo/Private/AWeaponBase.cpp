#include "AWeaponBase.h"
#include "MyCharacter.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"

AWeaponBase::AWeaponBase()
{
	PrimaryActorTick.bCanEverTick = true;

    Gun = CreateDefaultSubobject<USkeletalMeshComponent>("Gun");
    SetRootComponent(Gun);
    Gun->bCastDynamicShadow = false;

    Magazine = CreateDefaultSubobject<UStaticMeshComponent>("Magazine");
    Magazine->SetupAttachment(Gun, FName("Mag 1"));
    Magazine->bCastDynamicShadow = false;

    Stock = CreateDefaultSubobject<UStaticMeshComponent>("Stock");
    Stock->SetupAttachment(Gun, FName("Stock"));
    Stock->bCastDynamicShadow = false;

    Barrel = CreateDefaultSubobject<UStaticMeshComponent>("Barrel");
    Barrel->SetupAttachment(Gun, FName("Barrel"));
    Barrel->bCastDynamicShadow = false;

    Scope = CreateDefaultSubobject<UStaticMeshComponent>("Scope");
    Scope->SetupAttachment(Gun, FName("Lens"));
    Scope->bCastDynamicShadow = false;

    Sight = CreateDefaultSubobject<UStaticMeshComponent>("Sight");
    Sight->SetupAttachment(Gun, FName("Sight"));
    Sight->bCastDynamicShadow = false;
}

void AWeaponBase::BeginPlay()
{
	Super::BeginPlay();
}

void AWeaponBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AWeaponBase::AddRecoil()
{
    if (AMyCharacter* OwnerChar = Cast<AMyCharacter>(GetOwner()))
    {
        float YawRecoil = FMath::RandRange(YawRecoilLeft, YawRecoilRight);

        OwnerChar->ApplyRecoil(PitchRecoil, YawRecoil);
    }
}

bool AWeaponBase::CanFire()
{
    return CurrentState == EWeaponState::Idle && TotalAmmo > 0 && CurrentAmmo < MagSize;
}

void AWeaponBase::FireOneShot()
{
    if (CurrentAmmo <= 0)
    {
        GetWorldTimerManager().ClearTimer(FireTimerHandle);
        return;
    }

    PlayFireEffects();
    SpawnCasing();
    AddRecoil();
    FireTracing();
    PlayImpactEffects(HitResult);
    CurrentAmmo--;
}

void AWeaponBase::FireTracing()
{
    if (AMyCharacter* OwnerChar = Cast<AMyCharacter>(GetOwner()))
    {
        FVector Start;
        FVector Direction;
        OwnerChar->GetShotView(Start, Direction);

        //此处10000为测试用的硬编码，后续应更改为变量
        const FVector End = Start + Direction * 10000;

        //重要，如果不设置返回物理材质，命中没设置材质的物体时，不会返回材质的默认值而是返回空值，会导致函数PlayImpactEffects报错
        FCollisionQueryParams QueryParams;
        QueryParams.bReturnPhysicalMaterial = true;

        bool bHit = GetWorld()->LineTraceSingleByChannel(
            HitResult,
            Start,
            End,
            ECC_Visibility,
            QueryParams
        );
    }
    
}

FVector AWeaponBase::GetAimSocketLocation(AActor* WeaponActor)
{
    if (!WeaponActor)    return FVector::ZeroVector;

    USkeletalMeshComponent* MeshComp = WeaponActor->FindComponentByClass<USkeletalMeshComponent>();

    if (MeshComp) {
        return MeshComp->GetSocketLocation(FName("AimSocket"));
    }

    return FVector::ZeroVector;
}

void AWeaponBase::PlayFireEffects()
{
    PlayFireMontage();
    PlayFireSound();
    PlayMuzzleFlash();
}

void AWeaponBase::WeaponReload()
{
    if (AMyCharacter* OwnerChar = Cast<AMyCharacter>(GetOwner()))
    {
        CurrentState = EWeaponState::Reload;
        OwnerChar->PlayReloadMontage();
        PlayReloadMontage();
    }
}

void AWeaponBase::StartWeaponFire()
{
    if (CurrentAmmo > 0 && !GetWorldTimerManager().IsTimerActive(FireTimerHandle))
    {

        FireOneShot();

        GetWorldTimerManager().SetTimer(
            FireTimerHandle,//返回句柄
            this,//绑定对象
            &AWeaponBase::FireOneShot,//执行函数
            FireRate,//射速
            true//looping
        );
    }
}

void AWeaponBase::StopWeaponFire()
{
    GetWorldTimerManager().ClearTimer(FireTimerHandle);
}
