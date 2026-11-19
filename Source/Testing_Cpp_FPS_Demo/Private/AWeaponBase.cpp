#include "AWeaponBase.h"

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

void AWeaponBase::FireOneShot()
{
    PlayFireEffects();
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
