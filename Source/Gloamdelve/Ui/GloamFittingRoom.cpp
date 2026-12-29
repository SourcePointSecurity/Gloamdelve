#include "Ui/GloamFittingRoom.h"
#include "Rules/GloamWeaponMatch.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "Gloamdelve.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamHeroScreens.h"
#include "Ui/GloamHeroStage.h"
#include "Ui/GloamWidgets.h"

bool FGloamFittingRoom::Open(UWorld* World,const UGloamHero& Who,int32 Index,EGloamSlot Preferred)
{
	Close();
	Stage=AGloamHeroStage::Open(World);
	if (!Stage.IsValid()) { return false; }
	const auto& Candidate=GloamHeroParts::PackItem(Who,Index);
	if (Candidate.IsValid() && Who.CanWear(Candidate))
	{
		Focus=GloamHeroScreens::SlotFor(Who,Candidate);
		if (Preferred == EGloamSlot::RingRight && Focus == EGloamSlot::RingLeft && Who.Worn(Preferred).IsValid())
		{
			Focus = Preferred;
		}
		if (Focus!=EGloamSlot::None)
		{
			// The actor uses the same display pieces as in a fight. It gets a
			// transient copy only. No equipment events or item histories.
			FGloamHeroSave Wardrobe=Who.Data();
			Wardrobe.Worn.Add(Focus,Candidate);
			Wardrobe.Pack[Index].Clear();
			Sample.Reset(NewObject<UGloamHero>(Stage.Get(),NAME_None,RF_Transient));
			Sample->LoadFrom(Wardrobe);
			After=Who.Preview(Candidate,Focus);
			bTrying=true;
		}
	}
	if (!Stage->Show(Who.HeroClass(),bTrying?Sample.Get():&Who)) { Close(); return false; }
#if !UE_BUILD_SHIPPING
	UE_LOG(LogGloam,Display,TEXT("FITTING open hero %d candidate %s"),GloamIndex(Who.HeroClass()),*Candidate.Base.ToString());
#endif
	return true;
}

void FGloamFittingRoom::Close()
{
	Frame.SetResourceObject(nullptr);
	if (auto* Studio=Stage.Get())
	{
#if !UE_BUILD_SHIPPING
		UE_LOG(LogGloam,Display,TEXT("FITTING close"));
#endif
		Studio->Destroy();
	}
	Stage.Reset();
	Sample.Reset();
	Focus=EGloamSlot::None;
	Skill=0;
	Spin=Zoom=0.f;
	bPlaying=bTrying=false;
}

void FGloamFittingRoom::Step(float Dt)
{
	if (auto* Studio=Stage.Get())
	{
		if (FMath::Abs(Zoom)>.18f) { Studio->Zoom(Zoom*Dt*.85f); }
		Studio->Step(Dt,Skill,bPlaying,Spin);
	}
}

void FGloamFittingRoom::Compare(const UGloamHero& Who)
{
	if (!Stage.IsValid() || !Sample.IsValid()) { return; }
	bTrying=!bTrying;
	Stage->Show(Who.HeroClass(),bTrying?Sample.Get():&Who);
#if !UE_BUILD_SHIPPING
	UE_LOG(LogGloam,Display,TEXT("FITTING compare %s"),bTrying?TEXT("trial"):TEXT("worn"));
#endif
}

void FGloamFittingRoom::Shift(int32 Delta)
{
	Skill=(Skill+Delta+GloamConst::ClassSpellCount)%GloamConst::ClassSpellCount;
	bPlaying=true;
}

bool FGloamFittingRoom::Analog(const FKey& Key,float Axis)
{
	if (Key==EKeys::Gamepad_RightX) { Spin=Axis; return true; }
	if (Key==EKeys::Gamepad_RightY) { Zoom=Axis; return true; }
	return false;
}

bool FGloamFittingRoom::KeyDown(const FKey& Key)
{
	if (auto* Studio=Stage.Get())
	{
		if (Key==EKeys::A || Key==EKeys::D) { Studio->Turn(Key==EKeys::A?25.f:-25.f); return true; }
		if (Key==EKeys::W || Key==EKeys::S) { Studio->Zoom(Key==EKeys::W?.12f:-.12f); return true; }
		if (Key==EKeys::PageUp || Key==EKeys::PageDown) { Shift(Key==EKeys::PageUp?-1:1); return true; }
	}
	return false;
}

