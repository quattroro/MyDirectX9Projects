// Fill out your copyright notice in the Description page of Project Settings.


#include "MainCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "InputActionValue.h"
#include "Animation/AnimInstance.h"
#include "Monster_Usurper.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
AMainCharacter::AMainCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true; // Character moves in the direction of input...	
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f); // ...at this rotation rate

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 700.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f; // The camera follows at this distance behind the character	
	CameraBoom->bUsePawnControlRotation = true; // Rotate the arm based on the controller

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName); // Attach the camera to the end of the boom and let the boom adjust to match the controller orientation
	FollowCamera->bUsePawnControlRotation = false; // Camera does not rotate relative to arm

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)

}

// Called when the game starts or when spawned
void AMainCharacter::BeginPlay()
{
	// Call the base class  
	Super::BeginPlay();

	//Add Input Mapping Context
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}


	if (!TestMonster)
	{
		TestMonster = Cast<AMonster_Usurper>(UGameplayStatics::GetActorOfClass(GetWorld(), AMonster_Usurper::StaticClass()));
		UE_LOG(LogTemp, Log, TEXT("Find Monster"));
	}

	AttackCount = 0;
	IsBattleMode = false;
	Defence = false;



	// Sword 컴포넌트를 이름으로 찾아 Overlap 충돌 이벤트를 바인딩
	/*TArray<UStaticMeshComponent*> MeshComps;
	GetComponents<UStaticMeshComponent>(MeshComps);
	for (UStaticMeshComponent* Comp : MeshComps)
	{
		if (Comp->GetName() == TEXT("Sword"))
		{
			SwordMeshComp = Comp;
			SwordMeshComp->OnComponentBeginOverlap.AddDynamic(this, &AMainCharacter::OnSwordBeinOverlap);
			break;
		}
	}*/

    // SwordHitBox로 변경
    TArray<UBoxComponent*> MeshComps;
    GetComponents<UBoxComponent>(MeshComps);
    for (UBoxComponent* Comp : MeshComps)
    {
        if (Comp->GetName() == TEXT("CSwordHitBox"))
        {
            SwordHitBox = Comp;
            SwordHitBox->OnComponentBeginOverlap.AddDynamic(this, &AMainCharacter::OnSwordBeinOverlap);
            // 공격구간 (AttackNotifyState) 밖에서는 꺼둔다
            SwordHitBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            break;
        }
    }
   

    // 캐릭터 HitBox 충돌 감지
    {

    }
}


void AMainCharacter::Hit()
{

}

void AMainCharacter::EnableWeaponCollision()
{
	//UE_LOG(LogTemp, Log, TEXT("EnableWeaponCollision"));
	bWeaponCollisionEnable = true;
	bWeaponHasHitThisSwing = false;
    if (SwordHitBox)
    {
        SwordHitBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    }
}

