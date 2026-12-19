#include "FireBreathComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "GameFramework/Character.h"
#include "GameFramework/DamageType.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"

static TAutoConsoleVariable<int32> CVarFireBreathDebug(
    TEXT("Monster.Debug.FireBreath"), 0,
    TEXT("1이면 불뿜기 판정용 불덩이를 구체로 그린다."));

UFireBreathComponent::UFireBreathComponent()
{
    // 이 객체가 평생 틱을 할 수 있는지를 정하는 스위치예요
    PrimaryComponentTick.bCanEverTick = true;
    // Tick은 불뿜기 중에만 켠다
    PrimaryComponentTick.bStartWithTickEnabled = false;     
    // 애니메이션이 갱신된 뒤의 소켓 위치를 읽어야 한다.
    PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

USkeletalMeshComponent* UFireBreathComponent::GetOwnerMesh() const
{
    const ACharacter* Character = Cast<ACharacter>(GetOwner());
    return Character ? Character->GetMesh() : nullptr;
}

bool UFireBreathComponent::GetSocketTransform(FTransform& Out) const
{
    USkeletalMeshComponent* Mesh = GetOwnerMesh();
    if (!Mesh || !Mesh->DoesSocketExist(SocketName))
    {
        return false;
    }
    Out = Mesh->GetSocketTransform(SocketName, RTS_World);
    return true;
}

// 불뿜기 시작 UAnimNotifyState_FireBreath 에서 실행된다.
void UFireBreathComponent::StartBreath()
{
    bEmitting = true;
    bHasPrevSocket = false;
    SpawnAccumulator = 0.f;
    LastHitTime.Reset();
    SetComponentTickEnabled(true);

    USkeletalMeshComponent* Mesh = GetOwnerMesh();
    if (!FireSystem || !Mesh)
    {
        return;
    }

    // 자동 활성화를 끄고 값을 먼저 넣은 뒤 켠다. 첫 파티클부터 판정과 같은 값으로 날아가게 하기 위해서다.
    ActiveFX = UNiagaraFunctionLibrary::SpawnSystemAttached(
        FireSystem, Mesh, SocketName, FVector::ZeroVector, FRotator::ZeroRotator,
        EAttachLocation::SnapToTarget, /*bAutoDestroy*/ true, /*bAutoActivate*/ false);

    if (ActiveFX)
    {
        ActiveFX->SetVariableFloat(TEXT("FireSpeed"), Speed);
        ActiveFX->SetVariableFloat(TEXT("FireConeAngle"), ConeAngleDeg);
        ActiveFX->SetVariableFloat(TEXT("FireLifetime"), Lifetime);
        ActiveFX->SetVariableFloat(TEXT("FireDrag"), Drag);
        ActiveFX->SetVariableVec3(TEXT("FireGravity"), FVector(0.f, 0.f, Buoyancy));
        ActiveFX->Activate(true);
    }
}

void UFireBreathComponent::StopBreath()
{
    bEmitting = false;
    if (ActiveFX)
    {
        // 새 파티클만 멈추고 이미 나간 불길은 수명대로 사라진다. bAutoDestroy라 끝나면 알아서 정리된다.
        ActiveFX->Deactivate();
        ActiveFX = nullptr;
    }
    // 이미 날아간 불덩이는 Tick에서 수명이 다할 때까지 계속 판정한다. 화면에 남은 불도 뜨겁다.
}

void UFireBreathComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction*
    ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    // 1. 이미 날아가는 불덩이를 한 프레임 진행
    for (int32 i = Puffs.Num() - 1; i >= 0; --i)
    {
        if (!StepPuff(Puffs[i], DeltaTime))
        {
            Puffs.RemoveAtSwap(i);
        }
    }

    // 2. 이번 프레임에 새로 나오는 불덩이
    if (bEmitting)
    {
        SpawnPuffs(DeltaTime);
    }

    // 3. 방출도 끝났고 생성된 불덩이들도 없으면 Tick을 끈다.
    if (!bEmitting && Puffs.Num() == 0)
    {
        SetComponentTickEnabled(false);
    }
}

