#include "RTSCameraPawn.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "NavigationInvokerComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "TerrainGround.h"

ARTSCameraPawn::ARTSCameraPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(false);

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(Root);
	SpringArm->TargetArmLength = 2400.f;
	SpringArm->SetRelativeRotation(FRotator(-55.f, 0.f, 0.f));
	SpringArm->bDoCollisionTest = false;
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 8.f;
	SpringArm->bUsePawnControlRotation = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm);

	Movement = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("Movement"));
	Movement->MaxSpeed = 4000.f;
	Movement->Acceleration = 8000.f;
	Movement->Deceleration = 8000.f;

	NavInvoker = CreateDefaultSubobject<UNavigationInvokerComponent>(TEXT("NavInvoker"));
	NavInvoker->SetGenerationRadii(9000.f, 12000.f);

	bUseControllerRotationYaw = false;
}

void ARTSCameraPawn::BeginPlay()
{
	Super::BeginPlay();
	TargetArmLength = SpringArm->TargetArmLength;
}

void ARTSCameraPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float ZoomScale = FMath::Clamp(SpringArm->TargetArmLength / 2400.f, 0.28f, 1.35f);
	if (!PendingMove.IsNearlyZero())
	{
		const FRotator YawRot(0.f, GetActorRotation().Yaw, 0.f);
		const FVector Forward = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
		const FVector Right = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
		const FVector Delta = (Forward * PendingMove.Y + Right * PendingMove.X) * PanSpeed * ZoomScale * DeltaSeconds;
		AddActorWorldOffset(Delta, false);
		PendingMove = FVector2D::ZeroVector;
	}

	ApplyEdgePan(DeltaSeconds);

	SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, TargetArmLength, DeltaSeconds, 8.f);
	const float ZoomAlpha = FMath::Clamp((SpringArm->TargetArmLength - MinArmLength) / FMath::Max(1.f, MaxArmLength - MinArmLength), 0.f, 1.f);
	const float Pitch = FMath::Lerp(-28.f, -58.f, ZoomAlpha);
	SpringArm->SetRelativeRotation(FRotator(Pitch, 0.f, 0.f));
	ClampToMap();
}

void ARTSCameraPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

void ARTSCameraPawn::AddCameraMove(const FVector2D& Axis)
{
	PendingMove += Axis;
}

void ARTSCameraPawn::AddZoom(float Axis)
{
	TargetArmLength = FMath::Clamp(TargetArmLength - Axis * ZoomSpeed, MinArmLength, MaxArmLength);
}

void ARTSCameraPawn::AddYaw(float Axis)
{
	AddActorWorldRotation(FRotator(0.f, Axis * RotateSpeed * GetWorld()->GetDeltaSeconds(), 0.f));
}

void ARTSCameraPawn::FocusOn(const FVector& WorldLocation)
{
	SetActorLocation(HoldTheLineTerrain::SnapToGround(GetWorld(), WorldLocation, 0.f));
}

void ARTSCameraPawn::ApplyEdgePan(float DeltaSeconds)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return;
	}

	float MouseX = 0.f;
	float MouseY = 0.f;
	if (!PC->GetMousePosition(MouseX, MouseY))
	{
		return;
	}

	int32 SizeX = 0;
	int32 SizeY = 0;
	PC->GetViewportSize(SizeX, SizeY);
	if (SizeX <= 0 || SizeY <= 0)
	{
		return;
	}

	const float Edge = 18.f;
	FVector2D EdgeAxis = FVector2D::ZeroVector;
	if (MouseX <= Edge) EdgeAxis.X -= 1.f;
	if (MouseX >= SizeX - Edge) EdgeAxis.X += 1.f;
	if (MouseY <= Edge) EdgeAxis.Y += 1.f;
	if (MouseY >= SizeY - Edge) EdgeAxis.Y -= 1.f;

	if (!EdgeAxis.IsNearlyZero())
	{
		const FRotator YawRot(0.f, GetActorRotation().Yaw, 0.f);
		const FVector Forward = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
		const FVector Right = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
		const float ZoomScale = FMath::Clamp(SpringArm->TargetArmLength / 2400.f, 0.28f, 1.35f);
		AddActorWorldOffset((Forward * EdgeAxis.Y + Right * EdgeAxis.X) * EdgePanSpeed * ZoomScale * DeltaSeconds, false);
	}
}

void ARTSCameraPawn::ClampToMap()
{
	FVector Location = GetActorLocation();
	Location.X = FMath::Clamp(Location.X, -HoldTheLineTerrain::CameraLimit, HoldTheLineTerrain::CameraLimit);
	Location.Y = FMath::Clamp(Location.Y, -HoldTheLineTerrain::CameraLimit, HoldTheLineTerrain::CameraLimit);
	Location.Z = HoldTheLineTerrain::GetGroundHeight(GetWorld(), Location.X, Location.Y);
	SetActorLocation(Location);
}
