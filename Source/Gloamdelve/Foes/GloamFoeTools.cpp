#include "GloamFoeTools.h"

#include "GloamFoe.h"
#include "GloamGameMode.h"
#include "GloamPuppet.h"

FVector GloamFoeTools::Way(float Degrees)
{
	return FVector(FMath::Cos(FMath::DegreesToRadians(Degrees)), FMath::Sin(FMath::DegreesToRadians(Degrees)), 0.f);
}

FVector GloamFoeTools::RoundAt(const AGloamFoe& Foe, const FVector& Centre, float Distance, float Ring, float& RoundWay)
{
	const FVector Here = Foe.GetActorLocation();
	const FVector Out = (Here - Centre).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	const AGloamGameMode* Mode = AGloamGameMode::Get(&Foe);
	for (int32 Try = 0; Try < 2; ++Try)
	{
		const FVector Side(-Out.Y * RoundWay, Out.X * RoundWay, 0.0);
		const FVector Along = (Side + Out * FMath::Clamp((Ring - Distance) / 130.f, -1.2f, 1.2f)).GetSafeNormal2D();
		if (!Mode || Mode->IsWalkable(Here + Along * 130.0)) { return Along; }
		RoundWay = -RoundWay;
	}
	return -Out;
}

FTransform GloamFoeTools::Seated(const FVector& At, const FVector& Seat, bool bLeft, float Scale)
{
	const FVector Moved(Seat.X, bLeft ? -Seat.Y : Seat.Y, Seat.Z);
	return FTransform(FQuat::Identity, At + Moved * Scale, FVector(Scale));
}

void GloamFoeTools::BuildPerson(UGloamPuppet& Puppet, float Speed)
{
	Puppet.SetGait(EGloamGait::Walk, 145.f, Speed);
	Puppet.Style.FootWeight = 0.25f;
	Puppet.Style.Breath = 1.5f;
	Puppet.Style.ArmRaise = 0.7f;
	Puppet.AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 78.f));
	Puppet.AddPart(TEXT("Body"), TEXT("SM_DiverBody"));
	for (const float Right : { -1.f, 1.f })
	{
		const bool bLeft = Right < 0.f;
		const FName Leg = bLeft ? TEXT("LegL") : TEXT("LegR");
		const FName Knee = bLeft ? TEXT("KneeL") : TEXT("KneeR");
		const FName Hand = bLeft ? TEXT("ArmL") : TEXT("ArmR");
		Puppet.AddJoint(Leg, TEXT("Body"), FVector(0.f, 16.f * Right, 7.f), FRotator(11.f, 0.f, 0.f));
		Puppet.AddPart(Leg, TEXT("SM_UsherThigh"), bLeft);
		Puppet.AddJoint(Knee, Leg, FVector(0.f, 0.f, -43.f), FRotator(-20.f, 0.f, 0.f));
		Puppet.AddPart(Knee, TEXT("SM_UsherShin"), bLeft);
		Puppet.AddJoint(Hand, TEXT("Body"), FVector(0.f, 37.f * Right, 64.f), FRotator(bLeft ? 14.f : 26.f, 0.f, 0.f));
		Puppet.AddPart(Hand, TEXT("SM_UsherArm"), bLeft);
	}
	Puppet.AddJoint(TEXT("Head"), TEXT("Body"), FVector(3.f, 0.f, 70.f));
	Puppet.AddPart(TEXT("Head"), TEXT("SM_UsherHead"));
}
