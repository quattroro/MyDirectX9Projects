// Fill out your copyright notice in the Description page of Project Settings.


#include "UBTService_AttackSelect.h"
#include "MonsterAITypes.h"
#include "Monster_Usurper.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"


UUBTService_AttackSelect::UUBTService_AttackSelect()
{
	NodeName = TEXT("Monster Attack Selector");
	Interval = 0.5f;
	RandomDeviation = 0.1f;
}


void UUBTService_AttackSelect::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	AAIController* AIController = OwnerComp.GetAIOwner();
	if (!BlackboardComp || !AIController)
	{
		return;
	}

	AActor* Monster = Cast<AActor>(AIController->GetPawn());
	if (!Monster)
	{
		return;
	}

    EMonsterCombatState CurCombatType = static_cast<EMonsterCombatState>(BlackboardComp->GetValueAsEnum(CombatTypeKey.SelectedKeyName));


    switch (CurCombatType)
    {
    case EMonsterCombatState::Combat:
        SelectNormalAttack(BlackboardComp, Monster);
        break;

    case EMonsterCombatState::Enrage:
        SelectFlyingAttack(BlackboardComp, Monster);
        break;

    case EMonsterCombatState::Flying:
        SelectEnrageAttack(BlackboardComp, Monster);
        break;
    }


	
}

void UUBTService_AttackSelect::SelectNormalAttack(UBlackboardComponent* BlackboardComp, AActor* Monster)
{
    //TargetActor는  AMonsterAIController::OnTargetPerceptionUpdated 함수에서 세팅된다.
    AActor* Target = Cast<AActor>(BlackboardComp->GetValueAsObject(TargetActorKey.SelectedKeyName));

    float DistanceToTarget = 0.f;
    if (Target)
    {
        DistanceToTarget = FVector::Dist(Monster->GetActorLocation(), Target->GetActorLocation());
    }

    // 타깃과 몬스터의 위치에 따라서 AttackType을 세팅한다.
    EMonsterAttackType CurrentType = static_cast<EMonsterAttackType>(BlackboardComp->GetValueAsEnum(AttackTypeKey.SelectedKeyName));
    EMonsterAttackType AttackType = EMonsterAttackType::AK_None;


    if (CurrentType == EMonsterAttackType::AK_None)
    {
        int Rand = FMath::RandRange(0, 2);

        if (Rand == 0)
        {
            AttackType = EMonsterAttackType::AK_Mouth;
        }
        else if (Rand == 1)
        {
            AttackType = EMonsterAttackType::AK_Crow;
        }
        else
        {
            AttackType = EMonsterAttackType::AK_Flame;
        }

        if (CurrentType != AttackType)
        {
            UE_LOG(LogTemp, Log, TEXT("Monster Attack Type: %d -> %d"), (int32)CurrentType, (int32)AttackType);
            BlackboardComp->SetValueAsEnum(AttackTypeKey.SelectedKeyName, static_cast<uint8>(AttackType));
            //BlackboardComp->SetValueAsInt(LoopCountKey.SelectedKeyName, LoopCount);
        }
    }
}

void UUBTService_AttackSelect::SelectFlyingAttack(UBlackboardComponent* BlackboardComp, AActor* Monster)
{
    //TargetActor는  AMonsterAIController::OnTargetPerceptionUpdated 함수에서 세팅된다.
    AActor* Target = Cast<AActor>(BlackboardComp->GetValueAsObject(TargetActorKey.SelectedKeyName));

    float DistanceToTarget = 0.f;
    if (Target)
    {
        DistanceToTarget = FVector::Dist(Monster->GetActorLocation(), Target->GetActorLocation());
    }

    // 타깃과 몬스터의 위치에 따라서 AttackType을 세팅한다.
    EMonsterFlyingAttackType CurrentType = static_cast<EMonsterFlyingAttackType>(BlackboardComp->GetValueAsEnum(AttackTypeKey.SelectedKeyName));
    EMonsterFlyingAttackType AttackType = EMonsterFlyingAttackType::Fly_AK_None;


    if (CurrentType == EMonsterFlyingAttackType::Fly_AK_None)
    {
        int Rand = FMath::RandRange(0, 2);

        if (Rand == 0)
        {
            AttackType = EMonsterFlyingAttackType::Fly_AK_Flame;
        }
        else
        {
            AttackType = EMonsterFlyingAttackType::Fly_AK_Glide;
        }


        if (CurrentType != AttackType)
        {
            UE_LOG(LogTemp, Log, TEXT("Monster Attack Type: %d -> %d"), (int32)CurrentType, (int32)AttackType);
            BlackboardComp->SetValueAsEnum(AttackTypeKey.SelectedKeyName, static_cast<uint8>(AttackType));
        }
    }
}

void UUBTService_AttackSelect::SelectEnrageAttack(UBlackboardComponent* BlackboardComp, AActor* Monster)
{

}