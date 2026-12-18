#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EvergreenRegionWidget.generated.h"
class AEvergreenRegionManager;
class UTextBlock;
class UBorder;
class UCanvasPanel;
UCLASS()
class EVERGREENVENTURES_API UEvergreenRegionWidget : public UUserWidget
{
 GENERATED_BODY()
public:
 void Configure(AEvergreenRegionManager* InRegion,bool bInDialogue);
 virtual TSharedRef<SWidget> RebuildWidget() override;
 virtual void NativeTick(const FGeometry& Geometry,float DeltaSeconds) override;
 virtual FReply NativeOnKeyDown(const FGeometry& Geometry,const FKeyEvent& Event) override;
 virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry,const FPointerEvent& Event) override;
 virtual int32 NativePaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
private:
 void Refresh();
 UFUNCTION() void Continue();
 UFUNCTION() void Choice0();
 UFUNCTION() void Choice1();
 UFUNCTION() void Choice2();
 UFUNCTION() void Choice3();
 UFUNCTION() void Choice4();
 UFUNCTION() void Choice5();
 UFUNCTION() void Choice6();
 UFUNCTION() void Close();
 UPROPERTY() TObjectPtr<UBorder> DialogueBackdrop;
 UPROPERTY() TObjectPtr<AEvergreenRegionManager> Region;
 UPROPERTY() TObjectPtr<UCanvasPanel> Layout;
 UPROPERTY() TObjectPtr<UTextBlock> Title;
 UPROPERTY() TObjectPtr<UTextBlock> Body;
 UPROPERTY() TObjectPtr<UTextBlock> Footer;
 bool bDialogue=false,bWasChoosing=false;
 FString LastChoiceSignature;
 FVector2D Project(const FVector& World,const FVector2D& Size) const;
};
