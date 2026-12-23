#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Engine/TimerHandle.h"
#include "NotificationToastWidget.generated.h"

class UTextBlock;
class UFriendsSubsystem;
struct FNotificationEvent;

/** Shows the latest notification for a few seconds. */
UCLASS()
class FRIENDSNOTIFICATIONS_API UNotificationToastWidget : public UUserWidget
{
	GENERATED_BODY()
	
protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> MessageText;

private:
	void HandleNotificationReceived(const FNotificationEvent& Notification);
	void HideToast();

	FTimerHandle HideTimerHandle;
	
	UPROPERTY(Transient)
	TObjectPtr<UFriendsSubsystem> FriendsSubsystem;
};
