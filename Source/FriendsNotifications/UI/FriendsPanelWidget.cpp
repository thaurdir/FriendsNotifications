#include "UI/FriendsPanelWidget.h"
#include "UI/FriendListItem.h"
#include "Components/ListView.h"
#include "Engine/GameInstance.h"
#include "Friends/FriendsSubsystem.h"

void UFriendsPanelWidget::NativeConstruct()
{
	// NativeConstruct runs every time the widget is removed and re-added, so we need to clear
	// the list items to prevent friends from showing up multiple times.
	FriendsList->ClearListItems();
	
	FriendsSubsystem = GetGameInstance()->GetSubsystem<UFriendsSubsystem>();
	
	// Add an item for each friend it already has.
	HandleFriendsAdded(FriendsSubsystem->GetFriends());
	
	FriendsSubsystem->OnFriendsAdded.AddUObject(this, &ThisClass::HandleFriendsAdded);
	FriendsList->OnListViewScrolled().AddUObject(this, &ThisClass::HandleListScrolled);
	
	// If there are no friends yet, call FetchNextPage()
	if (FriendsList->GetNumItems() == 0)
	{
		FriendsSubsystem->FetchNextPage();
	}
	
	Super::NativeConstruct();
}

void UFriendsPanelWidget::NativeDestruct()
{
	FriendsSubsystem->OnFriendsAdded.RemoveAll(this);
	FriendsList->OnListViewScrolled().RemoveAll(this);
	
	Super::NativeDestruct();
}

void UFriendsPanelWidget::HandleFriendsAdded(const TArray<FFriend>& NewFriends)
{
	TArray<UObject*> NewItems;
	NewItems.Reserve(NewFriends.Num());
	for (const FFriend& Friend : NewFriends)
	{
		UFriendListItem* Item = NewObject<UFriendListItem>(this);
		Item->Friend = Friend;
		NewItems.Add(Item);
	}
	FriendsList->AddItems(NewItems);
}

void UFriendsPanelWidget::HandleListScrolled(float ItemOffset, float DistanceRemaining)
{
	// Fetch the next page when the last visible row is within this many rows of the end
	constexpr int32 PrefetchRows = 5;

	const int32 VisibleRows = FriendsList->GetDisplayedEntryWidgets().Num();
	if (ItemOffset + VisibleRows >= FriendsList->GetNumItems() - PrefetchRows)
	{
		FriendsSubsystem->FetchNextPage();
	}
}
