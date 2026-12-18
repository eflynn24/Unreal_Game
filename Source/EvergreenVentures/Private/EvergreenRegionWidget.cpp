#include "EvergreenRegionWidget.h"
#include "EvergreenRegionManager.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/ScrollBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Brushes/SlateColorBrush.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "InputCoreTypes.h"

void UEvergreenRegionWidget::Configure(AEvergreenRegionManager* R,bool D){Region=R;bDialogue=D;SetIsFocusable(true);}
TSharedRef<SWidget> UEvergreenRegionWidget::RebuildWidget()
{
 if(!Layout)
 {
  Layout=WidgetTree->ConstructWidget<UCanvasPanel>();WidgetTree->RootWidget=Layout;
  auto* Back=WidgetTree->ConstructWidget<UBorder>();DialogueBackdrop=Back;Back->SetBrushColor(FLinearColor(.025f,.043f,.038f,bDialogue?.92f:.97f));auto* S=Layout->AddChildToCanvas(Back);S->SetAnchors(bDialogue?FAnchors(.06f,.48f,.94f,.98f):FAnchors(0,0,1,1));S->SetOffsets(FMargin(0));
  auto Label=[&](FVector2D Pos,FVector2D Size,int32 Font){auto* T=WidgetTree->ConstructWidget<UTextBlock>();T->SetFont(FCoreStyle::GetDefaultFontStyle("Regular",Font));T->SetColorAndOpacity(FSlateColor(FLinearColor(.91,.91,.82)));T->SetAutoWrapText(true);auto* P=Layout->AddChildToCanvas(T);P->SetAnchors(FAnchors(Pos.X,Pos.Y));P->SetPosition(FVector2D(0));P->SetSize(Size);return T;};
  Title=Label(bDialogue?FVector2D(.09,.50):FVector2D(.06,.06),{1120,55},bDialogue?20:25);
  Body=Label(bDialogue?FVector2D(.09,.565):FVector2D(.68,.18),bDialogue?FVector2D(1120,105):FVector2D(390,620),16);
  Footer=Label(bDialogue?FVector2D(.09,.91):FVector2D(.06,.92),{1120,45},14);
  if(!bDialogue)
  {
   Body->RemoveFromParent();
   auto* JournalScroll=WidgetTree->ConstructWidget<UScrollBox>();
   auto* JournalSlot=Layout->AddChildToCanvas(JournalScroll);JournalSlot->SetAnchors(FAnchors(.68f,.17f,.97f,.88f));JournalSlot->SetOffsets(FMargin(0));
   JournalScroll->AddChild(Body);
  }
 }
 Refresh();return Super::RebuildWidget();
}
void UEvergreenRegionWidget::Refresh()
{
 if(!Region || !Title)return;
 Title->SetText(FText::FromString(bDialogue?Region->DialogueSpeaker():TEXT("EVERGREEN COUNTY  ·  Regional map & journal")));
 Body->SetText(FText::FromString(bDialogue?Region->DialogueText():Region->JournalText()));
 const bool bChoosingNow=bDialogue && Region->IsChoosing();
 if(bDialogue)
 {
  if(auto* Placement=Cast<UCanvasPanelSlot>(DialogueBackdrop->Slot))Placement->SetAnchors(bChoosingNow?FAnchors(.06,.48,.94,.98):FAnchors(.06,.73,.94,.98));
  if(auto* Placement=Cast<UCanvasPanelSlot>(Title->Slot))Placement->SetAnchors(FAnchors(.09,bChoosingNow?.50:.75));
  if(auto* Placement=Cast<UCanvasPanelSlot>(Body->Slot))Placement->SetAnchors(FAnchors(.09,bChoosingNow?.565:.81));
 }

 const TArray<FString> Options=bChoosingNow?Region->ChoiceOptions():TArray<FString>{};
 const FString Signature=bChoosingNow?Region->ChoiceStateSignature():FString();
 Footer->SetText(FText::FromString(bDialogue?bChoosingNow?TEXT("Choose with 1–7 or click an option   ·   Esc  Leave conversation"):Region->IsSpeaking()?TEXT("Listening…  ·  Esc to leave; the conversation can be resumed."):TEXT("E / Enter  Continue   ·   Esc  Leave conversation"):Region->NavigationText()+TEXT("   ·   Click a destination to set a route   ·   M / Esc close")));
 if(bChoosingNow)
 {
  if(!bWasChoosing || LastChoiceSignature!=Signature)
  {
   for(int32 I=Layout->GetChildrenCount()-1;I>=0;--I)if(Cast<UScrollBox>(Layout->GetChildAt(I)) || Cast<UVerticalBox>(Layout->GetChildAt(I)))Layout->RemoveChildAt(I);
   auto* Scroll=WidgetTree->ConstructWidget<UScrollBox>();
   auto* Placement=Layout->AddChildToCanvas(Scroll);Placement->SetAnchors(FAnchors(.09,.655,.91,.905));Placement->SetOffsets(FMargin(0));
   auto* Box=WidgetTree->ConstructWidget<UVerticalBox>();Scroll->AddChild(Box);
   for(int32 I=0;I<Options.Num() && I<7;++I)
   {
    auto* B=WidgetTree->ConstructWidget<UButton>();auto* T=WidgetTree->ConstructWidget<UTextBlock>();
    T->SetText(FText::FromString(FString::Printf(TEXT("[%d] %s"),I+1,*Options[I])));
    T->SetFont(FCoreStyle::GetDefaultFontStyle("Regular",16));
    T->SetColorAndOpacity(FSlateColor(FLinearColor(.93,.94,.86)));
    B->SetBackgroundColor(FLinearColor(.20f,.34f,.27f));
    B->AddChild(T);auto* V=Box->AddChildToVerticalBox(B);V->SetPadding(FMargin(0,2));
    if(I==0)B->OnClicked.AddDynamic(this,&UEvergreenRegionWidget::Choice0);
    if(I==1)B->OnClicked.AddDynamic(this,&UEvergreenRegionWidget::Choice1);
    if(I==2)B->OnClicked.AddDynamic(this,&UEvergreenRegionWidget::Choice2);
    if(I==3)B->OnClicked.AddDynamic(this,&UEvergreenRegionWidget::Choice3);
    if(I==4)B->OnClicked.AddDynamic(this,&UEvergreenRegionWidget::Choice4);
    if(I==5)B->OnClicked.AddDynamic(this,&UEvergreenRegionWidget::Choice5);
    if(I==6)B->OnClicked.AddDynamic(this,&UEvergreenRegionWidget::Choice6);
   }
  }
 }
 else if(bWasChoosing)
 {
  for(int32 I=Layout->GetChildrenCount()-1;I>=0;--I)if(Cast<UScrollBox>(Layout->GetChildAt(I)) || Cast<UVerticalBox>(Layout->GetChildAt(I)))Layout->RemoveChildAt(I);
 }
 bWasChoosing=bChoosingNow;
 LastChoiceSignature=Signature;
}
void UEvergreenRegionWidget::NativeTick(const FGeometry& G,float Dt){Super::NativeTick(G,Dt);Refresh();}
void UEvergreenRegionWidget::Continue(){if(Region)Region->ContinueDialogue();}
void UEvergreenRegionWidget::Choice0(){if(Region)Region->ChooseResponse(0);}
void UEvergreenRegionWidget::Choice1(){if(Region)Region->ChooseResponse(1);}
void UEvergreenRegionWidget::Choice2(){if(Region)Region->ChooseResponse(2);}
void UEvergreenRegionWidget::Choice3(){if(Region)Region->ChooseResponse(3);}
void UEvergreenRegionWidget::Choice4(){if(Region)Region->ChooseResponse(4);}
void UEvergreenRegionWidget::Choice5(){if(Region)Region->ChooseResponse(5);}
void UEvergreenRegionWidget::Choice6(){if(Region)Region->ChooseResponse(6);}
void UEvergreenRegionWidget::Close(){if(Region)Region->CloseInterface();}
FReply UEvergreenRegionWidget::NativeOnKeyDown(const FGeometry& G,const FKeyEvent& E)
{
 const auto Key=E.GetKey();if(Key==EKeys::Escape || Key==EKeys::M || Key==EKeys::J){Close();return FReply::Handled();}
 if(bDialogue && Region->IsChoosing())
 {
  if(Key==EKeys::One)Choice0();if(Key==EKeys::Two)Choice1();if(Key==EKeys::Three)Choice2();if(Key==EKeys::Four)Choice3();
  if(Key==EKeys::Five)Choice4();if(Key==EKeys::Six)Choice5();if(Key==EKeys::Seven)Choice6();
  return FReply::Handled();
 }
 if(bDialogue && (Key==EKeys::E || Key==EKeys::Enter || Key==EKeys::SpaceBar)){Continue();return FReply::Handled();}
 return Super::NativeOnKeyDown(G,E);
}
FVector2D UEvergreenRegionWidget::Project(const FVector& W,const FVector2D& Size) const
{
 // North is +X; keep the same orientation as the motel minimap.
 return FVector2D(Size.X*.06+(W.Y+120000)/190000*Size.X*.58,Size.Y*.16+(166000-W.X)/180000*Size.Y*.67);
}
FReply UEvergreenRegionWidget::NativeOnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)
{
 if(!bDialogue && Region && E.GetEffectingButton()==EKeys::LeftMouseButton)
 {
  const FVector2D Mouse=G.AbsoluteToLocal(E.GetScreenSpacePosition());double Best=35;FName Id;
  for(const auto& D:Region->Destinations){const double Dist=FVector2D::Distance(Mouse,Project(D.Location,G.GetLocalSize()));if(Dist<Best){Best=Dist;Id=D.Id;}}
  if(!Id.IsNone()){Region->SelectDestination(Id);return FReply::Handled();}
 }
 if(bDialogue && !Region->IsChoosing() && E.GetEffectingButton()==EKeys::LeftMouseButton){Continue();return FReply::Handled();}
 return Super::NativeOnMouseButtonDown(G,E);
}
int32 UEvergreenRegionWidget::NativePaint(const FPaintArgs& A,const FGeometry& G,const FSlateRect& C,FSlateWindowElementList& E,int32 Layer,const FWidgetStyle& Style,bool Enabled) const
{
 const int32 L=Super::NativePaint(A,G,C,E,Layer,Style,Enabled);if(bDialogue || !Region)return L;
 const FVector2D Size=G.GetLocalSize();static const FSlateColorBrush Dot(FLinearColor::White);
 for(const auto& Road:Region->Roads){TArray<FVector2D> P;for(auto V:Road.Points)P.Add(Project(V,Size));if(P.Num()>1)FSlateDrawElement::MakeLines(E,L+1,G.ToPaintGeometry(),P,ESlateDrawEffect::None,FLinearColor(.36,.43,.35),true,Road.Width>750?5:3);}
 TArray<FVector2D> Route;for(auto V:Region->GetRoute())Route.Add(Project(V,Size));if(Route.Num()>1)FSlateDrawElement::MakeLines(E,L+2,G.ToPaintGeometry(),Route,ESlateDrawEffect::None,FLinearColor(.9,.72,.32),true,3);
 for(const auto& D:Region->Destinations)
 {
  const auto P=Project(D.Location,Size);FSlateDrawElement::MakeBox(E,L+3,G.ToPaintGeometry(FVector2f(9),FSlateLayoutTransform(FVector2f(P-FVector2D(4)))),&Dot,ESlateDrawEffect::None,FLinearColor(.85,.83,.59));
  FSlateDrawElement::MakeText(E,L+4,G.ToPaintGeometry(FVector2f(230,28),FSlateLayoutTransform(FVector2f(P+FVector2D(8,0)))),D.Name,FCoreStyle::GetDefaultFontStyle("Regular",12),ESlateDrawEffect::None,FLinearColor(.95,.94,.8));
 }
 if(GetOwningPlayerPawn()){const auto P=Project(GetOwningPlayerPawn()->GetActorLocation(),Size);FSlateDrawElement::MakeBox(E,L+5,G.ToPaintGeometry(FVector2f(10),FSlateLayoutTransform(FVector2f(P-FVector2D(5)))),&Dot,ESlateDrawEffect::None,FLinearColor(.35,.9,.76));}
 return L+5;
}
