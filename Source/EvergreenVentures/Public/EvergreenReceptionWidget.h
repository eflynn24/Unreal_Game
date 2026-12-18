#pragma once

#include "Blueprint/UserWidget.h"
#include "EvergreenReceptionWidget.generated.h"

class AEvergreenReceptionGameMode;
class UEditableTextBox;
class UTextBlock;
class UVerticalBox;
class UCanvasPanel;
class UButton;
class UComboBoxString;
class UBorder;

enum class EReceptionWidgetPage : uint8 { MainMenu, Character, Hud, Desk, Supplies, ChapterDialogue, Audio };

UCLASS()
class EVERGREENVENTURES_API UEvergreenReceptionWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Configure(AEvergreenReceptionGameMode* InMode, EReceptionWidgetPage InPage);
	void RefreshIntroduction(bool bShowFeedback);
	void RefreshDesk();
	void RefreshChapterDialogue();
	void SetOpeningCinematicMode(bool bEnabled);
	void SetCinematicSubtitle(const FText& Text);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
		FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;

private:
	void BuildMenu();
 void BuildAudio();
 UFUNCTION() void ShowAudio();
 UFUNCTION() void MusicVolume(float Value);
 UFUNCTION() void DialogueVolume(float Value);
 UFUNCTION() void EnvironmentVolume(float Value);
 UFUNCTION() void EffectsVolume(float Value);
 UFUNCTION() void CollectSupplies();
 UFUNCTION() void DelegateService();
 UFUNCTION() void ScheduleArrival();
 UFUNCTION() void CountyPortfolio();
 UFUNCTION() void OrderSupplies();
 UFUNCTION() void ReviewFinances();
 UFUNCTION() void HireAlternateBellhop();
 UFUNCTION() void HireAlternateHousekeeper();

	void BuildHud();
	void BuildDesk();
	void BuildSupplies();
	void BuildChapterDialogue();
	UVerticalBox* CenterPanel(UCanvasPanel* Canvas, const FVector2D& Size);
	UTextBlock* AddLabel(UVerticalBox* Box, const FText& Text, int32 Size, bool bAccent = false);
	UButton* AddButton(UVerticalBox* Box, const FText& Text);
	UFUNCTION() void ShowCharacterCreation();
	UFUNCTION() void StartGame();
	UFUNCTION() void ContinueGame();
	UFUNCTION() void WaitForGuest();
	UFUNCTION() void HireBellhop();
	UFUNCTION() void HireHousekeeper();
	UFUNCTION() void BeginCheckIn();
	UFUNCTION() void AssignRoom();
	UFUNCTION() void ConfirmCheckIn();
	UFUNCTION() void AdvanceGuestStay();
	UFUNCTION() void ProcessGuestCheckout();
	UFUNCTION() void TakeCleaningKit();
	UFUNCTION() void CloseDesk();
	UFUNCTION() void AdvanceChapterDialogue();
	UFUNCTION() void ChooseWalterResponseHome();
	UFUNCTION() void ChooseWalterResponseUndecided();
	UFUNCTION() void ChooseWalterResponseSell();
	UFUNCTION() void ChooseWalterResponseFamily();
	UFUNCTION() void ChooseSophieFreeStay();
	UFUNCTION() void ChooseSophieWorkExchange();
	UFUNCTION() void ChooseSophiePayment();
	UFUNCTION() void ChooseSophieLeave();
 UFUNCTION() void ChooseSophieRepayment();
	UFUNCTION() void CloseChapterDialogue();

	UPROPERTY(Transient) TObjectPtr<AEvergreenReceptionGameMode> Mode;
	UPROPERTY(Transient) TObjectPtr<UCanvasPanel> Layout;
	UPROPERTY(Transient) TObjectPtr<UEditableTextBox> NameEntry;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> Status;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> Objective;
 UPROPERTY() TObjectPtr<UTextBlock> WorldNavigationLabel;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> Instructions;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> Prompt;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> Feedback;
	UPROPERTY(Transient) TObjectPtr<UBorder> ObjectivePanel;
	UPROPERTY(Transient) TObjectPtr<UBorder> PromptPanel;
	UPROPERTY(Transient) TObjectPtr<UBorder> SubtitlePanel;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> Subtitle;
	UPROPERTY(Transient) TObjectPtr<UComboBoxString> RoomChoice;
	EReceptionWidgetPage Page = EReceptionWidgetPage::MainMenu;
	float FeedbackTime = 0;
};
