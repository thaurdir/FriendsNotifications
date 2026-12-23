#include "UI/FriendRowWidget.h"

#include "FriendsLog.h"
#include "UI/FriendListItem.h"

void UFriendRowWidget::SetFriend(const FFriend& Friend)
{
	NameText->SetText(FText::FromString(Friend.DisplayName));
	StatusText->SetText(FText::FromString(Friend.Status));
}

void UFriendRowWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	if(UFriendListItem* FriendListItem = Cast<UFriendListItem>(ListItemObject))
	{
		SetFriend(FriendListItem->Friend);
	}
	else
	{
		UE_LOG(LogFriends, Error, TEXT("Failed to initialize FriendRowWidget. Unable to cast ListItemObject to FriendListItem."));
	}
	
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
}
