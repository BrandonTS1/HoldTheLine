#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "RTSCameraPawn.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UNavigationInvokerComponent;
class UFloatingPawnMovement;

UCLASS()
class HOLDTHELINE_API ARTSCameraPawn : public APawn
{
	GENERATED_BODY()

public:
	ARTSCameraPawn();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void AddCameraMove(const FVector2D& Axis);
	void AddZoom(float Axis);
	void AddYaw(float Axis);
	void FocusOn(const FVector& WorldLocation);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UNavigationInvokerComponent> NavInvoker;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UFloatingPawnMovement> Movement;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float PanSpeed = 2200.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float EdgePanSpeed = 1800.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float ZoomSpeed = 240.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float MinArmLength = 280.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float MaxArmLength = 4600.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float RotateSpeed = 80.f;

	FVector2D PendingMove = FVector2D::ZeroVector;
	float TargetArmLength = 2400.f;

	void ApplyEdgePan(float DeltaSeconds);
	void ClampToMap();
};