void AMainCharacter::DisableWeaponCollision()
{
	//UE_LOG(LogTemp, Log, TEXT("DisableWeaponCollision"));
	bWeaponCollisionEnable = false;
    if (SwordHitBox)
    {
        SwordHitBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
}


// OverlappedComp -> 이벤트가 발생한 자기 자신의 컴포넌트
// OtherActor -> 자기 자신의 컴포넌트와 겹치게 된 상대 액터
// OthreComp -> 자기 자신의 컴포넌트와 겹치게 된 상대의 특정 컴포넌트
// OtherBodyIndex -> 상대 컴포넌트 내부에 여러 개의 특정 바디나 뼈대가 있을 경우의 인덱스(그런 구조의 컴포넌트가 아닌 경우 보통 0 또는 -1 값을 가진다.)
// bFromSweep -> 이동 중에 충돌이 발생하여 오버랩이 감지된 경우에는 true를 가지며 실제 스윕 충돌이고, false는 단순히 두 컴포넌트가 겹친 채로 스폰되었거나 텔레포트하여 겹친 경우
// SweepResult -> 충돌이 스윕 방식으로 감지된 경우에 한해 실제 충돌 지점의 위치, 표면 법선 등 상세한 충돌 데이터를 포함한다. bFromSweep이 false일때는 기본값 BlockingHit = false로 채워진다.
void AMainCharacter::OnSwordBeinOverlap(UPrimitiveComponent* OverlappedComp, AActor* OthreActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!bWeaponCollisionEnable || bWeaponHasHitThisSwing)
		return;


	AMonster_Usurper* monster = Cast<AMonster_Usurper>(OthreActor);
	if (monster)
	{
		// bFromSweep이 false인 순간 이동성 오버랩이라 SweepResult가 비어있으므로,
		// OtherComp(몬스터의 스켈레탈 메시)에서 검 위치와 가장 가까운 표면 지점을 직접 구한다.
		//FVector SwordLocation = SwordMeshComp->GetComponentLocation();
        FVector SwordLocation = SwordHitBox->GetComponentLocation();
		FVector ImpactPoint = SwordLocation;
		FVector ImpactNormal = FVector::UpVector;

		// UPrimitiveComponent::GetClosestPointOnCollision(Point, OutPoint)는 BoneName을 안 넘기면
		// PhysicsAsset의 '루트 바디' 하나(예: 골반)만 검사한다 (엔진 주석: "A name of NAME_None indicates 'root body'").
		// 그래서 머리를 때리든 다리를 때리든 항상 같은 body의 표면점을 반환했었다.
		// PhysicsAsset의 모든 바디를 대상으로 진짜 가장 가까운 지점을 찾으려면 GetClosestPointOnPhysicsAsset을 써야 한다.
		if (USkeletalMeshComponent* MonsterMesh = Cast<USkeletalMeshComponent>(OtherComp))
		{
			FClosestPointOnPhysicsAsset ClosestPoint;
			if (MonsterMesh->GetClosestPointOnPhysicsAsset(SwordLocation, ClosestPoint, true))
			{
				ImpactPoint = ClosestPoint.ClosestWorldPosition;
				ImpactNormal = ClosestPoint.Normal;
			}
		}
		else
		{
			OtherComp->GetClosestPointOnCollision(SwordLocation, ImpactPoint);
			ImpactNormal = (SwordLocation - ImpactPoint).GetSafeNormal();
		}

		monster->Hit(ImpactPoint, ImpactNormal);
		monster->ApplyDamage(50.f); // TODO: 무기 데미지 스탯 시스템이 생기면 고정값을 대체
		bWeaponHasHitThisSwing = true;
		UE_LOG(LogTemp, Log, TEXT("ImpactPoint = %s, ImpactNormal = %s"), *ImpactPoint.ToString(), *ImpactNormal.ToString());
	}
}

//////////////////////////////////////////////////////////////////////////
// Input

void AMainCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {

		//// Jumping
		//EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		//EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMainCharacter::Move);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMainCharacter::Look);

		EnhancedInputComponent->BindAction(RunAction, ETriggerEvent::Started, this, &AMainCharacter::BeginRunning);
		EnhancedInputComponent->BindAction(RunAction, ETriggerEvent::Completed, this, &AMainCharacter::StopRunning);

		EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Triggered, this, &AMainCharacter::Attack);


		EnhancedInputComponent->BindAction(DefenceAction, ETriggerEvent::Started, this, &AMainCharacter::BeginDefence);
		EnhancedInputComponent->BindAction(DefenceAction, ETriggerEvent::Completed, this, &AMainCharacter::StopDefence);

		EnhancedInputComponent->BindAction(RollAction, ETriggerEvent::Started, this, &AMainCharacter::Roll);

        EnhancedInputComponent->BindAction(ZoomAction, ETriggerEvent::Triggered, this, &AMainCharacter::Zoom);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

bool AMainCharacter::Attacking()
{
	bool bIsMontagePlaying = GetMesh()->GetAnimInstance()->Montage_IsPlaying(Attack1_Montage);
	bIsMontagePlaying |= GetMesh()->GetAnimInstance()->Montage_IsPlaying(Attack2_Montage);
	return bIsMontagePlaying;
}

bool AMainCharacter::Rolling() const
{
	const UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	return AnimInstance && Roll_Montage && AnimInstance->Montage_IsPlaying(Roll_Montage);
}

bool AMainCharacter::CanJumpInternal_Implementation() const
{
	return Super::CanJumpInternal_Implementation() && !Rolling();
}

