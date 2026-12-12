#include "EvergreenBusinessSubsystem.h"
#include "Kismet/GameplayStatics.h"

const FString UEvergreenBusinessSubsystem::CampaignSlotName(TEXT("EvergreenCampaign_01"));

void UEvergreenBusinessSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	CampaignState = Cast<UEvergreenCampaignSave>(UGameplayStatics::LoadGameFromSlot(CampaignSlotName, 0));
	if (!CampaignState)
	{
		CampaignState = NewObject<UEvergreenCampaignSave>(this);
	}
}

void UEvergreenBusinessSubsystem::Deinitialize()
{
	if (CampaignState)
	{
		SaveCampaign();
	}
	Super::Deinitialize();
}

bool UEvergreenBusinessSubsystem::SaveCampaign()
{
	return CampaignState && UGameplayStatics::SaveGameToSlot(CampaignState, CampaignSlotName, 0);
}

bool UEvergreenBusinessSubsystem::LoadCampaign()
{
	UEvergreenCampaignSave* Loaded = Cast<UEvergreenCampaignSave>(UGameplayStatics::LoadGameFromSlot(CampaignSlotName, 0));
	if (!Loaded)
	{
		return false;
	}
	CampaignState = Loaded;
	return true;
}

bool UEvergreenBusinessSubsystem::RegisterBusiness(const FBusinessPersistentRecord& Record)
{
	if (!CampaignState || Record.BusinessId.IsNone())
	{
		return false;
	}

	if (FBusinessPersistentRecord* Existing = CampaignState->Businesses.FindByPredicate(
		[&Record](const FBusinessPersistentRecord& Entry) { return Entry.BusinessId == Record.BusinessId; }))
	{
		*Existing = Record;
	}
	else
	{
		CampaignState->Businesses.Add(Record);
	}
	return true;
}

bool UEvergreenBusinessSubsystem::FindBusiness(FName BusinessId, FBusinessPersistentRecord& Record) const
{
	if (!CampaignState)
	{
		return false;
	}
	const FBusinessPersistentRecord* Existing = CampaignState->Businesses.FindByPredicate(
		[BusinessId](const FBusinessPersistentRecord& Entry) { return Entry.BusinessId == BusinessId; });
	if (!Existing)
	{
		return false;
	}
	Record = *Existing;
	return true;
}
