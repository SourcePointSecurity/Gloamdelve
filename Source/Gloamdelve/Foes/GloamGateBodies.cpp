// Articulated bodies of the further reaches. The shape at each joint can be replaced
// independently. Existing pieces of the same size fill in if an art kit is absent.
#include "GloamGateActors.h"
#include "GloamSeaActors.h"

#include "GloamBossBody.h"
#include "GloamFoeTools.h"
#include "GloamPuppet.h"

namespace GloamGateBodyLocal
{
	struct FRig
	{
		UGloamPuppet& Rig;
		float Height;

		FRig(UGloamPuppet& Puppet, EGloamGait Gait, float Stride, float Speed, float At, float Arms, float Rate = 0.f, float Width = 0.f)
			: Rig(Puppet), Height(At)
		{
			Rig.SetGait(Gait, Stride, Speed);
			Rig.Style.ArmRaise = Arms;
			Rig.Style.HeadYaw = 37.f;
			Rig.Style.StepHeight = FMath::Clamp(Height * 0.17f, 8.f, 39.f);
			Rig.Style.LeanShare = 0.65f;
			Rig.Style.Bend = 0.73f;
			Rig.Style.FootWeight = Gait == EGloamGait::Float ? 0.f : Height > 124.f ? 0.88f : 0.25f;
			Rig.Style.Loose = 0.47f;
			if (Rate > 0.f) { Rig.Style.FlapRate = Rate; Rig.Style.FlapWidth = Width; }
			Rig.AddJoint(TEXT("Body"), NAME_None, FVector(0., 0., At));
		}

		void Part(const TCHAR* Joint, const TCHAR* Mesh, const TCHAR* Old, const FVector& OldScale,
			const FVector& At = FVector::ZeroVector, const FVector& Seat = FVector::ZeroVector,
			bool bPair = false, float Pitch = 0.f, float OldOffset = 0.f) const
		{
			const FName Best = GloamBossBody::Best(Mesh);
			const FName Name = Best.IsNone() ? FName(Old) : Best;
			const FVector Size = Best.IsNone() ? OldScale : FVector::OneVector;
			const FString Stem(Joint);
			for (int32 I = 0; I < (bPair ? 2 : 1); ++I)
			{
				const bool bLeft = I == 1;
				const TCHAR* Side = !bPair ? TEXT("") : bLeft ? TEXT("L") : TEXT("R");
				const FName Point(*(Stem + Side));
				const FName Parent = Stem == TEXT("WingTip") ? FName(*(FString(TEXT("Wing")) + Side)) : FName(TEXT("Body"));
				const double Sign = bLeft ? -1. : 1.;
				if (Point != FName(TEXT("Body")))
				{
					Rig.AddJoint(Point, Parent, FVector(At.X, Sign * At.Y, At.Z), FRotator(Pitch, 0., 0.));
				}
				const FVector Offset(Seat.X, Seat.Y * Sign, Seat.Z + (Best.IsNone() ? OldOffset : 0.f));
				Rig.AddPiece(Point, Name, FTransform(FQuat::Identity, Offset, Size), bLeft);
			}
		}

		// The existing legs have pivots at the hip and knee. Give each its true
		// lower end so the puppet's two-link solver can plant feet and bend knees.
		void Legs(int32 Count, float Spread, float Across, float HipHeight, FName Upper, float Top,
			FName Lower, float Bottom) const
		{
			const bool bMany = Count >= 4;
			const float Thigh = HipHeight * (bMany ? 0.67f : 0.52f);
			const float Shin = HipHeight * (bMany ? 0.65f : 0.54f);
			for (int32 I = 0; I < Count; ++I)
			{
				const float Sign = I % 2 ? 1.f : -1.f;
				const float Along = bMany ? 1.f - 2.f * (I / 2) / (Count / 2 - 1) : 0.f;
				const float Yaw = bMany ? Sign * (90.f - 38.f * Along) : 0.f;
				const FName Hip(*FString::Printf(TEXT("Leg%d"), I + 1));
				const FName Knee(*FString::Printf(TEXT("Knee%d"), I + 1));
				const FName Foot(*FString::Printf(TEXT("Foot%d"), I + 1));
				Rig.AddJoint(Hip, TEXT("Body"), FVector(Spread * Along, Across * Sign, HipHeight - Height),
					FRotator(bMany ? 56.f : 20.f, Yaw, 0.f));
				Rig.AddPiece(Hip, Upper, FTransform(FQuat::Identity, FVector::ZeroVector, FVector(Thigh / Top)), Sign < 0.f);
				Rig.AddJoint(Knee, Hip, FVector(0., 0., -Thigh), FRotator(bMany ? -69.f : -39.f, 0.f, 0.f));
				Rig.AddPiece(Knee, Lower, FTransform(FQuat::Identity, FVector::ZeroVector, FVector(Shin / Bottom)), Sign < 0.f);
				Rig.AddJoint(Foot, Knee, FVector(0., 0., -Shin));
			}
		}
	};
}

void AGloamKilnCaptain::BuildBody()
{
	NearLimit = 0.f;
	FarLimit = 360.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 210.f, Row.Speed, 207.f, 0.35f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Kiln"), TEXT("SM_EngineBoiler"), FVector(1.023, 0.917, 0.865));
	Body.Part(TEXT("Head"), TEXT("SM_GK_KilnHelm"), TEXT("SM_MeridianCore"), FVector(0.956, 1.000, 0.881), FVector(62, 0, 90), FVector(0, 0, 0), false);
	Body.Part(TEXT("Arm"), TEXT("SM_GK_KilnGun"), TEXT("SM_MachTurretHead"), FVector(1.956, 1.700, 2.023), FVector(11, 114, 29), FVector(54, 0, -21), true);
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_KilnWheel"), TEXT("SM_MeridianRingInner"), FVector(0.521, 0.521, 1.900), FVector(-50, 0, 119), FVector(0, 0, 0), false);
	Body.Legs(2, 39.f, 66.f, 168.f, TEXT("SM_EngineThigh"), 142.4f, TEXT("SM_EngineShin"), 160.3f);
}

void AGloamOrchardWidow::BuildBody()
{
	NearLimit = 212.f;
	FarLimit = 475.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Crawl, 234.f, Row.Speed, 135.f, 0.32f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Orchard"), TEXT("SM_CrabShell"), FVector(2.337, 1.603, 3.232));
	Body.Part(TEXT("Head"), TEXT("SM_GK_Widow"), TEXT("SM_KelpHead"), FVector(2.780, 5.185, 3.667), FVector(127, 0, -17), FVector(0, 0, 0), false);
	Body.Part(TEXT("Pincer"), TEXT("SM_GK_WidowFang"), TEXT("SM_NacrePincer"), FVector(1.080, 0.969, 2.278), FVector(145, 48, -49), FVector(35, 0, -20), true);
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_Pollen"), TEXT("SM_MeridianRingInner"), FVector(0.693, 0.693, 4.550), FVector(-37, 0, 94), FVector(0, 0, 0), false);
	Body.Legs(8, 96.f, 65.f, 117.f, TEXT("SM_NacreThigh"), 96.f, TEXT("SM_NacreShin"), 124.f);
}

void AGloamFerrymanOfRime::BuildBody()
{
	NearLimit = 365.f;
	FarLimit = 639.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 166.f, Row.Speed, 152.f, 0.31f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Ferry"), TEXT("SM_RayBody"), FVector(3.026, 4.146, 4.533));
	Body.Part(TEXT("Head"), TEXT("SM_GK_FerryPilot"), TEXT("SM_OwlHead"), FVector(2.941, 2.278, 3.767), FVector(67, 0, 117), FVector(0, 0, 0), false);
	Body.Part(TEXT("Arm"), TEXT("SM_GK_FerryOar"), TEXT("SM_NacreArm"), FVector(1.955, 1.109, 1.478), FVector(8, 98, 25), FVector(-28, 28, -24), true);
	Body.Part(TEXT("Hang"), TEXT("SM_GK_FerryChain"), TEXT("SM_JellyThread"), FVector(3.846, 4.815, 1.030), FVector(-87, 76, -34), FVector(0, 0, 0), true, 0.f, 49.5f);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_FerryWake"), TEXT("SM_OwlTail"), FVector(2.722, 2.377, 12.826), FVector(-159, 0, 23), FVector(-36, 0, 0), false);
}

