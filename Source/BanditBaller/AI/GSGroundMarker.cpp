// BanditBaller

#include "GSGroundMarker.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AGSGroundMarker::AGSGroundMarker()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false; // TODO(co-op): show it on every machine

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	// Placeholder look (Blender: Props.blend; colours are M_LowPoly instances).
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RingMesh(TEXT("/Game/Art/Placeholders/Props/SM_GroundRing.SM_GroundRing"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DiscMesh(TEXT("/Game/Art/Placeholders/Props/SM_GroundDisc.SM_GroundDisc"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RingMaterial(TEXT("/Game/Art/Placeholders/Materials/MI_GroundMarker_Ring.MI_GroundMarker_Ring"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FillMaterial(TEXT("/Game/Art/Placeholders/Materials/MI_GroundMarker_Fill.MI_GroundMarker_Fill"));

	auto MakePart = [this, Root](const TCHAR* Name, UStaticMesh* Mesh, UMaterialInterface* Material)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Root);
		Part->SetStaticMesh(Mesh);
		if (Material)
		{
			Part->SetMaterial(0, Material);
		}
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetGenerateOverlapEvents(false);
		Part->SetCastShadow(false);
		Part->SetCanEverAffectNavigation(false);
		return Part;
	};
	Ring = MakePart(TEXT("Ring"), RingMesh.Object, RingMaterial.Object);
	Fill = MakePart(TEXT("Fill"), DiscMesh.Object, FillMaterial.Object);
}

AGSGroundMarker* AGSGroundMarker::SpawnMarker(UWorld* World, const FVector& Location, float Radius, float Duration)
{
	if (!World)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGSGroundMarker* Marker = World->SpawnActor<AGSGroundMarker>(AGSGroundMarker::StaticClass(), Location, FRotator::ZeroRotator, Params);
	if (Marker)
	{
		Marker->Start(Radius, Duration);
	}
	return Marker;
}

void AGSGroundMarker::Start(float InRadius, float InDuration)
{
	Radius = FMath::Max(InRadius, 1.f);
	Duration = FMath::Max(InDuration, 0.01f);
	Age = 0.f;
	Ring->SetRelativeLocation(FVector(0.f, 0.f, RingHeight));
	Fill->SetRelativeLocation(FVector(0.f, 0.f, FillHeight));
	SetLifeSpan(Duration + LingerTime);
	ApplyScale();
}

void AGSGroundMarker::Finish()
{
	Destroy();
}

float AGSGroundMarker::GetFill() const
{
	return FMath::Clamp(Age / Duration, 0.f, 1.f);
}

void AGSGroundMarker::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds; // world time: the pause holds it, like the attack it warns about
	ApplyScale();
}

void AGSGroundMarker::ApplyScale()
{
	// The meshes are 1 m (100 cm) in radius.
	const float RingScale = Radius / 100.f;
	Ring->SetRelativeScale3D(FVector(RingScale, RingScale, 1.f));
	const float FillScale = RingScale * FMath::Lerp(FillStart, 1.f, GetFill());
	Fill->SetRelativeScale3D(FVector(FillScale, FillScale, 1.f));
}
