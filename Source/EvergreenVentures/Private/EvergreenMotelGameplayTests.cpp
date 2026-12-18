#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Editor.h"
#include "EvergreenBusinessSubsystem.h"
#include "EvergreenDoorInteractionComponent.h"
#include "EvergreenPlayerCharacter.h"
#include "EvergreenReceptionGameMode.h"
#include "EvergreenReceptionWidget.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Tests/AutomationEditorCommon.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "UnrealClient.h"

namespace
{
	class FMotelPlaythrough : public IAutomationLatentCommand
	{
	public:
		explicit FMotelPlaythrough(FAutomationTestBase& InTest) : Test(InTest)
		{
			Evidence = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("MotelEvidence"));
			IFileManager::Get().MakeDirectory(*Evidence, true);
		}

		virtual bool Update() override
		{
			UWorld* World = GEditor->PlayWorld;
			AEvergreenReceptionGameMode* Mode = World ? World->GetAuthGameMode<AEvergreenReceptionGameMode>() : nullptr;
			APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
			if (!Mode || !Controller)
			{
				if (FPlatformTime::Seconds() - ReadyAt > 12)
				{
					Test.AddError(TEXT("PIE did not start in the motel game mode."));
					return true;
				}
				return false;
			}
			if (FPlatformTime::Seconds() < ReadyAt)
			{
				return false;
			}

			AEvergreenPlayerCharacter* Player = Cast<AEvergreenPlayerCharacter>(Controller->GetPawn());
			switch (Step)
			{
			case 0:
				Test.TestNull(TEXT("The title screen precedes player spawn"), Player);
				Capture(TEXT("01-new-game"), true);
				Next(.5);
				return false;
			case 1:
				if (!Test.TestTrue(TEXT("Character creation starts a fresh motel campaign"),
					Mode->StartReception(Controller, TEXT("Reception Test"))))
				{
					return true;
				}
				Spawn = Controller->GetPawn()->GetActorLocation();
				Next(.8);
				return false;
			case 2:
				if (!Player) return true;
				Test.TestTrue(TEXT("The character remains still without input"),
					FVector::Dist2D(Player->GetActorLocation(), Spawn) < 1.0);
				Test.TestEqual(TEXT("The welcome objective stays open at idle"),
					static_cast<int32>(Mode->GetIntroduction()), static_cast<int32>(EReceptionIntroduction::Welcome));
				Capture(TEXT("02-reception-spawn"), true);
				Controller->SetControlRotation(FRotator::ZeroRotator);
				Key(Controller, EKeys::W, IE_Pressed);
				Next(.84);
				return false;
			case 3:
				Key(Controller, EKeys::W, IE_Released);
				Test.TestTrue(TEXT("W moves the character through the reception"), FVector::Dist2D(Player->GetActorLocation(), Spawn) > 55.0);
				Controller->SetControlRotation(FRotator(0, 25, 0));
				Next(.35);
				return false;
			case 4:
				Test.TestEqual(TEXT("Movement and camera rotation unlock the computer objective"),
					static_cast<int32>(Mode->GetIntroduction()), static_cast<int32>(EReceptionIntroduction::Computer));
				Player->TeleportTo(FVector(148, -204, 91), FRotator(0, 91, 0));
				Controller->SetControlRotation(FRotator(0, 91, 0));
				Key(Controller, EKeys::E, IE_Pressed);
				Next(.45);
				return false;
			case 5:
				Key(Controller, EKeys::E, IE_Released);
				Test.TestTrue(TEXT("E opens the actual front desk UI"), Mode->IsDeskOpen());
				Test.TestEqual(TEXT("Opening the workstation advances to operations review"),
					static_cast<int32>(Mode->GetIntroduction()), static_cast<int32>(EReceptionIntroduction::Upcoming));
				Capture(TEXT("03-front-desk"), true);
				Next(.45);
				return false;
			case 6:
				FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0));
				Test.TestFalse(TEXT("Escape closes the desk without opening pause"), Mode->IsDeskOpen() || World->IsPaused());
				if (Mode->IsDeskOpen()) Mode->CloseDesk();
				Test.TestEqual(TEXT("The arriving guest remains the next tutorial objective"),
					static_cast<int32>(Mode->GetIntroduction()), static_cast<int32>(EReceptionIntroduction::Upcoming));
				Next(.35);
				return false;
			case 7:
				Capture(TEXT("04-introduction-checkpoint"), true);
				Door = UseDoor(World, Player, TEXT("ReceptionEntrance"), FVector(681, 160, 92));
				if (!Door.IsValid())
				{
					Door = UseDoor(World, Player, TEXT("Glass_reception_entrance"), FVector(681, 160, 92));
				}
				Test.TestTrue(TEXT("The reception entrance exposes its reusable door interaction"), Door.IsValid());
				Next(.7);
				return false;
			case 8:
				if (Door.IsValid())
				{
					Test.TestTrue(TEXT("The glass reception entrance opens"), FMath::Abs(
						FMath::FindDeltaAngleDegrees(Door->GetActorRotation().Yaw, ClosedYaw)) > 70.0);
				}
				Controller->SetControlRotation(FRotator::ZeroRotator);
				Key(Controller, EKeys::W, IE_Pressed);
				Next(1.52);
				return false;
			case 9:
				Key(Controller, EKeys::W, IE_Released);
				Test.TestTrue(TEXT("Walking clears the reception entrance threshold"), Player->GetActorLocation().X > 832.0);
				if (Door.IsValid())
				{
					IEvergreenInteractable::Execute_Interact(Door->FindComponentByClass<UEvergreenDoorInteractionComponent>(), Player);
				}
				Next(.7);
				return false;
			case 10:
				if (Door.IsValid())
				{
					Test.TestTrue(TEXT("The entrance closes after crossing the threshold"),
						FMath::Abs(FMath::FindDeltaAngleDegrees(Door->GetActorRotation().Yaw, ClosedYaw)) < 2.0);
				}
				Door = UseDoor(World, Player, TEXT("Guest_room_101_door"), FVector(862, -826, 90));
				Test.TestTrue(TEXT("Guest room 101 exposes a working entry interaction"), Door.IsValid());
				Next(.7);
				return false;
			case 11:
				if (Door.IsValid())
				{
					Test.TestTrue(TEXT("A character capsule can enter furnished guest room 101"),
						SweepPlayer(Player, FVector(676, -826, 90)));
				}
				Capture(TEXT("05-room-entry"), true);
				Door = UseDoor(World, Player, TEXT("Supply_room_service_door"), FVector(-472, -1029, 90));
				Test.TestTrue(TEXT("The supplies room has an interactable door"), Door.IsValid());
				Next(.7);
				return false;
			case 12:
				if (Door.IsValid())
				{
					Test.TestTrue(TEXT("A character capsule can enter the supplies room"),
						SweepPlayer(Player, FVector(-318, -1029, 90)));
				}
				if (AActor* Supply = Find(World, TEXT("EvergreenInteractable=Supplies")))
				{
					FVector Inside = Supply->GetActorLocation();
					Inside.Z = 90;
					Player->TeleportTo(Inside, FRotator::ZeroRotator);
					Test.TestTrue(TEXT("The service station displays the motel's real inventory"), Mode->TryOpenDesk(Player));
					Capture(TEXT("06-supplies-inventory"), true);
				}
				else Test.AddError(TEXT("The supplies inventory interaction point is missing."));
				Next(.45);
				return false;
			case 13:
				Mode->CloseDesk();
				Player->TeleportTo(FVector(1062, -228, 91), FRotator(0, -90, 0));
				Controller->SetControlRotation(FRotator(0, -90, 0));
				Key(Controller, EKeys::W, IE_Pressed);
				Next(4.8);
				return false;
			case 14:
				Key(Controller, EKeys::W, IE_Released);
				UE_LOG(LogTemp, Display, TEXT("Stair traversal reached %s"), *Player->GetActorLocation().ToCompactString());
				Test.TestTrue(TEXT("Walking up the exterior stairs reaches the upper landing"),
					Player->GetActorLocation().Z > 370.0);
				Controller->SetControlRotation(FRotator(0, 180, 0));
				Key(Controller, EKeys::W, IE_Pressed);
				Next(1.30);
				return false;
			case 15:
				Key(Controller, EKeys::W, IE_Released);
				Test.TestTrue(TEXT("The upper connector leads onto the gallery"),
					Player->GetActorLocation().Z > 370.0 && Player->GetActorLocation().X < 935.0);
				Capture(TEXT("07-upper-gallery-play"), true);
				Next(.55);
				return false;
			default:
				break;
			}
			static const TCHAR* Cameras[] = {
				TEXT("EvergreenReceptionMenuCamera"), TEXT("Exteriorarrivalreference"), TEXT("Covereduppergalleryreference"),
				TEXT("Roadsidesignreference"), TEXT("Courtyardreference"), TEXT("Supplylanereference"), TEXT("Guestroomreference")
			};
			const int32 CameraIndex = (Step - 16) / 2;
			if (CameraIndex >= UE_ARRAY_COUNT(Cameras))
			{
				return true;
			}
			if ((Step - 16) % 2 == 0)
			{
				TArray<UUserWidget*> Widgets;
				UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UEvergreenReceptionWidget::StaticClass(), true);
				for (UUserWidget* Widget : Widgets) Widget->SetVisibility(ESlateVisibility::Collapsed);
				if (AActor* Camera = Find(World, Cameras[CameraIndex]))
				{
					Controller->SetViewTarget(Camera);
				}
			}
			else
			{
				Capture(FString::Printf(TEXT("view-%02d-%s"), CameraIndex + 1, Cameras[CameraIndex]), false);
			}
			Next(.8);
			return false;
		}

	private:
		static AActor* Find(UWorld* World, const TCHAR* Tag)
		{
			TArray<AActor*> Found;
			UGameplayStatics::GetAllActorsWithTag(World, FName(Tag), Found);
			return Found.IsEmpty() ? nullptr : Found[0];
		}

		AActor* UseDoor(UWorld* World, AEvergreenPlayerCharacter* Player, const TCHAR* Name, const FVector& Approach)
		{
			AActor* Target = Find(World, *FString::Printf(TEXT("EvergreenDoorId=%s"), Name));
			if (Target)
			{
				Player->TeleportTo(Approach, FRotator::ZeroRotator);
				ClosedYaw = Target->GetActorRotation().Yaw;
				if (UEvergreenDoorInteractionComponent* Component = Target->FindComponentByClass<UEvergreenDoorInteractionComponent>())
				{
					IEvergreenInteractable::Execute_Interact(Component, Player);
					return Target;
				}
			}
			return nullptr;
		}

		static bool SweepPlayer(AEvergreenPlayerCharacter* Player, const FVector& Goal)
		{
			FHitResult Hit;
			Player->SetActorLocation(Goal, true, &Hit);
			UE_LOG(LogTemp, Display, TEXT("Motel door clearance: goal %s, reached %s, hit %s"), *Goal.ToCompactString(),
				*Player->GetActorLocation().ToCompactString(), *GetNameSafe(Hit.GetActor()));
			return FVector::Dist2D(Player->GetActorLocation(), Goal) < 8.0;
		}

		static void Key(APlayerController* Controller, const FKey& Input, EInputEvent Event)
		{
			Controller->InputKey(FInputKeyParams(Input, Event, Event == IE_Released ? 0.0 : 1.0));
		}

		void Capture(const FString& Name, bool bIncludeUI) const
		{
			FScreenshotRequest::RequestScreenshot(Evidence / (Name + TEXT(".png")), bIncludeUI, false, false, FIntRect(), true);
		}

		void Next(double Seconds)
		{
			++Step;
			ReadyAt = FPlatformTime::Seconds() + Seconds;
		}

		FAutomationTestBase& Test;
		FString Evidence;
		FVector Spawn = FVector::ZeroVector;
		TWeakObjectPtr<AActor> Door;
		double ReadyAt = FPlatformTime::Seconds();
		double ClosedYaw = 0;
		int32 Step = 0;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEvergreenMotelGameplay, "Evergreen.Motel.Milestone",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEvergreenMotelGameplay::RunTest(const FString& Parameters)
{
	ULevelEditorPlaySettings* Settings = GetMutableDefault<ULevelEditorPlaySettings>();
	Settings->NewWindowWidth = 1440;
	Settings->NewWindowHeight = 810;
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/Evergreen/Maps/DesertLantern_Motel")));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FMotelPlaythrough(*this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