void AGloamMoonBroker::BuildBody()
{
	NearLimit = 280.f;
	FarLimit = 548.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 157.f, Row.Speed, 149.f, 0.36f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Broker"), TEXT("SM_MeridianCore"), FVector(1.163, 1.125, 1.206));
	Body.Part(TEXT("Head"), TEXT("SM_GK_BrokerMask"), TEXT("SM_OwlHead"), FVector(2.919, 2.857, 2.974), FVector(47, 0, 97), FVector(0, 0, 0), false);
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_BrokerCoin"), TEXT("SM_MeridianRingInner"), FVector(0.561, 0.561, 1.700), FVector(0, 0, 179), FVector(0, 0, 0), false);
	Body.Part(TEXT("Arm"), TEXT("SM_GK_BrokerScales"), TEXT("SM_CrabClaw"), FVector(1.041, 4.667, 2.913), FVector(3, 71, 61), FVector(10, 73, -40), true);
}

void AGloamOssuarySaint::BuildBody()
{
	NearLimit = 292.f;
	FarLimit = 620.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 189.f, Row.Speed, 193.f, 0.42f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Saint"), TEXT("SM_JellyBell"), FVector(1.946, 2.048, 4.094));
	Body.Part(TEXT("Head"), TEXT("SM_GK_SaintSkull"), TEXT("SM_OwlHead"), FVector(2.876, 2.413, 3.216), FVector(51, 0, 100), FVector(0, 0, 0), false);
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_SaintHalo"), TEXT("SM_MeridianRingOuter"), FVector(0.771, 0.771, 1.583), FVector(-45, 0, 92), FVector(0, 0, 0), false, 65.f);
	Body.Part(TEXT("Arm"), TEXT("SM_GK_SaintHand"), TEXT("SM_JellyArm"), FVector(2.893, 2.406, 2.124), FVector(8, 117, 58), FVector(13, 16, -65), true, 0.f, 79.f);
}

void AGloamWireMother::BuildBody()
{
	NearLimit = 329.f;
	FarLimit = 712.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 180.f, Row.Speed, 215.f, 0.39f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Loom"), TEXT("SM_JellyBell"), FVector(2.288, 2.196, 2.483));
	Body.Part(TEXT("Head"), TEXT("SM_GK_LoomEye"), TEXT("SM_MeridianEye"), FVector(1.313, 1.594, 1.313), FVector(109, 0, 14), FVector(0, 0, 0), false);
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_LoomRing"), TEXT("SM_MeridianRingOuter"), FVector(0.821, 0.821, 2.250), FVector(0, 0, 82), FVector(0, 0, 0), false);
	Body.Part(TEXT("Hang"), TEXT("SM_GK_LoomCoil"), TEXT("SM_JellyArm"), FVector(1.786, 2.143, 2.151), FVector(63, 78, -54), FVector(0, 0, 0), true, 0.f, 80.f);
	Body.Part(TEXT("HangBack"), TEXT("SM_GK_LoomCoil"), TEXT("SM_JellyArm"), FVector(1.786, 2.143, 2.151), FVector(-67, 70, -54), FVector(0, 0, 0), true, 0.f, 80.f);
}

void AGloamPageTurner::BuildBody()
{
	NearLimit = 348.f;
	FarLimit = 681.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 172.f, Row.Speed, 167.f, 0.28f, 6.5f, 29.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Page"), TEXT("SM_OwlBody"), FVector(3.001, 2.220, 3.093));
	Body.Part(TEXT("Head"), TEXT("SM_GK_PageMask"), TEXT("SM_OwlHead"), FVector(2.593, 2.432, 2.533), FVector(83, 0, 51), FVector(0, 0, 0), false);
	Body.Part(TEXT("Wing"), TEXT("SM_GK_PageWing"), TEXT("SM_OwlWing"), FVector(2.723, 1.845, 3.169), FVector(0, 40, 19), FVector(-12, 81, 0), true);
	Body.Part(TEXT("WingTip"), TEXT("SM_GK_PageTip"), TEXT("SM_OwlTip"), FVector(1.913, 1.085, 3.333), FVector(-16, 164, 0), FVector(-14, 46, 0), true);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_PageTail"), TEXT("SM_OwlTail"), FVector(2.056, 2.548, 4.565), FVector(-94, 0, -20), FVector(-44, 0, 0), false);
}

void AGloamCombRegent::BuildBody()
{
	NearLimit = 185.f;
	FarLimit = 490.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 159.f, Row.Speed, 179.f, 0.27f, 14.f, 22.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Regent"), TEXT("SM_MothBody"), FVector(6.400, 7.824, 8.500));
	Body.Part(TEXT("Head"), TEXT("SM_GK_RegentMask"), TEXT("SM_OwlHead"), FVector(2.135, 2.471, 2.841), FVector(118, 0, 18), FVector(0, 0, 0), false);
	Body.Part(TEXT("Wing"), TEXT("SM_GK_RegentWing"), TEXT("SM_MothWing"), FVector(3.075, 3.788, 6.200), FVector(17, 48, 47), FVector(-36, 82, 0), true);
	Body.Part(TEXT("Fin"), TEXT("SM_GK_RegentVeil"), TEXT("SM_MothHindwing"), FVector(2.882, 3.361, 6.500), FVector(-57, 49, -12), FVector(-28, 53, 0), true);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_RegentSting"), TEXT("SM_KelpTail"), FVector(2.667, 5.300, 6.000), FVector(-118, 0, -21), FVector(-33, 0, -12), false);
}

void AGloamChainStar::BuildBody()
{
	NearLimit = 335.f;
	FarLimit = 657.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 166.f, Row.Speed, 177.f, 0.35f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Prison"), TEXT("SM_MeridianCore"), FVector(1.262, 1.262, 1.262));
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_PrisonChain"), TEXT("SM_MeridianRingOuter"), FVector(0.963, 0.963, 2.625), FVector(0, 0, 0), FVector(0, 0, 0), false, 64.f);
	Body.Part(TEXT("Spin2"), TEXT("SM_GK_PrisonBand"), TEXT("SM_MeridianRingInner"), FVector(1.139, 1.139, 1.900), FVector(0, 0, 0), FVector(0, 0, 0), false, -32.f);
	Body.Part(TEXT("Head"), TEXT("SM_GK_PrisonEye"), TEXT("SM_MeridianEye"), FVector(1.469, 1.438, 1.438), FVector(92, 0, 16), FVector(0, 0, 0), false);
}

void AGloamMireBeacon::BuildBody()
{
	NearLimit = 165.f;
	FarLimit = 402.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Crawl, 189.f, Row.Speed, 131.f, 0.36f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Mire"), TEXT("SM_AnglerBody"), FVector(2.607, 2.943, 2.417));
	Body.Part(TEXT("Jaw"), TEXT("SM_GK_MireJaw"), TEXT("SM_EelJaw"), FVector(3.225, 7.591, 3.583), FVector(105, 0, -37), FVector(28, 0, -5), false);
	Body.Part(TEXT("Feeler"), TEXT("SM_GK_MireLure"), TEXT("SM_JellyArm"), FVector(4.250, 1.842, 1.828), FVector(64, 0, 64), FVector(49, 0, 45), false, 0.f, 68.f);
	Body.Part(TEXT("Fin"), TEXT("SM_GK_MireFin"), TEXT("SM_AnglerFin"), FVector(2.860, 2.386, 4.667), FVector(-26, 91, -12), FVector(-18, 38, 0), true);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_MireTail"), TEXT("SM_EelTail"), FVector(2.016, 10.111, 3.912), FVector(-119, 0, -7), FVector(-46, 0, 0), false);
	Body.Legs(4, 99.f, 64.f, 88.f, TEXT("SM_CrabThigh"), 42.f, TEXT("SM_CrabShin"), 54.f);
}

