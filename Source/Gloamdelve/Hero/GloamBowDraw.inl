// The static bow belongs to an ordinary equipment socket. Only while an
// arrow is nocked, pivot the riser in the palm and draw its two strands.
namespace GloamBowLocal
{
	struct FTie { const TCHAR* Name; FVector2D End; };
	const FTie Symmetric[] =
	{
#include "Hero/GloamBowTies.inl"
	};
	static_assert(UE_ARRAY_COUNT(Symmetric) == 94, "Each new bow needs two string anchors");

	struct FProfile
	{
		FVector Pivot = FVector::ZeroVector;
		FVector Low = FVector::ZeroVector;
		FVector High = FVector::ZeroVector;
		FVector Nock = FVector::ZeroVector;
		bool bHarp = false;
	};

	bool Profile(FName MeshName, FProfile& Shape)
	{
		const FName Id = GloamHdProps::HeldKind(GloamHdProps::Plain(MeshName));
		Shape = FProfile();
		if (Id == TEXT("SM_HeldReelBow"))
		{
			Shape.Pivot.X = 9.;
			Shape.High = FVector(-6.6, 0., 69.5);
			Shape.Low = FVector(-6.6, 0., -69.5);
			Shape.Nock.X = -19.2;
			return true;
		}
		if (Id == TEXT("SM_HeldRibBow"))
		{
			Shape.High = FVector(-18., 0., 72.);
			Shape.Low = FVector(-18., 0., -72.);
			Shape.Nock.X = -27.;
			return true;
		}
		if (Id == TEXT("SM_HeldHarpBow"))
		{
			Shape.High = FVector(-27., 0., 83.);
			Shape.Low = FVector(-27., 0., -52.);
			Shape.Nock.X = -27.;
			Shape.bHarp = true; // The other harp strings stay on the instrument.
			return true;
		}
		static const TMap<FName,FVector2D> Ends = []()
		{
			TMap<FName,FVector2D> Map;
			for (const FTie& Entry : Symmetric) { Map.Add(FName(Entry.Name), Entry.End); }
			return Map;
		}();
		const FVector2D* Tie = Ends.Find(Id);
		if (!Tie) { return false; }
		Shape.High = FVector(Tie->X, 0., Tie->Y);
		Shape.Low = FVector(Tie->X, 0., -Tie->Y);
		Shape.Nock.X = Tie->X + (Tie->Y == 76. ? 0. : 9.);
		return true;
	}

	// Each strand is a 100 cm cylindrical beam aligned with +X.
	FTransform Strand(const FVector& From, const FVector& To, double Scale)
	{
		const FVector Span = To - From;
		return FTransform(Span.Rotation(), (From + To) * .5, FVector(Span.Size() * .01, .0108 * Scale, .0108 * Scale));
	}

	FTransform Roll(const FVector& Pivot, const FVector& Nock, const FVector& Pin, double Weight)
	{
		const FVector Aim = (Pin - Pivot) * (Nock.X < 0. ? -1. : 1.);
		const double Limit = FMath::DegreesToRadians(82.);
		const double Angle = FMath::Clamp(FMath::Atan2(Aim.Y, Aim.X), -Limit, Limit) * Weight;
		const FQuat Turn(FVector::UpVector, Angle);
		return FTransform(Turn, Pivot - Turn.RotateVector(Pivot));
	}
}

void UGloamBody::RestString()
{
	if (BowSide == INDEX_NONE) { return; }
	if (UStaticMeshComponent* Bow = Thing[BowSide])
	{
		Bow->SetRelativeTransform(BowHome);
		if (BowSlot != INDEX_NONE && BowThread) { Bow->SetMaterial(BowSlot, BowThread); }
	}
	for (auto& Line : BowLines) { if (Line) { Line->SetVisibility(false); } }
	BowSide = BowSlot = INDEX_NONE;
	BowThread = nullptr;
	DrawAmount = 0.f;
	bTracedDraw = false;
}

