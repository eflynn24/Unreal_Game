#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EvergreenBusinessTypes.h"
#include "EvergreenProofOfConceptWidget.generated.h"

class UButton;
class UTextBlock;
class UVerticalBox;
class UEvergreenBusinessSubsystem;

UCLASS()
class EVERGREENVENTURES_API UEvergreenProofOfConceptWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Configure(UEvergreenBusinessSubsystem* InSubsystem, FName InBusinessId);
	void CloseFromPlayer();
	virtual void NativeConstruct() override;

private:
	void AddActionButton(UVerticalBox* Box, const FText& Label, UButton*& OutButton);
	void RefreshStatus(const FText& Result = FText());
	FGuid FindReservation(EBusinessReservationStatus Status) const;
	FGuid FindHousekeeper() const;

	UFUNCTION() void OnPrepareRoom();
	UFUNCTION() void OnCreateReservation();
	UFUNCTION() void OnCheckIn();
	UFUNCTION() void OnCheckOut();
	UFUNCTION() void OnRestockSupplies();
	UFUNCTION() void OnHireHousekeeper();
	UFUNCTION() void OnAssignHousekeeper();
	UFUNCTION() void OnSaveCampaign();
	UFUNCTION() void OnReloadCampaign();
	UFUNCTION() void OnClose();

	UPROPERTY(Transient)
	TObjectPtr<UEvergreenBusinessSubsystem> BusinessSubsystem;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusText;

	FName BusinessId = NAME_None;
};