void AGloamRibKing::BuildBody()
{
	NearLimit = 0.f;
	FarLimit = 357.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 230.f, Row.Speed, 158.f, 0.3f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Ribs"), TEXT("SM_BoarChest"), FVector(2.003, 2.151, 1.758));
	Body.Part(TEXT("Head"), TEXT("SM_GK_KingSkull"), TEXT("SM_BoarHead"), FVector(1.728, 2.671, 2.512), FVector(123, 0, 23), FVector(46, 0, 0), false);
	Body.Part(TEXT("Jaw"), TEXT("SM_GK_KingTusk"), TEXT("SM_BoarJaw"), FVector(2.283, 6.595, 3.301), FVector(157, 0, -4), FVector(42, 0, -11), false);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_KingTail"), TEXT("SM_KelpTail"), FVector(3.333, 4.100, 5.800), FVector(-120, 0, -9), FVector(-44, 0, -18), false);
	Body.Legs(4, 110.f, 55.f, 114.f, TEXT("SM_BoarThigh"), 43.9f, TEXT("SM_BoarShank"), 40.8f);
}

void AGloamWellSinger::BuildBody()
{
	NearLimit = 372.f;
	FarLimit = 740.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 194.f, Row.Speed, 188.f, 0.37f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Bell"), TEXT("SM_JellyBell"), FVector(2.002, 2.002, 3.977));
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_BellCrown"), TEXT("SM_MeridianRingInner"), FVector(0.725, 0.725, 3.450), FVector(0, 0, 108), FVector(0, 0, 0), false);
	Body.Part(TEXT("Hang"), TEXT("SM_GK_BellVoice"), TEXT("SM_JellyArm"), FVector(2.036, 2.143, 2.016), FVector(15, 119, 43), FVector(0, 0, 0), true, 0.f, 75.f);
	Body.Part(TEXT("HangBack"), TEXT("SM_GK_BellVoice"), TEXT("SM_JellyArm"), FVector(2.036, 2.143, 2.016), FVector(-90, 59, 41), FVector(0, 0, 0), true, 0.f, 75.f);
	Body.Part(TEXT("Head"), TEXT("SM_GK_BellFace"), TEXT("SM_OwlHead"), FVector(1.569, 2.375, 2.445), FVector(94, 0, 27), FVector(0, 0, 0), false);
}

void AGloamShardHeron::BuildBody()
{
	NearLimit = 215.f;
	FarLimit = 484.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 230.f, Row.Speed, 200.f, 0.4f, 4.3f, 18.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Needle"), TEXT("SM_HeronBody"), FVector(2.250, 2.440, 2.577));
	Body.Part(TEXT("Head"), TEXT("SM_GK_NeedleMask"), TEXT("SM_HeronHead"), FVector(3.344, 3.042, 3.321), FVector(79, 0, 71), FVector(45, 0, 0), false);
	Body.Part(TEXT("Wing"), TEXT("SM_GK_NeedleWing"), TEXT("SM_OwlWing"), FVector(3.294, 1.468, 5.352), FVector(-19, 42, 20), FVector(-51, 62, 0), true);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_NeedleTail"), TEXT("SM_OwlTail"), FVector(3.056, 1.627, 12.609), FVector(-95, 0, 3), FVector(-55, 0, 0), false);
	Body.Legs(2, 12.f, 35.f, 165.f, TEXT("SM_HeronThigh"), 54.f, TEXT("SM_HeronShin"), 56.f);
}

void AGloamTarAdmiral::BuildBody()
{
	NearLimit = 178.f;
	FarLimit = 462.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Crawl, 176.f, Row.Speed, 161.f, 0.21f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Admiral"), TEXT("SM_CrabShell"), FVector(3.041, 1.992, 3.125));
	Body.Part(TEXT("Head"), TEXT("SM_GK_AdmiralHat"), TEXT("SM_MeridianCore"), FVector(1.069, 0.963, 0.950), FVector(20, 0, 59), FVector(0, 0, 0), false);
	Body.Part(TEXT("Arm"), TEXT("SM_GK_AdmiralCannon"), TEXT("SM_MachTurretHead"), FVector(2.333, 1.680, 1.727), FVector(9, 123, 40), FVector(42, 0, 0), true);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_AdmiralRudder"), TEXT("SM_EelTail"), FVector(1.906, 4.778, 4.088), FVector(-118, 0, 14), FVector(-42, 0, 0), false);
	Body.Legs(6, 80.f, 48.f, 128.f, TEXT("SM_NacreThigh"), 96.f, TEXT("SM_NacreShin"), 124.f);
}

void AGloamEclipseTwin::BuildBody()
{
	NearLimit = 348.f;
	FarLimit = 655.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 152.f, Row.Speed, 183.f, 0.31f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Twin"), TEXT("SM_MeridianCore"), FVector(1.069, 1.131, 1.394));
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_TwinSun"), TEXT("SM_MeridianRingOuter"), FVector(0.937, 0.937, 3.542), FVector(0, 0, 72), FVector(0, 0, 0), false, 45.f);
	Body.Part(TEXT("Spin2"), TEXT("SM_GK_TwinMoon"), TEXT("SM_MeridianRingInner"), FVector(1.057, 1.057, 2.900), FVector(0, 0, 40), FVector(0, 0, 0), false, -57.f);
	Body.Part(TEXT("Head"), TEXT("SM_GK_TwinFace"), TEXT("SM_OwlHead"), FVector(2.135, 2.490, 2.996), FVector(83, 0, 24), FVector(0, 0, 0), false);
}

void AGloamLastAurora::BuildBody()
{
	NearLimit = 275.f;
	FarLimit = 568.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 188.f, Row.Speed, 180.f, 0.49f, 3.4f, 24.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Aurora"), TEXT("SM_RayBody"), FVector(3.129, 3.604, 5.967));
	Body.Part(TEXT("Jaw"), TEXT("SM_GK_AuroraJaw"), TEXT("SM_EelJaw"), FVector(3.425, 6.591, 4.417), FVector(114, 0, -52), FVector(13, 0, -7), false);
	Body.Part(TEXT("Wing"), TEXT("SM_GK_AuroraWing"), TEXT("SM_RayWing"), FVector(1.470, 2.790, 4.462), FVector(23, 59, 11), FVector(-23, 77, 0), true);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_AuroraTail"), TEXT("SM_OwlTail"), FVector(3.296, 4.861, 13.696), FVector(-155, 0, 16), FVector(-58, 0, 14), false);
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_AuroraSky"), TEXT("SM_MeridianRingInner"), FVector(0.818, 0.818, 4.400), FVector(0, 0, 103), FVector(0, 0, 0), false);
}

void AGloamAshGunner::BuildBody()
{
	NearLimit = 373.f;
	FarLimit = 693.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 116.f, Row.Speed, 84.f, 0.21f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Gunner"), TEXT("SM_EngineBoiler"), FVector(0.321, 0.339, 0.322));
	Body.Part(TEXT("Head"), TEXT("SM_GK_Gun"), TEXT("SM_MachTurretHead"), FVector(1.122, 1.240, 1.182), FVector(16, 0, 36), FVector(15, 0, 0), false);
	Body.Legs(2, 10.f, 21.f, 66.f, TEXT("SM_UsherThigh"), 46.f, TEXT("SM_UsherShin"), 46.f);
}

