#include "UI/FriendRowWidget.h"

#include "FriendsLog.h"
#include "UI/FriendListItem.h"

void UFriendRowWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	if(UFriendListItem* FriendListItem = Cast<UFriendListItem>(ListItemObject))
	{
		NameText->SetText(FText::FromString(FriendListItem->Friend.DisplayName));
		StatusText->SetText(FText::FromString(FriendListItem->Friend.Status));	
	}
	else
	{
		UE_LOG(LogFriends, Error, TEXT("Failed to initialize FriendRowWidget. Unable to cast ListItemObject to FriendListItem."));
	}
	
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
}
