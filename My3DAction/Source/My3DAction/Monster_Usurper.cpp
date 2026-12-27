// Fill out your copyright notice in the Description page of Project Settings.


#include "Monster_Usurper.h"
#include "MonsterRangeDebugComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "MonsterUIWidget.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "EngineUtils.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "FireBreathComponent.h"

// Sets default values
AMonster_Usurper::AMonster_Usurper()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	//
	// --- 회전 정책 ---
	// bUseControllerRotationYaw는 쓰지 않는다. APawn::FaceRotation이 보간 없이 SetActorRotation을
	// 호출해 컨트롤 로테이션으로 즉시 스냅해버리기 때문이다(RotationRate가 무시된다).
	// 대신 CMC의 bUseControllerDesiredRotation을 쓰면 PhysicsRotation()이 RotationRate로 보간한다.
	//
	// bOrientRotationToMovement는 꺼둔다. 진행 방향으로 몸을 돌려버리면
	// BTTask_MonsterRetreat의 "정면을 유지한 채 뒤로 물러나기"가 성립하지 않는다.
	// 후퇴 중 몸통이 타겟을 향하는 것은 AIController의 SetFocus(..., Gameplay)가 만든
	// ControlRotation을 CMC가 따라가면서 이루어진다.
	//
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->bOrientRotationToMovement = false;
	MoveComp->bUseControllerDesiredRotation = true;
	MoveComp->RotationRate = FRotator(0.f, 180.f, 0.f);
	MoveComp->MaxWalkSpeed = 400.f;

	// 루트 모션이 있는 몽타주를 재생하는 동안에는 회전을 잠가 공격 방향을 커밋시킨다.
	// 현재 Usurper 애니메이션 18종은 전부 Enable Root Motion이 꺼져 있어서 이 플래그는
	// 사실상 동작하지 않는다. 나중에 루트 모션 공격을 넣을 때를 위한 사전 설정이다.
	MoveComp->bAllowPhysicsRotationDuringAnimRootMotion = false;

	// 디버그 시각화. 그리기 전용이라 게임플레이에는 영향이 없고,
	// Shipping 빌드에서는 ENABLE_DRAW_DEBUG가 꺼져 그리기 코드가 전부 빠진다.
	RangeDebugComp = CreateDefaultSubobject<UMonsterRangeDebugComponent>(TEXT("RangeDebugComp"));

    // 불뿜기 Comp (불뿜기 충돌처리)
    FireBreathComp = CreateDefaultSubobject<UFireBreathComponent>(TEXT("FireBreathComp"));

    Health = MaxHealth;
}

// Called when the game starts or when spawned
void AMonster_Usurper::BeginPlay()
{
	Super::BeginPlay();
	
	UMaterialInterface* BaseMat = GetMesh()->GetMaterial(0);
	DynamicMaterialInst = UMaterialInstanceDynamic::Create(BaseMat, this);
	GetMesh()->SetMaterial(0, DynamicMaterialInst);

	Health = MaxHealth;

    if (UWidgetComponent* WidgetComp = FindComponentByClass<UWidgetComponent>())
    {
        HealthWidget = Cast<UMonsterUIWidget>(WidgetComp->GetUserWidgetObject());
    }

    UpdateHealthUI();

	//UWorld* World = GetWorld();
	//if (!World) return;

	//// 찾고자 하는 월드 아웃라이너 상의 이름 (정확히 일치해야 합니다)
	//FString TargetName = TEXT("TestCube");

	//// 월드의 모든 액터를 순회하는 이터레이터(TActorIterator) 사용
	//for (TActorIterator<AActor> ActorItr(World); ActorItr; ++ActorItr)
	//{
	//	AActor* Actor = *ActorItr;

	//	// 에디터 상의 이름(Actor Label)이 우리가 찾는 이름과 같은지 확인
	//	if (Actor && Actor->GetActorLabel() == TargetName)
	//	{
	//		TestBox = Actor;
	//	}
	//	else if (Actor && Actor->GetActorLabel() == TEXT("TestCube2"))
	//	{
	//		TestBox2 = Actor;
	//	}
	//	else if (Actor && Actor->GetActorLabel() == TEXT("TestCube3"))
	//	{
	//		TestBox3 = Actor;
	//	}
	//}

  /*  TArray<USkeletalMeshComponent*> MeshComps;
    GetComponents<USkeletalMeshComponent>(MeshComps);
    for (USkeletalMeshComponent* Comp : MeshComps)
    {
        if (Comp->GetName() == TEXT("Sword"))
        {
            SwordMeshComp = Comp;
            SwordMeshComp->OnComponentBeginOverlap.AddDynamic(this, &AMainCharacter::OnSwordBeinOverlap);
            break;
        }
    }*/
    MonsterMeshComp = /*FindComponentByClass<USkeletalMeshComponent>();*/GetMesh();
    MonsterMeshComp->OnComponentBeginOverlap.AddDynamic(this, &AMonster_Usurper::OnMonsterAttackBeinOverlap);
}