void AGloamThornDrone::BuildBody()
{
	NearLimit = 88.f;
	FarLimit = 341.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 106.f, Row.Speed, 78.f, 0.35f, 16.f, 24.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Drone"), TEXT("SM_MothBody"), FVector(2.125, 2.529, 2.222));
	Body.Part(TEXT("Wing"), TEXT("SM_GK_DroneWing"), TEXT("SM_MothWing"), FVector(1.025, 1.327, 2.000), FVector(0, 12, 12), FVector(-7, 31, 0), true);
}

void AGloamRimeOarsman::BuildBody()
{
	NearLimit = 68.f;
	FarLimit = 292.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 125.f, Row.Speed, 106.f, 0.52f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Oarsman"), TEXT("SM_MeridianCore"), FVector(0.431, 0.463, 0.519));
	Body.Part(TEXT("Head"), TEXT("SM_GK_OarMask"), TEXT("SM_OwlHead"), FVector(1.242, 1.178, 1.322), FVector(13, 0, 48), FVector(0, 0, 0), false);
	Body.Part(TEXT("ArmR"), TEXT("SM_GK_Oar"), TEXT("SM_UsherArm"), FVector(1.800, 1.300, 1.788), FVector(9, 43, 31), FVector(8, 0, -58), false, 0.f, 71.5f);
	Body.Legs(2, 12.f, 21.f, 80.f, TEXT("SM_UsherThigh"), 46.f, TEXT("SM_UsherShin"), 46.f);
}

void AGloamGiltDecoy::BuildBody()
{
	NearLimit = 212.f;
	FarLimit = 452.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 101.f, Row.Speed, 82.f, 0.43f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Decoy"), TEXT("SM_MeridianCore"), FVector(0.525, 0.556, 0.656));
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_DecoyCoin"), TEXT("SM_MeridianRingInner"), FVector(0.368, 0.368, 1.050), FVector(0, 0, 47), FVector(0, 0, 0), false);
}

void AGloamWireMite::BuildBody()
{
	NearLimit = 144.f;
	FarLimit = 322.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Crawl, 91.f, Row.Speed, 39.f, 0.4f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Mite"), TEXT("SM_CrabShell"), FVector(0.582, 0.421, 0.857));
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_MiteCoil"), TEXT("SM_MeridianRingInner"), FVector(0.171, 0.171, 1.150), FVector(0, 0, 26), FVector(0, 0, 0), false);
	Body.Legs(6, 20.f, 15.f, 29.f, TEXT("SM_CrabThigh"), 42.f, TEXT("SM_CrabShin"), 54.f);
}

void AGloamPaperKite::BuildBody()
{
	NearLimit = 355.f;
	FarLimit = 605.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 113.f, Row.Speed, 89.f, 0.43f, 7.f, 28.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Kite"), TEXT("SM_OwlBody"), FVector(1.380, 1.080, 1.031));
	Body.Part(TEXT("Wing"), TEXT("SM_GK_KiteWing"), TEXT("SM_OwlWing"), FVector(1.109, 0.903, 0.845), FVector(-4, 9, 8), FVector(-4, 40, 0), true);
}

void AGloamBoneLancer::BuildBody()
{
	NearLimit = 90.f;
	FarLimit = 316.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 143.f, Row.Speed, 110.f, 0.48f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Lancer"), TEXT("SM_MeridianCore"), FVector(0.494, 0.444, 0.556));
	Body.Part(TEXT("Head"), TEXT("SM_GK_LanceHelm"), TEXT("SM_OwlHead"), FVector(1.068, 1.081, 1.388), FVector(18, 0, 46), FVector(0, 0, 0), false);
	Body.Part(TEXT("ArmR"), TEXT("SM_GK_Lance"), TEXT("SM_HeronHead"), FVector(2.563, 1.000, 1.179), FVector(6, 46, 21), FVector(51, 0, -49), false);
	Body.Legs(2, 13.f, 21.f, 82.f, TEXT("SM_UsherThigh"), 46.f, TEXT("SM_UsherShin"), 46.f);
}

void AGloamTarLeech::BuildBody()
{
	NearLimit = 32.f;
	FarLimit = 180.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Crawl, 105.f, Row.Speed, 44.f, 0.35f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_Leech"), TEXT("SM_EelHead"), FVector(1.963, 2.000, 1.929));
	Body.Part(TEXT("Jaw"), TEXT("SM_GK_LeechJaw"), TEXT("SM_EelJaw"), FVector(1.150, 2.409, 2.000), FVector(41, 0, -14), FVector(0, 0, 0), false);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_LeechTail"), TEXT("SM_EelTail"), FVector(1.031, 5.222, 1.147), FVector(-45, 0, 0), FVector(-24, 0, 0), false);
}

// The six deep halls and the rivals met on return visits.

void AGloamSableMaw::BuildBody()
{
	NearLimit = 95.f;
	FarLimit = 350.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 142.f, Row.Speed, 121.f, 0.240f, 3.f, 21.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepEelBody"), TEXT("SM_MeridianCore"), FVector(1.850, 1.006, 0.856));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepEelHead"), TEXT("SM_OwlHead"), FVector(4.183, 3.108, 2.379), FVector(156, 0, 18), FVector(0, 0, 0), false);
	Body.Part(TEXT("Jaw"), TEXT("SM_GK_DeepEelJaw"), TEXT("SM_HeronHead"), FVector(2.609, 6.458, 2.250), FVector(86, 0, -23), FVector(64, 0, -16), false);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_DeepEelTail"), TEXT("SM_EelTail"), FVector(3.078, 18.667, 3.500), FVector(-113, 0, 5), FVector(-85, 0, 5), false);
	Body.Part(TEXT("Fin"), TEXT("SM_GK_DeepEelFin"), TEXT("SM_HeronHead"), FVector(1.828, 3.875, 1.000), FVector(-6, 52, -16), FVector(-20, 33, 0), true);
}

void AGloamFacetWarden::BuildBody()
{
	NearLimit = 0.f;
	FarLimit = 370.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 205.f, Row.Speed, 175.f, 0.394f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepDrillBody"), TEXT("SM_MeridianCore"), FVector(1.494, 1.387, 1.288));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepDrillHead"), TEXT("SM_OwlHead"), FVector(3.072, 3.031, 3.348), FVector(67, 0, 91), FVector(0, 0, 0), false);
	Body.Part(TEXT("Arm"), TEXT("SM_GK_DeepDrillArm"), TEXT("SM_HeronHead"), FVector(2.922, 3.708, 3.857), FVector(30, 103, 12), FVector(50, 5, -17), true);
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_DeepDrillSpin1"), TEXT("SM_MeridianRingInner"), FVector(0.639, 0.639, 4.850), FVector(-26, 0, 101), FVector(0, 0, 0), false);
	Body.Legs(2, 24.f, 53.f, 121.f, TEXT("SM_EngineThigh"), 142.4f, TEXT("SM_EngineShin"), 160.3f);
}

void AGloamGaleRook::BuildBody()
{
	NearLimit = 211.f;
	FarLimit = 518.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 215.f, Row.Speed, 184.f, 0.322f, 5.f, 24.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepRookBody"), TEXT("SM_MeridianCore"), FVector(1.200, 0.956, 1.031));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepRookHead"), TEXT("SM_OwlHead"), FVector(3.442, 2.413, 2.841), FVector(103, 0, 66), FVector(0, 0, 0), false);
	Body.Part(TEXT("Wing"), TEXT("SM_GK_DeepRookWing"), TEXT("SM_OwlWing"), FVector(2.655, 1.944, 3.662), FVector(9, 60, 25), FVector(-35, 83, 0), true);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_DeepRookTail"), TEXT("SM_EelTail"), FVector(2.547, 19.333, 1.882), FVector(-70, 0, -22), FVector(-48, 0, -12), false);
}

