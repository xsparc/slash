#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Pawns/Bird.h"
#include "Characters/SlashCharacter.h"
#include "Items/Item.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PawnMovementComponent.h"
#include <limits>

// These tests create real engine actors without any project Content assets.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlashActorConstructionTest, "Slash.Actors.Construction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSlashActorConstructionTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Transient world"), World)) return false;
	ABird* Bird = World->SpawnActor<ABird>();
	ASlashCharacter* Character = World->SpawnActor<ASlashCharacter>();
	AItem* Item = World->SpawnActor<AItem>();
	TestNotNull(TEXT("Bird"), Bird);
	TestNotNull(TEXT("Character"), Character);
	TestNotNull(TEXT("Item"), Item);
	if (Bird && Character && Item)
	{
		TestNotNull(TEXT("Bird capsule root"), Cast<UCapsuleComponent>(Bird->GetRootComponent()));
		TestNotNull(TEXT("Bird movement"), Bird->FindComponentByClass<UPawnMovementComponent>());
		TestNotNull(TEXT("Character capsule"), Character->GetCapsuleComponent());
		TestNotNull(TEXT("Item mesh root"), Cast<UStaticMeshComponent>(Item->GetRootComponent()));
		UEnhancedInputComponent* Enhanced = NewObject<UEnhancedInputComponent>(Bird);
		Bird->SetupPlayerInputComponent(Enhanced);
		TestEqual(TEXT("Missing action assets bind nothing"), Enhanced->GetActionEventBindings().Num(), 0);
		Bird->SetupPlayerInputComponent(NewObject<UInputComponent>(Bird));
		Bird->PawnClientRestart(); // No controller or mapping asset: must be harmless.
	}
	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlashBirdInputTest, "Slash.Actors.BirdInput",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSlashBirdInputTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Transient world"), World)) return false;
	ABird* Bird = World->SpawnActor<ABird>();
	APlayerController* Controller = World->SpawnActor<APlayerController>();
	if (!TestNotNull(TEXT("Bird"), Bird) || !TestNotNull(TEXT("Controller"), Controller))
	{
		World->DestroyWorld(false);
		return false;
	}
	Bird->Move(FInputActionValue(1.f));
	TestTrue(TEXT("Unpossessed input ignored"), Bird->ConsumeMovementInputVector().IsZero());
	Controller->Possess(Bird);
	Bird->Move(FInputActionValue(0.5f));
	TestTrue(TEXT("Analog movement retained"), Bird->ConsumeMovementInputVector().Equals(FVector(0.5f, 0.f, 0.f)));
	Bird->SetActorRotation(FRotator(0.f, 90.f, 0.f));
	Bird->Move(FInputActionValue(2.f));
	TestTrue(TEXT("Movement follows heading and clamps"), Bird->ConsumeMovementInputVector().Equals(FVector(0.f, 1.f, 0.f)));
	Bird->Move(FInputActionValue(-1.f));
	TestTrue(TEXT("Reverse movement"), Bird->ConsumeMovementInputVector().Equals(FVector(0.f, -1.f, 0.f)));
	Bird->Move(FInputActionValue(std::numeric_limits<float>::quiet_NaN()));
	Bird->Move(FInputActionValue(std::numeric_limits<float>::infinity()));
	TestTrue(TEXT("Nonfinite input ignored"), Bird->ConsumeMovementInputVector().IsZero());
	Bird->MoveAction = NewObject<UInputAction>(Bird);
	Bird->MoveAction->ValueType = EInputActionValueType::Axis1D;
	Bird->LookAction = NewObject<UInputAction>(Bird);
	Bird->LookAction->ValueType = EInputActionValueType::Axis2D;
	UEnhancedInputComponent* Enhanced = NewObject<UEnhancedInputComponent>(Bird);
	Bird->SetupPlayerInputComponent(Enhanced);
	TestEqual(TEXT("Configured actions bind"), Enhanced->GetActionEventBindings().Num(), 2);

	ULocalPlayer* Player = NewObject<ULocalPlayer>(GEngine);
	Player->PlayerAdded(nullptr, 0);
	Controller->PlayerInput = NewObject<UEnhancedPlayerInput>(Controller);
	Controller->SetPlayer(Player);
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player);
	if (TestNotNull(TEXT("Local input subsystem"), Subsystem))
	{
		Bird->BirdMappingContext = NewObject<UInputMappingContext>(Bird);
		Bird->RefreshMappingContext();
		TestTrue(TEXT("Mapping installed after possession"), Subsystem->HasMappingContext(Bird->BirdMappingContext));
		UInputMappingContext* Other = NewObject<UInputMappingContext>(Player);
		Subsystem->AddMappingContext(Other, 5);
		Bird->RefreshMappingContext();
		TestTrue(TEXT("Restart retains mapping"), Subsystem->HasMappingContext(Bird->BirdMappingContext));
		Controller->UnPossess();
		TestFalse(TEXT("Unpossession removes owned mapping"), Subsystem->HasMappingContext(Bird->BirdMappingContext));
		TestTrue(TEXT("Other mappings preserved"), Subsystem->HasMappingContext(Other));
		Subsystem->RemoveMappingContext(Other);
	}
	Player->PlayerRemoved();
	World->DestroyWorld(false);
	return true;
}

#endif