void AMonster_Usurper::Die()
{
    if (FireBreathComp)
    {
        FireBreathComp->StopBreath();
    }

    // 재생중인 몽타주가 슬롯에서 상태머신을 덮어쓰지 않도록 정지
    if (UAnimInstance* AnimInst = GetMesh()->GetAnimInstance())
    {
        AnimInst->StopAllMontages(0.2f);
    }

    // AI 정지
    if (AAIController* AI = Cast<AAIController>(GetController()))
    {
        AI->StopMovement();
        if (AI->BrainComponent)
        {
            // "Dead"라는 사유와 함께 AI 로직을 중지
            AI->BrainComponent->StopLogic(TEXT("Dead"));
        }
    }

    GetCharacterMovement()->DisableMovement();

    // 플레이어가 시체에 막히지 않게 Pawn 채널만 무시
   // GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
}

void AMonster_Usurper::BeginFlying()
{

}

void AMonster_Usurper::EndFlying()
{

}

void AMonster_Usurper::UpdateHealthUI()
{
    if (HealthWidget)
    {
        HealthWidget->SetHealthPercent(GetHealthPercent());
    }

    // 죽으면 체력바를 숨긴다
    if (IsDead())
    {
        if (UWidgetComponent* WidgetComp = FindComponentByClass<UWidgetComponent>())
        {
            WidgetComp->SetVisibility(false);
        }
    }
}

void AMonster_Usurper::Hit(FVector pos, FVector dir)
{
	if (DynamicMaterialInst)
	{
		float T = GetWorld()->GetTimeSeconds();
		DynamicMaterialInst->SetScalarParameterValue(TEXT("HitTime"), T);
		DynamicMaterialInst->SetVectorParameterValue(TEXT("HitPos"), pos);
		DynamicMaterialInst->SetVectorParameterValue(TEXT("HitDir"), dir);


		float Check;
		FLinearColor CurrentColor;
		bool bFound = DynamicMaterialInst->GetScalarParameterValue(FName("HitTime"), Check);
		UE_LOG(LogTemp, Log, TEXT("HitTime set : found = %d, value = %f"), bFound, Check);
		bFound = DynamicMaterialInst->GetVectorParameterValue(FName("HitPos"), CurrentColor);
		UE_LOG(LogTemp, Log, TEXT("HitTime set : found = %d, value = %s"), bFound, *CurrentColor.ToString());
	}
}

void AMonster_Usurper::ApplyDamage(float DamageAmount)
{
	Health = FMath::Clamp(Health - DamageAmount, 0.f, MaxHealth);
    UpdateHealthUI();
	UE_LOG(LogTemp, Log, TEXT("ApplyDamage: -%f, Health = %f / %f"), DamageAmount, Health, MaxHealth);
}




//
// --- Head Look At ---
//
void AMonster_Usurper::SetLookAtTarget(AActor* NewTarget)
{
	LookAtTarget = NewTarget;
}