void AGloamRootGovernor::BuildBody()
{
	NearLimit = 0.f;
	FarLimit = 365.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 245.f, Row.Speed, 209.f, 0.482f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepLumberBody"), TEXT("SM_MeridianCore"), FVector(1.425, 1.569, 1.544));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepLumberHead"), TEXT("SM_OwlHead"), FVector(3.834, 3.301, 3.260), FVector(61, 0, 110), FVector(0, 0, 0), false);
	Body.Part(TEXT("Arm"), TEXT("SM_GK_DeepLumberArm"), TEXT("SM_HeronHead"), FVector(3.375, 3.167, 4.429), FVector(11, 106, 28), FVector(69, 14, -61), true);
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_DeepLumberSpin1"), TEXT("SM_MeridianRingInner"), FVector(0.725, 0.725, 3.150), FVector(-32, 0, 124), FVector(0, 0, 0), false);
	Body.Legs(2, 23.f, 60.f, 145.f, TEXT("SM_EngineThigh"), 142.4f, TEXT("SM_EngineShin"), 160.3f);
}

void AGloamCenserBear::BuildBody()
{
	NearLimit = 20.f;
	FarLimit = 342.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 197.f, Row.Speed, 168.f, 0.526f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepBearBody"), TEXT("SM_MeridianCore"), FVector(1.975, 1.406, 1.381));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepBearHead"), TEXT("SM_OwlHead"), FVector(3.943, 3.127, 3.128), FVector(158, 0, 38), FVector(0, 0, 0), false);
	Body.Part(TEXT("Hang"), TEXT("SM_GK_DeepBearHang"), TEXT("SM_HeronHead"), FVector(1.188, 3.500, 6.500), FVector(120, 83, 4), FVector(6, 6, -62), true);
	Body.Part(TEXT("Spine"), TEXT("SM_GK_DeepBearSpine"), TEXT("SM_HeronHead"), FVector(3.031, 5.417, 3.964), FVector(-27, 0, 102), FVector(0, 0, 0), false);
	Body.Legs(4, 98.f, 61.f, 130.f, TEXT("SM_BoarThigh"), 43.9f, TEXT("SM_BoarShank"), 40.8f);
}

void AGloamTideEmpress::BuildBody()
{
	NearLimit = 186.f;
	FarLimit = 496.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 242.f, Row.Speed, 207.f, 0.281f, 4.f, 19.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepEmpressBody"), TEXT("SM_MeridianCore"), FVector(1.294, 1.212, 1.688));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepEmpressHead"), TEXT("SM_OwlHead"), FVector(3.312, 3.610, 4.075), FVector(44, 0, 136), FVector(0, 0, 0), false);
	Body.Part(TEXT("Arm"), TEXT("SM_GK_DeepEmpressArm"), TEXT("SM_HeronHead"), FVector(2.406, 2.250, 8.000), FVector(18, 82, 41), FVector(31, 16, -38), true);
	Body.Part(TEXT("Fin"), TEXT("SM_GK_DeepEmpressFin"), TEXT("SM_HeronHead"), FVector(2.297, 4.833, 5.071), FVector(-57, 64, -13), FVector(-34, 33, 0), true);
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_DeepEmpressSpin1"), TEXT("SM_MeridianRingInner"), FVector(0.839, 0.839, 3.150), FVector(-33, 0, 134), FVector(0, 0, 0), false);
}

void AGloamBellDiver::BuildBody()
{
	NearLimit = 10.f;
	FarLimit = 350.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 212.f, Row.Speed, 181.f, 0.394f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepDiverBody"), TEXT("SM_MeridianCore"), FVector(1.400, 1.444, 1.256));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepDiverHead"), TEXT("SM_OwlHead"), FVector(4.009, 3.417, 3.524), FVector(26, 0, 106), FVector(0, 0, 0), false);
	Body.Part(TEXT("Arm"), TEXT("SM_GK_DeepDiverArm"), TEXT("SM_HeronHead"), FVector(2.297, 3.625, 7.321), FVector(14, 100, 12), FVector(28, 21, -57), true);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_DeepDiverTail"), TEXT("SM_EelTail"), FVector(2.219, 15.000, 2.471), FVector(-99, 0, 24), FVector(-31, 0, -17), false);
	Body.Legs(2, 22.f, 55.f, 129.f, TEXT("SM_EngineThigh"), 142.4f, TEXT("SM_EngineShin"), 160.3f);
}

void AGloamTangleHart::BuildBody()
{
	NearLimit = 41.f;
	FarLimit = 375.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 204.f, Row.Speed, 174.f, 0.438f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepStagBody"), TEXT("SM_MeridianCore"), FVector(1.756, 1.056, 0.994));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepStagHead"), TEXT("SM_OwlHead"), FVector(3.420, 2.297, 4.075), FVector(137, 0, 90), FVector(0, 0, 0), false);
	Body.Part(TEXT("Feeler"), TEXT("SM_GK_DeepStagFeeler"), TEXT("SM_HeronHead"), FVector(2.438, 4.833, 6.000), FVector(136, 27, 136), FVector(-11, 44, 68), true);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_DeepStagTail"), TEXT("SM_EelTail"), FVector(1.984, 9.889, 2.529), FVector(-128, 0, 32), FVector(-32, 0, 15), false);
	Body.Legs(4, 87.f, 46.f, 147.f, TEXT("SM_BoarThigh"), 43.9f, TEXT("SM_BoarShank"), 40.8f);
}

void AGloamPistonDrake::BuildBody()
{
	NearLimit = 68.f;
	FarLimit = 411.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 167.f, Row.Speed, 143.f, 0.482f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepDrakeBody"), TEXT("SM_MeridianCore"), FVector(1.863, 1.275, 1.081));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepDrakeHead"), TEXT("SM_OwlHead"), FVector(4.444, 3.012, 2.555), FVector(154, 0, 25), FVector(0, 0, 0), false);
	Body.Part(TEXT("Wing"), TEXT("SM_GK_DeepDrakeWing"), TEXT("SM_OwlWing"), FVector(2.790, 1.448, 6.620), FVector(-8, 75, 48), FVector(-41, 46, 29), true);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_DeepDrakeTail"), TEXT("SM_EelTail"), FVector(3.078, 13.889, 3.500), FVector(-118, 0, 14), FVector(-78, 0, -23), false);
	Body.Legs(4, 92.f, 55.f, 114.f, TEXT("SM_BoarThigh"), 43.9f, TEXT("SM_BoarShank"), 40.8f);
}

void AGloamGlassScorpion::BuildBody()
{
	NearLimit = 177.f;
	FarLimit = 371.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Crawl, 135.f, Row.Speed, 115.f, 0.281f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepScorpionBody"), TEXT("SM_MeridianCore"), FVector(1.725, 1.363, 0.925));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepScorpionHead"), TEXT("SM_OwlHead"), FVector(3.224, 2.645, 2.137), FVector(106, 0, 9), FVector(0, 0, 0), false);
	Body.Part(TEXT("Pincer"), TEXT("SM_GK_DeepScorpionPincer"), TEXT("SM_HeronHead"), FVector(2.844, 4.833, 3.107), FVector(58, 58, 3), FVector(70, 43, 0), true);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_DeepScorpionTail"), TEXT("SM_EelTail"), FVector(3.500, 11.667, 8.176), FVector(-99, 0, 36), FVector(2, 0, 103), false);
	Body.Legs(8, 74.f, 52.f, 95.f, TEXT("SM_NacreThigh"), 96.0f, TEXT("SM_NacreShin"), 124.0f);
}