void AMainCharacter::Roll()
{
	if (!Roll_Montage || Rolling() || Attacking() || GetCharacterMovement()->IsFalling())
		return;

	// 구르기는 캐릭터 정면으로만 이동한다.
	// 이동 입력이 있으면 그 방향으로 먼저 몸을 돌리고, 없으면 지금 바라보는 방향으로 구른다.
	// 같은 프레임 안에서 Roll 이벤트가 Move 이벤트보다 먼저 올 수 있어서
	// AddMovementInput 결과(Pending/LastMovementInput)에 기대지 않고 MoveAction 값을 직접 읽는다.
	// 액션 값은 이벤트가 발생하기 전에 이미 이번 프레임 값으로 갱신되어 있다.
	FVector RollDirection = FVector::ZeroVector;
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			if (UEnhancedPlayerInput* PlayerInput = Subsystem->GetPlayerInput())
			{
				// Move()와 같은 방식으로 카메라 기준 입력을 월드 방향으로 바꾼다.
				const FVector2D MovementVector = PlayerInput->GetActionValue(MoveAction).Get<FVector2D>();
				const FRotator YawRotation(0, Controller->GetControlRotation().Yaw, 0);
				RollDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X) * MovementVector.Y
					+ FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y) * MovementVector.X;
			}
		}
	}
	RollDirection.Z = 0.f;
	if (RollDirection.Normalize())
	{
		SetActorRotation(RollDirection.Rotation());
	}

	float Duration = GetMesh()->GetAnimInstance()->Montage_Play(Roll_Montage, 1.0f);
	if (Duration <= 0.f)
		return;

	Duration = 0.57;

	// 애니메이션은 제자리 구르기라서 이동은 CharacterMovement의 Root Motion Source로 준다.
	// LaunchCharacter는 지상 마찰/감속 때문에 거리가 일정하지 않고, AddMovementInput은 MaxWalkSpeed에 묶인다.
	// 몽타주 길이와 같은 시간 동안 RollDistance만큼 밀어서 애니메이션과 이동이 같이 끝나게 한다.
	TSharedPtr<FRootMotionSource_ConstantForce> RollForce = MakeShared<FRootMotionSource_ConstantForce>();
	RollForce->InstanceName = TEXT("Roll");
	RollForce->AccumulateMode = ERootMotionAccumulateMode::Override;
	RollForce->Priority = 5;
	RollForce->Force = GetActorForwardVector() * (RollDistance / Duration);
	RollForce->Duration = Duration;
	RollForce->StrengthOverTime = RollSpeedCurve;
	// Override 모드에서도 Z 속도는 유지해서, 구르다 낭떠러지를 벗어나면 중력으로 떨어지게 한다.
	RollForce->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	// 끝난 뒤 남은 속도로 미끄러지지 않도록 멈춘다.
	RollForce->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
	RollForce->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
	GetCharacterMovement()->ApplyRootMotionSource(RollForce);
}

void AMainCharacter::Attack()
{
	//UE_LOG(LogTemp, Log, TEXT("Attack %d"), AttackCount);

	if (Attacking() || Rolling())
		return;

	if (AttackCount == 0)
	{
		GetMesh()->GetAnimInstance()->Montage_Play(Attack1_Montage, 1.0f);
	}
	else if (AttackCount == 1)
	{
		GetMesh()->GetAnimInstance()->Montage_Play(Attack2_Montage, 1.0f);
	}
	
	AttackCount = (AttackCount + 1) % 2;

	/*AMonster_Usurper* monster = Cast<AMonster_Usurper>(TestMonster);
	if (monster)
	{
		UE_LOG(LogTemp, Log, TEXT("Player Monster Attack"));
		monster->Hit();
	}*/

	
}

void AMainCharacter::BeginRunning()
{
	if(!Defence)
		GetCharacterMovement()->MaxWalkSpeed = 800.f;
}

void AMainCharacter::StopRunning()
{
	if (!Defence)
		GetCharacterMovement()->MaxWalkSpeed = 500.f;
}

void AMainCharacter::BeginDefence()
{
	Defence = true;
	//GetCharacterMovement()->MaxWalkSpeed = 50.f;
	GetCharacterMovement()->bOrientRotationToMovement = false;
}
void AMainCharacter::StopDefence()
{
	Defence = false;
	//GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->bOrientRotationToMovement = true;
}

void AMainCharacter::Zoom(const FInputActionValue& Value)
{
    const float WheelDelta = Value.Get<float>();
    DestArmLength = FMath::Clamp(DestArmLength - WheelDelta * ZoomStep, MinArmLength, MaxArmLength);
}

void AMainCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, DestArmLength, DeltaTime, ZoomInterpSpeed);
}

void AMainCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr && !Defence && !Attacking() && !Rolling())
	{
		// find out which way is forward
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void AMainCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

float AMainCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor*
    DamageCauser)
{
    // 구르기 중에는 무적. 불뿜기를 피하는 수단이 된다.
    if (Rolling())
    {
        return 0.f;
    }

    const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
    UE_LOG(LogTemp, Log, TEXT("Player took %.1f damage from %s"), Applied, *GetNameSafe(DamageCauser));
    Hit();      // TODO: 체력 시스템이 생기면 여기서 체력 감소
    return Applied;
}