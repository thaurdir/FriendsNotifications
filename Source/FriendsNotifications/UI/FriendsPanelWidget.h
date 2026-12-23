#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FriendsPanelWidget.generated.h"

class UFriendListItem;
class UListView;
class UFriendsSubsystem;
struct FFriend;

/** Shows the friends list and loads more pages as the player scrolls. */
UCLASS()
class FRIENDSNOTIFICATIONS_API UFriendsPanelWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UListView> FriendsList;

private:
	void HandleFriendsAdded(const TArray<FFriend>& NewFriends);
	void HandleListScrolled(float ItemOffset, float DistanceRemaining);
	void HandleFriendsUpdated(const TArray<FFriend>& UpdatedFriends);
	
	UPROPERTY(Transient)
	TObjectPtr<UFriendsSubsystem> FriendsSubsystem;
	
	// Finds a friend's list item by id
	UPROPERTY(Transient)
	TMap<FString, TObjectPtr<UFriendListItem>> ItemsById;
};