void AGloamMoonHarvester::BuildBody()
{
	NearLimit = 162.f;
	FarLimit = 419.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 214.f, Row.Speed, 183.f, 0.322f, 7.f, 19.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepMantisBody"), TEXT("SM_MeridianCore"), FVector(1.256, 0.831, 1.269));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepMantisHead"), TEXT("SM_OwlHead"), FVector(2.244, 2.838, 2.731), FVector(72, 0, 106), FVector(0, 0, 0), false);
	Body.Part(TEXT("Arm"), TEXT("SM_GK_DeepMantisArm"), TEXT("SM_HeronHead"), FVector(2.922, 2.667, 8.143), FVector(34, 68, 38), FVector(71, 16, -29), true);
	Body.Part(TEXT("Wing"), TEXT("SM_GK_DeepMantisWing"), TEXT("SM_OwlWing"), FVector(3.395, 1.310, 3.380), FVector(-56, 48, 49), FVector(-54, 41, -14), true);
}

void AGloamBlackQuill::BuildBody()
{
	NearLimit = 292.f;
	FarLimit = 568.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 200.f, Row.Speed, 171.f, 0.363f, 6.f, 25.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepQuillBody"), TEXT("SM_MeridianCore"), FVector(1.281, 0.838, 1.044));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepQuillHead"), TEXT("SM_OwlHead"), FVector(3.660, 2.297, 2.291), FVector(87, 0, 38), FVector(0, 0, 0), false);
	Body.Part(TEXT("Wing"), TEXT("SM_GK_DeepQuillWing"), TEXT("SM_OwlWing"), FVector(2.739, 1.825, 4.718), FVector(3, 48, 19), FVector(-31, 65, 0), true);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_DeepQuillTail"), TEXT("SM_EelTail"), FVector(3.531, 12.444, 3.059), FVector(-66, 0, 5), FVector(-85, 0, -13), false);
}

void AGloamWhiteCrucible::BuildBody()
{
	NearLimit = 87.f;
	FarLimit = 412.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 208.f, Row.Speed, 178.f, 0.438f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepBellowsBody"), TEXT("SM_MeridianCore"), FVector(1.419, 1.450, 1.331));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepBellowsHead"), TEXT("SM_OwlHead"), FVector(3.551, 2.645, 2.775), FVector(51, 0, 94), FVector(0, 0, 0), false);
	Body.Part(TEXT("Arm"), TEXT("SM_GK_DeepBellowsArm"), TEXT("SM_HeronHead"), FVector(2.203, 4.750, 6.536), FVector(33, 102, 23), FVector(51, 8, 11), true);
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_DeepBellowsSpin1"), TEXT("SM_MeridianRingInner"), FVector(0.711, 0.711, 3.100), FVector(-47, 0, 124), FVector(0, 0, 0), false);
	Body.Legs(2, 23.f, 56.f, 123.f, TEXT("SM_EngineThigh"), 142.4f, TEXT("SM_EngineShin"), 160.3f);
}

void AGloamSaltMatron::BuildBody()
{
	NearLimit = 76.f;
	FarLimit = 360.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Crawl, 156.f, Row.Speed, 133.f, 0.281f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepCrabBody"), TEXT("SM_MeridianCore"), FVector(1.556, 1.656, 1.113));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepCrabHead"), TEXT("SM_OwlHead"), FVector(3.246, 2.819, 3.018), FVector(99, 0, 72), FVector(0, 0, 0), false);
	Body.Part(TEXT("Pincer"), TEXT("SM_GK_DeepCrabPincer"), TEXT("SM_HeronHead"), FVector(2.828, 5.458, 4.143), FVector(37, 72, 8), FVector(72, 51, 0), true);
	Body.Part(TEXT("Spine"), TEXT("SM_GK_DeepCrabSpine"), TEXT("SM_HeronHead"), FVector(3.188, 9.250, 4.214), FVector(-6, 0, 86), FVector(0, 0, 0), false);
	Body.Legs(6, 65.f, 60.f, 108.f, TEXT("SM_NacreThigh"), 96.0f, TEXT("SM_NacreShin"), 124.0f);
}

void AGloamOrchidHydra::BuildBody()
{
	NearLimit = 239.f;
	FarLimit = 496.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 197.f, Row.Speed, 168.f, 0.322f, 4.f, 17.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepHydraBody"), TEXT("SM_MeridianCore"), FVector(1.450, 1.469, 1.394));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepHydraHead"), TEXT("SM_OwlHead"), FVector(2.941, 2.761, 4.031), FVector(85, 0, 116), FVector(0, 0, 0), false);
	Body.Part(TEXT("Feeler"), TEXT("SM_GK_DeepHydraFeeler"), TEXT("SM_HeronHead"), FVector(2.438, 5.708, 7.857), FVector(23, 67, 61), FVector(20, 42, 65), true);
	Body.Part(TEXT("Fin"), TEXT("SM_GK_DeepHydraFin"), TEXT("SM_HeronHead"), FVector(3.016, 5.500, 3.393), FVector(-13, 83, -35), FVector(-33, 39, 11), true);
}

void AGloamSapphireJudge::BuildBody()
{
	NearLimit = 230.f;
	FarLimit = 468.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 240.f, Row.Speed, 205.f, 0.363f, 3.f, 17.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepJudgeBody"), TEXT("SM_MeridianCore"), FVector(1.200, 1.306, 1.619));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepJudgeHead"), TEXT("SM_OwlHead"), FVector(3.834, 2.645, 3.348), FVector(36, 0, 130), FVector(0, 0, 0), false);
	Body.Part(TEXT("Arm"), TEXT("SM_GK_DeepJudgeArm"), TEXT("SM_HeronHead"), FVector(2.609, 3.458, 7.929), FVector(17, 87, 65), FVector(56, 19, -43), true);
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_DeepJudgeSpin1"), TEXT("SM_MeridianRingInner"), FVector(0.693, 0.693, 3.950), FVector(-48, 0, 115), FVector(0, 0, 0), false);
}

void AGloamBronzeAbbot::BuildBody()
{
	NearLimit = 110.f;
	FarLimit = 403.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 245.f, Row.Speed, 209.f, 0.394f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepAbbotBody"), TEXT("SM_MeridianCore"), FVector(1.400, 1.444, 1.600));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepAbbotHead"), TEXT("SM_OwlHead"), FVector(3.137, 2.857, 3.040), FVector(28, 0, 125), FVector(0, 0, 0), false);
	Body.Part(TEXT("Arm"), TEXT("SM_GK_DeepAbbotArm"), TEXT("SM_HeronHead"), FVector(1.859, 4.958, 5.964), FVector(14, 104, 54), FVector(33, 12, -58), true);
	Body.Part(TEXT("Hang"), TEXT("SM_GK_DeepAbbotHang"), TEXT("SM_HeronHead"), FVector(1.031, 2.667, 6.250), FVector(81, 54, 8), FVector(17, 6, -68), true);
	Body.Legs(2, 22.f, 55.f, 142.f, TEXT("SM_EngineThigh"), 142.4f, TEXT("SM_EngineShin"), 160.3f);
}

void AGloamFlourTitan::BuildBody()
{
	NearLimit = 8.f;
	FarLimit = 389.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 216.f, Row.Speed, 185.f, 0.438f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepMillBody"), TEXT("SM_MeridianCore"), FVector(1.587, 1.456, 1.406));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepMillHead"), TEXT("SM_OwlHead"), FVector(3.551, 2.838, 2.621), FVector(57, 0, 97), FVector(0, 0, 0), false);
	Body.Part(TEXT("Arm"), TEXT("SM_GK_DeepMillArm"), TEXT("SM_HeronHead"), FVector(2.141, 5.125, 6.893), FVector(26, 114, 10), FVector(37, 14, -49), true);
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_DeepMillSpin1"), TEXT("SM_MeridianRingInner"), FVector(0.971, 0.971, 3.950), FVector(-36, 0, 141), FVector(0, 0, 0), false);
	Body.Legs(2, 25.f, 56.f, 126.f, TEXT("SM_EngineThigh"), 142.4f, TEXT("SM_EngineShin"), 160.3f);
}