void UFireBreathComponent::SpawnPuffs(float DeltaTime)
{
    FTransform Current;
    if (!GetSocketTransform(Current))
    {
        return;
    }
    if (!bHasPrevSocket)
    {
        PrevSocketTransform = Current;
        bHasPrevSocket = true;
    }

    const float Interval = 1.f / FMath::Max(PuffsPerSecond, 1.f);
    SpawnAccumulator += DeltaTime;

    while (SpawnAccumulator >= Interval)
    {
        SpawnAccumulator -= Interval;

        // 이 불덩이가 생긴 순간부터 프레임 끝까지 남은 시간.
        // 지난 프레임 소켓과 이번 프레임 소켓 사이를 보간해서, 고개를 빨리 돌려도 판정이 듬성듬성 끊기지 않게한다.
        const float Leftover = FMath::Min(SpawnAccumulator, DeltaTime);
        const float Alpha = DeltaTime > 0.f ? 1.f - Leftover / DeltaTime : 1.f;

        FTransform SpawnTransform;
        SpawnTransform.Blend(PrevSocketTransform, Current, Alpha);

        FFireBreathPuff Puff;
        Puff.Location = SpawnTransform.GetLocation();
        Puff.Velocity = SpawnTransform.GetRotation().GetForwardVector() * Speed;        // 소켓 X축

        if (StepPuff(Puff, Leftover))
        {
            Puffs.Add(Puff);
        }
    }

    PrevSocketTransform = Current;
}

bool UFireBreathComponent::StepPuff(FFireBreathPuff& Puff, float Dt)
{
    UWorld* World = GetWorld();
    const FVector Start = Puff.Location;

    // 나이아가라 Drag / Gravity Force와 같은 운동식(프레임 단위 근사)
    Puff.Velocity *= FMath::Max(0.f, 1.f - Drag * Dt);
    Puff.Velocity.Z += Buoyancy * Dt;
    FVector End = Start + Puff.Velocity * Dt;
    Puff.Age += Dt;

    bool bAlive = Puff.Age < Lifetime * HitWindow;

    // 몬스터 자신은 무시한다.
    FCollisionQueryParams Params(SCENE_QUERY_STAT(FireBreath), false, GetOwner());

    // 벽이나 바닥에 닿으면 거기서 멈춘다
    if (bStopAtWorld)
    {
        FCollisionObjectQueryParams WorldObjects;
        WorldObjects.AddObjectTypesToQuery(ECC_WorldStatic);
        WorldObjects.AddObjectTypesToQuery(ECC_WorldDynamic);

        FHitResult WallHit;
        if (World->LineTraceSingleByObjectType(WallHit, Start, End, WorldObjects, Params))
        {
            End = WallHit.Location;
            bAlive = false;
        }
    }

    Puff.Travelled += FVector::Dist(Start, End);
    Puff.Location = End;

    const float Radius = StartRadius + Puff.Travelled * FMath::Tan(FMath::DegreesToRadians(ConeAngleDeg));

    // Overlap이 아니라 Sweep을 쓰는 이유 
    // 속도 1600이면 60fps에서 한 프레임에 27유닛씩 점프해요. 새 위치에서 Overlap만 하면 점프 사이에 낀 얇은 대상을 놓칠 수 있어서
    // 이전 위치에서 새 위치까지 경로 전체를 검사하는 Sweep을 사용한다.
    TArray<FHitResult> Hits;
    World->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity,
        FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Radius), Params);

    bool bDamaged = false;
    for (const FHitResult& Hit : Hits)
    {
        bDamaged |= TryDamage(Hit.GetActor());
    }

#if ENABLE_DRAW_DEBUG
    if (bDrawDebug || CVarFireBreathDebug.GetValueOnGameThread() > 0)
    {
        DrawDebugSphere(World, End, Radius, 8, bDamaged ? FColor::Red : FColor::Orange);
    }
#endif

    return bAlive;
}

bool UFireBreathComponent::TryDamage(AActor* Target)
{
    // 플레이어만 맞는다. 같은 Pawn 채널의 다른 몬스터는 무시
    const APawn* Pawn = Cast<APawn>(Target);
    if (!Pawn || !Pawn->IsPlayerControlled())
    {
        return false;
    }

    // 한번에 너무 많이 피격당하지 않도록 한다 초당 4번 히트
    // TMap<TWeakObjectPtr<AActor> TWeakObjectPtr로 사용한건 대상이 도중에 파괴되어도 잘못된 포인터를 들고 있지 않게 하기 위해서다. 
    const float Now = GetWorld()->GetTimeSeconds();
    if (const float* Last = LastHitTime.Find(Target))
    {
        if (Now - *Last < HitInterval)
        {
            return false;
        }
    }
    LastHitTime.Add(Target, Now);

    // UGameplayStatics::ApplyDamage는 엔진 표준 경로. 대상의 TakeDamage()를 호출한다.
    UGameplayStatics::ApplyDamage(Target, DamagePerHit,
        GetOwner()->GetInstigatorController(), GetOwner(), UDamageType::StaticClass());
    return true;
}