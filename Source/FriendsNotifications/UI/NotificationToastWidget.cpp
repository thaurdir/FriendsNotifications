#include "UI/NotificationToastWidget.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "TimerManager.h"
#include "Friends/FriendsSubsystem.h"

void UNotificationToastWidget::NativeConstruct()
{
	FriendsSubsystem = GetGameInstance()->GetSubsystem<UFriendsSubsystem>();
	FriendsSubsystem->OnNotificationReceived.AddUObject(this, &UNotificationToastWidget::HandleNotificationReceived);
	HideToast();
	
	Super::NativeConstruct();
}

void UNotificationToastWidget::NativeDestruct()
{
	FriendsSubsystem->OnNotificationReceived.RemoveAll(this);
	
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HideTimerHandle);
	}
	
	Super::NativeDestruct();
}

void UNotificationToastWidget::HandleNotificationReceived(const FNotificationEvent& Notification)
{
	constexpr float ToastSeconds = 4.0f;
	
	MessageText->SetText(FText::FromString(Notification.Text));
	SetVisibility(ESlateVisibility::HitTestInvisible);
	GetWorld()->GetTimerManager().SetTimer(HideTimerHandle, this, &ThisClass::HideToast, ToastSeconds, false);
}

void UNotificationToastWidget::HideToast()
{
	SetVisibility(ESlateVisibility::Collapsed);
}