void AGloamNightPorter::BuildBody()
{
	NearLimit = 188.f;
	FarLimit = 425.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 213.f, Row.Speed, 182.f, 0.322f, 2.f, 16.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepPorterBody"), TEXT("SM_MeridianCore"), FVector(1.194, 1.325, 1.525));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepPorterHead"), TEXT("SM_OwlHead"), FVector(2.854, 3.050, 3.084), FVector(36, 0, 110), FVector(0, 0, 0), false);
	Body.Part(TEXT("Arm"), TEXT("SM_GK_DeepPorterArm"), TEXT("SM_HeronHead"), FVector(2.922, 2.750, 8.250), FVector(9, 91, 25), FVector(56, 16, -43), true);
	Body.Part(TEXT("Hang"), TEXT("SM_GK_DeepPorterHang"), TEXT("SM_HeronHead"), FVector(0.844, 2.458, 5.893), FVector(74, 44, -14), FVector(14, 4, -69), true);
}

void AGloamSpoolHound::BuildBody()
{
	NearLimit = 0.f;
	FarLimit = 337.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 170.f, Row.Speed, 145.f, 0.526f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepHoundBody"), TEXT("SM_MeridianCore"), FVector(1.731, 1.019, 0.919));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepHoundHead"), TEXT("SM_OwlHead"), FVector(3.442, 2.838, 3.943), FVector(139, 0, 40), FVector(0, 0, 0), false);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_DeepHoundTail"), TEXT("SM_EelTail"), FVector(3.266, 8.556, 4.971), FVector(-108, 0, 48), FVector(-76, 0, 37), false);
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_DeepHoundSpin1"), TEXT("SM_MeridianRingInner"), FVector(0.471, 0.471, 4.400), FVector(-11, 0, 81), FVector(0, 0, 0), false);
	Body.Legs(4, 86.f, 44.f, 120.f, TEXT("SM_BoarThigh"), 43.9f, TEXT("SM_BoarShank"), 40.8f);
}

void AGloamRoyalDrone::BuildBody()
{
	NearLimit = 185.f;
	FarLimit = 492.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 200.f, Row.Speed, 171.f, 0.240f, 14.f, 24.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepHornetBody"), TEXT("SM_MeridianCore"), FVector(1.587, 1.031, 0.925));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepHornetHead"), TEXT("SM_OwlHead"), FVector(2.854, 2.606, 2.952), FVector(120, 0, 27), FVector(0, 0, 0), false);
	Body.Part(TEXT("Wing"), TEXT("SM_GK_DeepHornetWing"), TEXT("SM_OwlWing"), FVector(2.941, 1.508, 3.873), FVector(-4, 55, 34), FVector(-36, 66, 9), true);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_DeepHornetTail"), TEXT("SM_EelTail"), FVector(2.328, 10.444, 2.971), FVector(-115, 0, -11), FVector(-62, 0, -25), false);
}

void AGloamFenOracle::BuildBody()
{
	NearLimit = 211.f;
	FarLimit = 488.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Hop, 153.f, Row.Speed, 131.f, 0.281f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepToadBody"), TEXT("SM_MeridianCore"), FVector(1.406, 1.637, 1.069));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepToadHead"), TEXT("SM_OwlHead"), FVector(3.420, 4.730, 3.282), FVector(82, 0, 40), FVector(0, 0, 0), false);
	Body.Part(TEXT("Jaw"), TEXT("SM_GK_DeepToadJaw"), TEXT("SM_HeronHead"), FVector(1.984, 8.458, 2.750), FVector(77, 0, -9), FVector(39, 0, -23), false);
	Body.Part(TEXT("Hang"), TEXT("SM_GK_DeepToadHang"), TEXT("SM_HeronHead"), FVector(1.016, 2.792, 5.679), FVector(63, 117, 41), FVector(8, 6, -45), true);
	Body.Legs(4, 70.f, 71.f, 102.f, TEXT("SM_BoarThigh"), 43.9f, TEXT("SM_BoarShank"), 40.8f);
}

void AGloamIvoryCarver::BuildBody()
{
	NearLimit = 50.f;
	FarLimit = 393.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 214.f, Row.Speed, 183.f, 0.438f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepElephantBody"), TEXT("SM_MeridianCore"), FVector(1.981, 1.413, 1.419));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepElephantHead"), TEXT("SM_OwlHead"), FVector(4.248, 4.575, 5.198), FVector(145, 0, 0), FVector(0, 0, 0), false);
	Body.Part(TEXT("Pincer"), TEXT("SM_GK_DeepElephantPincer"), TEXT("SM_HeronHead"), FVector(3.484, 2.250, 4.536), FVector(169, 76, -27), FVector(72, 13, -32), true);
	Body.Part(TEXT("Fin"), TEXT("SM_GK_DeepElephantFin"), TEXT("SM_HeronHead"), FVector(2.062, 5.250, 5.786), FVector(103, 88, 42), FVector(-15, 33, 0), true);
	Body.Legs(4, 98.f, 61.f, 144.f, TEXT("SM_BoarThigh"), 43.9f, TEXT("SM_BoarShank"), 40.8f);
}

void AGloamKeeperOfDawn::BuildBody()
{
	NearLimit = 233.f;
	FarLimit = 541.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 248.f, Row.Speed, 212.f, 0.363f, 5.f, 19.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepSunBody"), TEXT("SM_MeridianCore"), FVector(1.419, 1.381, 1.344));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepSunHead"), TEXT("SM_OwlHead"), FVector(3.137, 2.568, 3.480), FVector(70, 0, 99), FVector(0, 0, 0), false);
	Body.Part(TEXT("Wing"), TEXT("SM_GK_DeepSunWing"), TEXT("SM_OwlWing"), FVector(3.092, 1.815, 7.887), FVector(-7, 63, 32), FVector(-18, 67, 4), true);
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_DeepSunSpin1"), TEXT("SM_MeridianRingInner"), FVector(1.079, 1.079, 5.050), FVector(-36, 0, 137), FVector(0, 0, 0), false);
}

void AGloamSiltSkater::BuildBody()
{
	NearLimit = 72.f;
	FarLimit = 274.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 60.f, Row.Speed, 51.f, 0.240f, 14.f, 21.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepSkaterBody"), TEXT("SM_MeridianCore"), FVector(0.600, 0.344, 0.287));
	Body.Part(TEXT("Fin"), TEXT("SM_GK_DeepSkaterFin"), TEXT("SM_HeronHead"), FVector(0.750, 2.167, 0.679), FVector(3, 18, 2), FVector(-8, 15, 0), true);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_DeepSkaterTail"), TEXT("SM_EelTail"), FVector(0.969, 3.667, 0.765), FVector(-40, 0, 1), FVector(-22, 0, 2), false);
}

void AGloamOpalCrab::BuildBody()
{
	NearLimit = 43.f;
	FarLimit = 236.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Crawl, 62.f, Row.Speed, 53.f, 0.281f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepOpalBody"), TEXT("SM_MeridianCore"), FVector(0.537, 0.619, 0.406));
	Body.Part(TEXT("Pincer"), TEXT("SM_GK_DeepOpalPincer"), TEXT("SM_HeronHead"), FVector(1.125, 1.708, 1.357), FVector(25, 31, 1), FVector(28, 14, 2), true);
	Body.Legs(6, 27.f, 27.f, 42.f, TEXT("SM_CrabThigh"), 42.0f, TEXT("SM_CrabShin"), 54.0f);
}