// 매 프레임 LookAt 노드에 먹일 값을 계산한다.
// 1. 머리 본의 현재 월드 위치를 기준으로 타겟까지의 방향을 구한다.
// 2. 액터 정면(= 머리 본의 기본 정면) 기준 상대 각도를 구해 MaxYaw/MaxPitch로 클램프한다.
//    -> 클램프하지 않으면 목이 꺾이는 각도까지 그대로 돌아가 버린다.
// 3. 한계각을 LookAtYawFalloff 이상 넘어서거나 타겟이 없거나 죽었으면 Alpha를 0으로 보낸다.
// 4. 최종 응시 지점을 메시 '컴포넌트 공간'으로 변환해 LookAtLocation에 기록한다.
//    (LookAt 노드는 LookAtTarget 본이 비어 있으면 LookAtLocation을 컴포넌트 공간으로 해석한다)
void AMonster_Usurper::UpdateLookAt(float DeltaTime)
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp)
	{
		return;
	}


   

   

    //build.cs 파일의 PublicDependencyModuleNames에 "AIModule"이 추가되어 있어야 컴파일 에러가 나지 않습니다.


	// LookAtBoneName = "Head" 초기값
	const FVector HeadWorldLocation = MeshComp->DoesSocketExist(LookAtBoneName)
		? MeshComp->GetSocketLocation(LookAtBoneName)
		: GetActorLocation();

	// GetActorRotation() -> AActor의 RootComponent의 현재 회전값을 리턴한다.
	FRotator ActorRotation = GetActorRotation();
	
	// 스켈레탈 메쉬의 회전값
	//USkeletalMeshComponent* MeshComp2 = FindComponentByClass<USkeletalMeshComponent>();
	if (MeshComp)
	{
		//ActorRotation = ActorRotation + MeshComp->GetComponentRotation();
		//UE_LOG(LogTemp, Log, TEXT("MeshRot = (%f, %f, %f)"), MeshComp->GetComponentRotation().Roll, MeshComp->GetComponentRotation().Pitch, MeshComp->GetComponentRotation().Yaw);
	}
	

	// 타겟이 없을 때의 기본값: 정면을 본다(= Alpha가 0으로 빠지므로 실제로는 원본 포즈).
	FVector DesiredWorldLocation = HeadWorldLocation + ActorRotation.Vector() * 500.f;
	float DesiredAlpha = 0.f;

	AActor* Target = LookAtTarget.Get();
	if (Target && !IsDead())
	{
		// 타겟의 위치
		const FVector TargetWorldLocation = Target->GetActorLocation() + FVector(0.f, LookAtTargetZOffset, 0.0f);
		//  머리에서 타겟으로 향하는 방향
		const FVector ToTarget = TargetWorldLocation - HeadWorldLocation;

		/*if (TestBox3)
		{
			TestBox3->SetActorLocation(Target->GetActorLocation() + FVector(0.f, LookAtTargetZOffset, 0.0f));
		}*/

		if (!ToTarget.IsNearlyZero())
		{
			// 액터 정면 기준 상대 각도
			const FRotator DeltaRotation = (ToTarget.Rotation() - ActorRotation).GetNormalized();

			

			const FRotator ClampedDelta(
				FMath::Clamp(DeltaRotation.Pitch, -LookAtMaxPitch, LookAtMaxPitch),
				FMath::Clamp(DeltaRotation.Yaw, -LookAtMaxYaw, LookAtMaxYaw),
				0.f);

			FRotator ResulRotation = (ActorRotation + ClampedDelta);

			//UE_LOG(LogTemp, Log, TEXT("DeltaRotation = (%f, %f, %f)"), DeltaRotation.Roll, DeltaRotation.Pitch, DeltaRotation.Yaw);
			//UE_LOG(LogTemp, Log, TEXT("ClampedDelta = (%f, %f, %f)"), ClampedDelta.Roll, ClampedDelta.Pitch, ClampedDelta.Yaw);
			//UE_LOG(LogTemp, Log, TEXT("ResulRotation = (%f, %f, %f)"), ResulRotation.Roll, ResulRotation.Pitch, ResulRotation.Yaw);

			DesiredWorldLocation = HeadWorldLocation + (ActorRotation + ClampedDelta).Vector() * ToTarget.Size();

			// 등 뒤로 완전히 넘어가면 목을 한계각에 붙여두지 말고 정면으로 복귀시킨다.
			const float YawOvershoot = FMath::Abs(DeltaRotation.Yaw) - LookAtMaxYaw;
			DesiredAlpha = (LookAtYawFalloff > KINDA_SMALL_NUMBER)
				? 1.f - FMath::Clamp(YawOvershoot / LookAtYawFalloff, 0.f, 1.f)
				: (YawOvershoot > 0.f ? 0.f : 1.f);
		}
	}

    // 현재 공격중이고 공격 액션이 불뿜기면 머리 LookAt을 수행하지 않는다.
    AAIController* AIController = Cast<AAIController>(GetController());
    if (AIController)
    {
        UBlackboardComponent* BlackboardComp = AIController->GetBlackboardComponent();
        if (BlackboardComp)
        {
            //언리얼 엔진의 Cast<>는 UObject 계열의 클래스 포인터끼리 형변환할 때만 사용하는 전용 함수이기 때문에 static_cast를 사용한다.
            EMonsterCombatState CombatState = static_cast<EMonsterCombatState>(BlackboardComp->GetValueAsEnum(FName("CombatState")));
            EMonsterAttackType AttackState = static_cast<EMonsterAttackType>(BlackboardComp->GetValueAsEnum(FName("AttackType")));


            if (CombatState == EMonsterCombatState::Combat
                && AttackState == EMonsterAttackType::AK_Flame)
            {
                DesiredAlpha = 0;
            }
        }
    }

	LookAtAlpha = FMath::FInterpTo(LookAtAlpha, DesiredAlpha, DeltaTime, LookAtBlendSpeed);
	// LookAtLocation은 어떻게 사용되는가.
	//LookAtLocation = MeshComp->GetComponentTransform().InverseTransformPosition(DesiredWorldLocation);

	LookAtLocation = DesiredWorldLocation;

}