bool UGloamBody::StartString()
{
	using namespace GloamBowLocal;
	FProfile Shape;
	// A hero's active item may occupy either equipment slot, even if the
	// bow is attached at hand_l. A borrowed skill may hide that item.
	const int32 Side = Profile(Held[1], Shape) ? 1 : (Profile(Held[0], Shape) ? 0 : INDEX_NONE);
	if (Side == INDEX_NONE || !Thing[Side] || !Thing[Side]->IsVisible()) { return false; }
	UStaticMeshComponent* Bow = Thing[Side];
	if (!Bow->GetStaticMesh()) { return false; }
	int32 Slot = INDEX_NONE;
	if (!Shape.bHarp)
	{
		Slot = Bow->GetMaterialIndex(TEXT("Linen"));
		if (Slot == INDEX_NONE)
		{
			// Higher grade legacy bows use a luminous string.
			const TArray<FName> Names = Bow->GetMaterialSlotNames();
			Slot = Names.IndexOfByPredicate([](FName Name){ return Name.ToString().StartsWith(TEXT("Heart_")); });
		}
		if (Slot == INDEX_NONE) { return false; }
	}
	UMaterialInterface* Thread = Slot != INDEX_NONE ? Bow->GetMaterial(Slot) :
		LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/MI_Linen.MI_Linen"));
	if (!Thread) { return false; }
	if (Slot != INDEX_NONE && !ClearCord)
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Fx/M_FxBeam.M_FxBeam"));
		if (!Base) { return false; }
		ClearCord = UMaterialInstanceDynamic::Create(Base, this);
		if (!ClearCord) { return false; }
		ClearCord->SetVectorParameterValue(TEXT("Tint"), FLinearColor::Transparent);
		ClearCord->SetScalarParameterValue(TEXT("Glow"), 0.f);
	}
	if (!BowLines[0])
	{
		if (!Extra(BowLines[0], this)) { return false; }
		// The action clock advances before the parallel pose evaluation.
		// The limbs and the string must also agree *after* the new hands
		// arrive, particularly on a fast shot at low frame rates. Register
		// once, only on a body that has actually drawn a bow. The weak
		// delegate and its subject share the lifetime of this component.
		RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateWeakLambda(this, [this]()
		{
			if (BowSide == INDEX_NONE || !bDressed || !IsRegistered() || !Mount[BowSide] || !Palm[0] || !Palm[1]) { return; }
			// The delegate runs before the usual child socket propagation.
			Palm[0]->UpdateComponentToWorld();
			Palm[1]->UpdateComponentToWorld();
			Mount[BowSide]->UpdateComponentToWorld();
			StepArrow(0.f); // recompute positions without advancing the release a second time
#if !UE_BUILD_SHIPPING
			if (!bTracedDraw && DrawAmount >= .999f && Arrow && Arrow->IsVisible() && BowSide != INDEX_NONE
				&& FParse::Param(FCommandLine::Get(), TEXT("GloamTracePreview")))
			{
				// Measure actual component endpoints after socket propagation.
				const FVector Pin = Arrow->GetComponentTransform().TransformPosition(FVector(-38.5, 0., 0.));
				double Error = FVector::Distance(Pin, Palm[1]->GetComponentLocation());
				for (int32 End = 0; End < 2; ++End)
				{
					const FTransform& Cord = BowLines[End]->GetComponentTransform();
					const FVector TipAt = Thing[BowSide]->GetComponentTransform().TransformPosition(BowTips[End]);
					Error = FMath::Max(Error, FVector::Distance(Cord.TransformPosition(FVector(-50., 0., 0.)), TipAt));
					Error = FMath::Max(Error, FVector::Distance(Cord.TransformPosition(FVector(50., 0., 0.)), Pin));
				}
				UE_LOG(LogGloam, Display, TEXT("STUDIO DRAW mesh %s nockError %.4f"), *Held[BowSide].ToString(), Error);
				bTracedDraw = true;
			}
#endif
		}));
	}
	for (auto& Part : BowLines)
	{
		UStaticMeshComponent* Line = Extra(Part, this);
		if (!Line) { return false; }
		if (!Line->GetStaticMesh())
		{
			if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Line, TEXT("SM_FxBeam")); }
			if (!Line->GetStaticMesh()) { return false; }
			Line->SetCastShadow(false);
		}
		for (int32 Mat = 0; Mat < Line->GetNumMaterials(); ++Mat) { Line->SetMaterial(Mat, Thread); }
	}
	BowHome = Bow->GetRelativeTransform();
	BowPivot = Shape.Pivot;
	BowTips[0] = Shape.Low;
	BowTips[1] = Shape.High;
	BowNock = Shape.Nock;
	BowThread = Thread;
	BowSide = Side;
	BowSlot = Slot;
	if (Slot != INDEX_NONE) { Bow->SetMaterial(Slot, ClearCord); }
	return true;
}

void UGloamBody::StepString(float Amount, float DeltaTime)
{
	if (BowSide == INDEX_NONE && (Amount <= 0.f || !StartString())) { return; }
	UStaticMeshComponent* Bow = Thing[BowSide];
	if (GoneAge >= 0.f || !Bow || !Bow->IsVisible() || !Palm[1] || !Mount[BowSide])
	{
		RestString();
		return;
	}
	if (Amount >= 0.f)
	{
		DrawAmount = Amount;
		const FTransform Socket = BowHome * Mount[BowSide]->GetComponentTransform();
		PulledTo = Socket.InverseTransformPosition(Palm[1]->GetComponentLocation());
	}
	else
	{
		// The arrow flies immediately. Relax the limbs over the next 90 ms.
		DrawAmount = FMath::Max(0.f, DrawAmount - DeltaTime * 11.f);
		if (DrawAmount <= 0.f) { RestString(); return; }
	}
	const FTransform Turn = GloamBowLocal::Roll(BowPivot, BowNock, PulledTo, DrawAmount);
	Bow->SetRelativeTransform(Turn * BowHome);
	const FTransform& Pose = Bow->GetComponentTransform();
	const FVector Pull = FMath::Lerp(BowNock, Turn.InverseTransformPosition(PulledTo), static_cast<double>(DrawAmount));
	const FVector At = Pose.TransformPosition(Pull);
	ArrowNock = At;
	for (int32 End = 0; End < 2; ++End)
	{
		BowLines[End]->SetWorldTransform(GloamBowLocal::Strand(Pose.TransformPosition(BowTips[End]), At, GetComponentScale().Z));
		BowLines[End]->SetVisibility(true);
	}
}