void AGloamRiggingWasp::BuildBody()
{
	NearLimit = 274.f;
	FarLimit = 502.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 91.f, Row.Speed, 78.f, 0.322f, 18.f, 26.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepWaspBody"), TEXT("SM_MeridianCore"), FVector(0.644, 0.356, 0.369));
	Body.Part(TEXT("Wing"), TEXT("SM_GK_DeepWaspWing"), TEXT("SM_OwlWing"), FVector(1.025, 0.714, 1.479), FVector(0, 19, 13), FVector(-11, 28, 2), true);
	Body.Part(TEXT("Tail"), TEXT("SM_GK_DeepWaspTail"), TEXT("SM_EelTail"), FVector(0.906, 3.444, 0.941), FVector(-38, 0, -2), FVector(-18, 0, -6), false);
}

void AGloamVineSaw::BuildBody()
{
	NearLimit = 35.f;
	FarLimit = 248.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Crawl, 60.f, Row.Speed, 51.f, 0.363f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepVineBody"), TEXT("SM_MeridianCore"), FVector(0.550, 0.419, 0.369));
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_DeepVineSpin1"), TEXT("SM_MeridianRingInner"), FVector(0.407, 0.407, 1.350), FVector(0, 0, 26), FVector(0, 0, 0), false);
	Body.Part(TEXT("Jaw"), TEXT("SM_GK_DeepVineJaw"), TEXT("SM_HeronHead"), FVector(0.828, 1.917, 1.536), FVector(36, 0, -2), FVector(0, 0, 0), false);
	Body.Legs(4, 27.f, 18.f, 41.f, TEXT("SM_CrabThigh"), 42.0f, TEXT("SM_CrabShin"), 54.0f);
}

void AGloamRimeAcolyte::BuildBody()
{
	NearLimit = 308.f;
	FarLimit = 606.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 116.f, Row.Speed, 99.f, 0.240f, 4.f, 15.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepAcolyteBody"), TEXT("SM_MeridianCore"), FVector(0.506, 0.537, 0.806));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepAcolyteHead"), TEXT("SM_OwlHead"), FVector(1.460, 1.216, 1.432), FVector(19, 0, 63), FVector(0, 0, 0), false);
	Body.Part(TEXT("Arm"), TEXT("SM_GK_DeepAcolyteArm"), TEXT("SM_HeronHead"), FVector(1.000, 1.000, 3.071), FVector(5, 33, 22), FVector(22, 11, -23), true);
}

void AGloamPearlGuard::BuildBody()
{
	NearLimit = 8.f;
	FarLimit = 255.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 131.f, Row.Speed, 112.f, 0.526f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepGuardBody"), TEXT("SM_MeridianCore"), FVector(0.537, 0.531, 0.631));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepGuardHead"), TEXT("SM_OwlHead"), FVector(1.394, 1.293, 1.300), FVector(14, 0, 48), FVector(0, 0, 0), false);
	Body.Part(TEXT("Arm"), TEXT("SM_GK_DeepGuardArm"), TEXT("SM_HeronHead"), FVector(1.828, 1.625, 2.893), FVector(11, 38, 13), FVector(37, 13, -14), true);
	Body.Legs(2, 9.f, 20.f, 86.f, TEXT("SM_UsherThigh"), 46.0f, TEXT("SM_UsherShin"), 46.0f);
}

void AGloamDepthCharge::BuildBody()
{
	NearLimit = 14.f;
	FarLimit = 199.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Hop, 81.f, Row.Speed, 69.f, 0.322f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepChargeBody"), TEXT("SM_MeridianCore"), FVector(0.487, 0.475, 0.519));
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_DeepChargeSpin1"), TEXT("SM_MeridianRingInner"), FVector(0.289, 0.289, 1.700), FVector(0, 0, 46), FVector(0, 0, 0), false);
	Body.Legs(4, 24.f, 21.f, 55.f, TEXT("SM_CrabThigh"), 42.0f, TEXT("SM_CrabShin"), 54.0f);
}

void AGloamMossback::BuildBody()
{
	NearLimit = 12.f;
	FarLimit = 206.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Walk, 91.f, Row.Speed, 78.f, 0.394f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepMossbackBody"), TEXT("SM_MeridianCore"), FVector(0.719, 0.544, 0.481));
	Body.Part(TEXT("Head"), TEXT("SM_GK_DeepMossbackHead"), TEXT("SM_OwlHead"), FVector(1.765, 1.255, 1.344), FVector(52, 0, 23), FVector(0, 0, 0), false);
	Body.Part(TEXT("Spine"), TEXT("SM_GK_DeepMossbackSpine"), TEXT("SM_HeronHead"), FVector(1.219, 3.375, 1.857), FVector(-2, 0, 39), FVector(0, 0, 0), false);
	Body.Legs(4, 36.f, 23.f, 65.f, TEXT("SM_BoarThigh"), 43.9f, TEXT("SM_BoarShank"), 40.8f);
}

void AGloamCoalWorm::BuildBody()
{
	NearLimit = 108.f;
	FarLimit = 356.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Crawl, 58.f, Row.Speed, 46.f, 0.240f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepWormBody"), TEXT("SM_MeridianCore"), FVector(0.713, 0.400, 0.350));
	Body.Part(TEXT("Tail"), TEXT("SM_GK_DeepWormTail"), TEXT("SM_EelTail"), FVector(1.062, 5.444, 1.441), FVector(-42, 0, 0), FVector(-24, 0, 0), false);
	Body.Part(TEXT("Jaw"), TEXT("SM_GK_DeepWormJaw"), TEXT("SM_HeronHead"), FVector(0.906, 2.250, 1.821), FVector(45, 0, -6), FVector(0, 0, 0), false);
}

void AGloamStarMoth::BuildBody()
{
	NearLimit = 225.f;
	FarLimit = 516.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 95.f, Row.Speed, 81.f, 0.281f, 10.f, 22.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepMothBody"), TEXT("SM_MeridianCore"), FVector(0.487, 0.381, 0.512));
	Body.Part(TEXT("Wing"), TEXT("SM_GK_DeepMothWing"), TEXT("SM_OwlWing"), FVector(1.328, 0.754, 3.028), FVector(0, 21, 11), FVector(-8, 31, 1), true);
}

void AGloamInkSnail::BuildBody()
{
	NearLimit = 135.f;
	FarLimit = 355.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Crawl, 56.f, Row.Speed, 44.f, 0.322f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepSnailBody"), TEXT("SM_MeridianCore"), FVector(0.756, 0.431, 0.344));
	Body.Part(TEXT("Spine"), TEXT("SM_GK_DeepSnailSpine"), TEXT("SM_HeronHead"), FVector(1.469, 2.708, 3.000), FVector(-18, 0, 36), FVector(0, 0, 0), false);
	Body.Part(TEXT("Feeler"), TEXT("SM_GK_DeepSnailFeeler"), TEXT("SM_HeronHead"), FVector(0.344, 0.667, 1.857), FVector(48, 19, 20), FVector(6, 2, 19), true);
}

void AGloamChoirMask::BuildBody()
{
	NearLimit = 286.f;
	FarLimit = 581.f;
	const GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::Float, 111.f, Row.Speed, 95.f, 0.363f, 5.f, 17.f);
	Body.Part(TEXT("Body"), TEXT("SM_GK_DeepMaskBody"), TEXT("SM_MeridianCore"), FVector(0.356, 0.463, 0.594));
	Body.Part(TEXT("Hang"), TEXT("SM_GK_DeepMaskHang"), TEXT("SM_HeronHead"), FVector(0.266, 0.667, 2.643), FVector(0, 21, -36), FVector(0, 1, -16), true);
	Body.Part(TEXT("Spin1"), TEXT("SM_GK_DeepMaskSpin1"), TEXT("SM_MeridianRingInner"), FVector(0.279, 0.279, 1.600), FVector(-9, 0, 57), FVector(0, 0, 0), false);
}

#include "GloamSeaBodies.inl"