// Called every frame
void AMonster_Usurper::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if(EnableLookAt)
		UpdateLookAt(DeltaTime);
}


void AMonster_Usurper::OnMonsterAttackBeinOverlap(UPrimitiveComponent* OverlappedComp, AActor* OthreActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{

    UE_LOG(LogTemp, Log, TEXT("Monster Attack Hit : %s"), *OthreActor->GetName());
    //UE_LOG(LogTemp, Log, TEXT("ImpactPoint = %s, ImpactNormal = %s"), *ImpactPoint.ToString(), *ImpactNormal.ToString());

    //if (!bWeaponCollisionEnable || bWeaponHasHitThisSwing)
    //    return;


    //AMonster_Usurper* monster = Cast<AMonster_Usurper>(OthreActor);
    //if (monster)
    //{
    //    // bFromSweep이 false인 순간 이동성 오버랩이라 SweepResult가 비어있으므로,
    //    // OtherComp(몬스터의 스켈레탈 메시)에서 검 위치와 가장 가까운 표면 지점을 직접 구한다.
    //    //FVector SwordLocation = SwordMeshComp->GetComponentLocation();
    //    FVector SwordLocation = SwordHitBox->GetComponentLocation();
    //    FVector ImpactPoint = SwordLocation;
    //    FVector ImpactNormal = FVector::UpVector;

    //    // UPrimitiveComponent::GetClosestPointOnCollision(Point, OutPoint)는 BoneName을 안 넘기면
    //    // PhysicsAsset의 '루트 바디' 하나(예: 골반)만 검사한다 (엔진 주석: "A name of NAME_None indicates 'root body'").
    //    // 그래서 머리를 때리든 다리를 때리든 항상 같은 body의 표면점을 반환했었다.
    //    // PhysicsAsset의 모든 바디를 대상으로 진짜 가장 가까운 지점을 찾으려면 GetClosestPointOnPhysicsAsset을 써야 한다.
    //    if (USkeletalMeshComponent* MonsterMesh = Cast<USkeletalMeshComponent>(OtherComp))
    //    {
    //        FClosestPointOnPhysicsAsset ClosestPoint;
    //        if (MonsterMesh->GetClosestPointOnPhysicsAsset(SwordLocation, ClosestPoint, true))
    //        {
    //            ImpactPoint = ClosestPoint.ClosestWorldPosition;
    //            ImpactNormal = ClosestPoint.Normal;
    //        }
    //    }
    //    else
    //    {
    //        OtherComp->GetClosestPointOnCollision(SwordLocation, ImpactPoint);
    //        ImpactNormal = (SwordLocation - ImpactPoint).GetSafeNormal();
    //    }

    //    monster->Hit(ImpactPoint, ImpactNormal);
    //    monster->ApplyDamage(50.f); // TODO: 무기 데미지 스탯 시스템이 생기면 고정값을 대체
    //    bWeaponHasHitThisSwing = true;
    //    UE_LOG(LogTemp, Log, TEXT("ImpactPoint = %s, ImpactNormal = %s"), *ImpactPoint.ToString(), *ImpactNormal.ToString());
    //}
}


//
// 해당 함수는 PlayerController가 Player를 possess할 때 호출되는 함수이기 때문에 여기서는 호출되지 않는다.
//void AMonster_Usurper::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
//{
//	UE_LOG(LogTemp, Log, TEXT("Binding?"));
//	Super::SetupPlayerInputComponent(PlayerInputComponent);
//	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) 
//	{
//		UE_LOG(LogTemp, Log, TEXT("Binding?"));
//		EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Triggered, this, &AMonster_Usurper::TestTrigger);
//	}
//}