void FGloamFittingRoom::Draw(FGloamGui& G,const UGloamHero& Who)
{
	using namespace GloamStyle;
	using namespace GloamHeroParts;
	Dark(G);
	const auto* Studio=Stage.Get();
	const UGloamHero& Displayed=bTrying && Sample.IsValid()?*Sample.Get():Who;
	G.Heading(78.f,30.f,TEXT("Fitting room"),34.f);
	G.Fit(Box(451.f,31.f,485.f,56.f),GloamClassText::Word(Who.HeroClass()),28.f,Amber,EGloamAlign::Right,EGloamFace::Bold);
	G.Plate(Box(76.f,108.f,862.f,867.f),GloamStyle::Plate,BrassDim,20.f,CutTL|CutBR);
	if (UTextureRenderTarget2D* Picture=Studio?Studio->Picture():nullptr)
	{
		if (Frame.GetResourceObject()!=Picture)
		{
			Frame.DrawAs=ESlateBrushDrawType::Image;
			Frame.SetResourceObject(Picture);
			Frame.SetImageSize(FVector2D(AGloamHeroStage::Size,AGloamHeroStage::Size));
		}
		G.Icon(&Frame,Box(89.f,122.f,836.f,836.f));
	}
	G.Plate(Box(969.f,108.f,876.f,737.f),GloamStyle::Plate,BrassDim,20.f,CutTR|CutBL);
	G.Fit(Box(990.f,119.f,252.f,49.f),bTrying?TEXT("Trying on"):TEXT("Equipped now"),26.f,bTrying?Amber:Ink,EGloamAlign::Left,EGloamFace::Bold);
	const EGloamHurt Hurt = GloamWeaponMatch::Profile(Displayed.Worn(EGloamSlot::Weapon).Base);
	if (Hurt != EGloamHurt::Count)
	{
		G.Fit(Box(1247.f,119.f,560.f,49.f),FString(TEXT("Basic attack    ")) + GloamWeaponMatch::Guide(Hurt),
			19.f,Teal,EGloamAlign::Right,EGloamFace::Bold);
	}
	constexpr EGloamSlot Order[]={EGloamSlot::Weapon,EGloamSlot::Offhand,EGloamSlot::Helmet,EGloamSlot::Chest,
		EGloamSlot::Gloves,EGloamSlot::Boots,EGloamSlot::Amulet,EGloamSlot::RingLeft,EGloamSlot::RingRight};
	for (int32 I=0; I<UE_ARRAY_COUNT(Order); ++I)
	{
		const float Y=178.f+I*72.f;
		const auto Slot=Order[I];
		const FGloamItem& Piece=Displayed.Worn(Slot);
		if (Focus==Slot) { G.Plate(Box(984.f,Y-4.f,843.f,68.f),Lit,Amber,8.f,CutTL|CutBR); }
		G.ItemCell(0,Box(995.f,Y,60.f,60.f),Piece,FString());
		G.Fit(Box(1076.f,Y,152.f,60.f),GloamRules::SlotName(Slot).ToString(),18.f,Focus==Slot?Amber:InkDim);
		G.Fit(Box(1247.f,Y,560.f,60.f),Piece.IsValid()?NameOf(Piece):FString(TEXT("Empty")),20.f,
			Piece.IsValid()?GloamRarityColour(Piece.Rarity):InkDim,EGloamAlign::Left,EGloamFace::Bold);
	}
	const FGloamSheet& Sheet=bTrying?After:Who.Sheet();
	const auto Number=[&](float X,const TCHAR* Word,float Value,float Before)
	{
		G.Fit(Box(X,852.f,238.f,45.f),Word,18.f,InkDim,EGloamAlign::Centre);
		const float Delta=ShareOf(Before,Value);
		FString Label=Short(Value);
		if (bTrying) { Label+=FString::Printf(TEXT("   %+.1f%%"),100.f*Delta); }
		G.Fit(Box(X,896.f,238.f,48.f),Label,22.f,bTrying && Delta<0.f?Amber:Ink,EGloamAlign::Centre,EGloamFace::Bold);
	};
	Number(981.f,TEXT("Damage per second"),Sheet.DamagePerSecond,Who.Sheet().DamagePerSecond);
	Number(1292.f,TEXT("Toughness"),Sheet.Toughness,Who.Sheet().Toughness);
	Number(1590.f,TEXT("Health"),Sheet.MaxHealth,Who.Sheet().MaxHealth);
	G.Fit(Box(972.f,942.f,870.f,40.f),G.bPad?TEXT("Right stick to turn and zoom"):TEXT("A / D to turn     W / S to zoom     Page Up / Down for skills"),18.f,InkDim,EGloamAlign::Centre);
	const auto& Ability=GloamRules::Spell(GloamRules::Class(Who.HeroClass()).Spells[Skill]);
	G.Fit(Box(976.f,31.f,532.f,56.f),bPlaying?Ability.Name.ToString():FString(TEXT("Idle stance")),25.f,Brass,EGloamAlign::Left,EGloamFace::Bold);
	// These are pointer targets and shortcut labels. A controller has a
	// fixed command per face button, never a movable selection on this page.
	const auto Command=[&](int32 Id,const FSlateRect& BoxHere,const FString& Label)
	{
		G.Hot(Id,BoxHere,0.f,true);
		G.Plate(BoxHere,G.Hovered==Id?Lit:Raised,Brass,10.f,CutTL|CutBR);
		G.Fit(Grow(BoxHere,-4.f),Label,20.f,Ink,EGloamAlign::Centre,EGloamFace::Bold);
	};
	Command(CloseId,Box(1554.f,30.f,288.f,56.f),TEXT("Back to satchel"));
	if (Sample.IsValid())
	{
		Command(CompareId,Box(76.f,1001.f,352.f,58.f),FString(G.bPad?TEXT("A   "):TEXT(""))+(bTrying?TEXT("Show equipped"):TEXT("Try on")));
	}
	Command(CastId,Box(448.f,1001.f,334.f,58.f),FString(G.bPad?TEXT("X   "):TEXT(""))+(bPlaying?TEXT("Idle stance"):TEXT("Show cast")));
	G.Fit(Box(812.f,1001.f,1022.f,58.f),G.bPad?TEXT("LB / RB   Browse skills          B   Back to satchel"):TEXT("This preview does not change your equipment."),20.f,Ink,EGloamAlign::Right);
}
