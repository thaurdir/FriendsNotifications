#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Friends/FriendTypes.h"
#include "FriendListItem.generated.h"

/** Wraps one friend so a UListView can display it. */
UCLASS(BlueprintType)
class FRIENDSNOTIFICATIONS_API UFriendListItem : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "Friends")
	FFriend Friend;
};