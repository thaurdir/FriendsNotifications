#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "Friends/FriendTypes.h"
#include "FriendRowWidget.generated.h"

/** One row in the friends list. The list view reuses rows, so everything shown comes from the current item. */
UCLASS()
class FRIENDSNOTIFICATIONS_API UFriendRowWidget : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()
	
public:
	// Shows this friend's details in the row
	void SetFriend(const FFriend& Friend);
	
protected:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> StatusText;
	
};
