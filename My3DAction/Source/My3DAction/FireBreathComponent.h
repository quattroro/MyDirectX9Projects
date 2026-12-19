// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FireBreathComponent.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;
class USkeletalMeshComponent;

// 판정용 불덩이 하나. 나이아가라 파티클과 같은 운동식으로 움직인다.
struct FFireBreathPuff
{
    FVector Location = FVector::ZeroVector;
    FVector Velocity = FVector::ZeroVector;
    float Age = 0.f;
    float Travelled = 0.f; // 누적 이동 거리. 원뿔 퍼짐 반지름 계산용
};

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class MY3DACTION_API UFireBreathComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UFireBreathComponent();

    void StartBreath();
    void StopBreath();

    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction*
        ThisTickFunction) override;

protected:
    UPROPERTY(EditAnywhere, Category = "Fire Breath")
    TObjectPtr<UNiagaraSystem> FireSystem;

    UPROPERTY(EditAnywhere, Category = "Fire Breath")
    FName SocketName = TEXT("FireBreath");

    // --- 운동. 나이아가라 User Parameter로 그대로 넘어가므로 이펙트와 판정이 같은 값을 쓴다 ---
    UPROPERTY(EditAnywhere, Category = "Fire Breath|Motion", meta = (ClampMin = "0.0"))
    float Speed = 1600.f;

    UPROPERTY(EditAnywhere, Category = "Fire Breath|Motion", meta = (ClampMin = "0.0", ClampMax = "60.0"))
    float ConeAngleDeg = 10.f;

    UPROPERTY(EditAnywhere, Category = "Fire Breath|Motion", meta = (ClampMin = "0.05"))
    float Lifetime = 0.7f;

    UPROPERTY(EditAnywhere, Category = "Fire Breath|Motion", meta = (ClampMin = "0.0"))
    float Drag = 1.5f;

    // 위쪽(+Z) 가속도. 불길이 살짝 떠오르게 한다.
    UPROPERTY(EditAnywhere, Category = "Fire Breath|Motion")
    float Buoyancy = 150.f;

    // --- 판정 ---
    UPROPERTY(EditAnywhere, Category = "Fire Breath|Hit", meta = (ClampMin = "1.0"))
    float PuffsPerSecond = 30.f;

    // 입에서 막 나왔을 때의 판정 반지름. 멀어질수록 tan(ConeAngle)만큼 커진다.
    UPROPERTY(EditAnywhere, Category = "Fire Breath|Hit", meta = (ClampMin = "0.0"))
    float StartRadius = 20.f;

    // 수명 중 앞쪽 몇 %까지만 판정할지. 끝부분은 연기로 흐려지므로 제외한다.
    UPROPERTY(EditAnywhere, Category = "Fire Breath|Hit", meta = (ClampMin = "0.1", ClampMax = "1.0"))
    float HitWindow = 0.8f;

    UPROPERTY(EditAnywhere, Category = "Fire Breath|Hit", meta = (ClampMin = "0.0"))
    float DamagePerHit = 10.f;

    // 같은 대상이 다시 맞기까지의 최소 간격(초).
    UPROPERTY(EditAnywhere, Category = "Fire Breath|Hit", meta = (ClampMin = "0.0"))
    float HitInterval = 0.25f;

    // 벽이나 바닥에 닿은 불덩이는 거기서 소멸한다.
    UPROPERTY(EditAnywhere, Category = "Fire Breath|Hit")
    bool bStopAtWorld = true;

    UPROPERTY(EditAnywhere, Category = "Fire Breath|Debug")
    bool bDrawDebug = false;

private:
    USkeletalMeshComponent* GetOwnerMesh() const;
    bool GetSocketTransform(FTransform& Out) const;
    void SpawnPuffs(float DeltaTime);
    bool StepPuff(FFireBreathPuff& Puff, float Dt); // false면 소멸
    bool TryDamage(AActor* Target);

    UPROPERTY(Transient)
    TObjectPtr<UNiagaraComponent> ActiveFX;

    TArray<FFireBreathPuff> Puffs;
    TMap<TWeakObjectPtr<AActor>, float> LastHitTime;

    bool bEmitting = false;
    float SpawnAccumulator = 0.f;
    FTransform PrevSocketTransform;
    bool bHasPrevSocket = false;
};
