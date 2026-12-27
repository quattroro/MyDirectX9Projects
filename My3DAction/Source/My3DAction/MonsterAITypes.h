// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MonsterAITypes.generated.h"

// 몬스터의 전투 상태. Blackboard의 CombatState 키(Enum)로 사용된다.
UENUM(BlueprintType)
enum class EMonsterCombatState : uint8
{
	Passive		UMETA(DisplayName = "Passive"),     // 평시 상태
	Alert		UMETA(DisplayName = "Alert"),		// 포효 전환 구간
	Combat		UMETA(DisplayName = "Combat"),      // 전투 상태
	Enrage		UMETA(DisplayName = "Enrage"),      // 분노 상태
    Flying		UMETA(DisplayName = "Flying")       // 날기 상태
};


UENUM(BlueprintType)
enum class EMonsterAttackType : uint8
{
	AK_None		UMETA(DisplayName = "AK_None"),
	AK_Mouth	UMETA(DisplayName = "AK_Mouth"),	// 깨물기 공격
	AK_Crow		UMETA(DisplayName = "AK_Crow"),		// 대쉬 할퀴기
	AK_Flame	UMETA(DisplayName = "AK_Flame"),	// 불 뿜기
};


UENUM(BlueprintType)
enum class EMonsterFlyingAttackType : uint8
{
    Fly_AK_None     UMETA(DisplayName = "Fly_AK_None"),
    Fly_AK_Glide    UMETA(DisplayName = "Fly_AK_Glide"),	// 불 뿜기
    Fly_AK_Flame	UMETA(DisplayName = "Fly_AK_Flame")	// 불 뿜기
};

UENUM(BlueprintType)
enum class EMonsterEnrageAttackType : uint8
{
    Enrage_AK_None		UMETA(DisplayName = "Enrage_AK_None"),
    Enrage_AK_Mouth	    UMETA(DisplayName = "Enrage_AK_Mouth"),	// 깨물기 공격
    Enrage_AK_Crow		UMETA(DisplayName = "Enrage_AK_Crow"),		// 대쉬 할퀴기
    Enrage_AK_Flame	    UMETA(DisplayName = "Enrage_AK_Flame"),	// 불 뿜기
};


// 후퇴 이동 방식. BTTask_MonsterRetreat의 MoveMode 프로퍼티로 사용된다.
UENUM(BlueprintType)
enum class ERetreatMoveMode : uint8
{
	Backstep	UMETA(DisplayName = "Backstep"),	// 네비메시를 따라 뒤로 걸어서 물러난다
	BackJump	UMETA(DisplayName = "BackJump")		// LaunchCharacter 임펄스로 뒤로 도약한다
};

// 움직임 모드
UENUM(BlueprintType)
enum class EMonsterMovementMode : uint8
{
    Grounded	UMETA(DisplayName = "Grounded"),	// 네비메시를 따라 뒤로 걸어서 물러난다
    Flying  	UMETA(DisplayName = "Flying")		// LaunchCharacter 임펄스로 뒤로 도약한다
};