#pragma once

#include "CoreMinimal.h"
#include "FriendTypes.generated.h"

USTRUCT(BlueprintType)
struct FFriend
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Friends")
	FString Id;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Friends")
	FString DisplayName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Friends")
	FString Status;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Friends")
	FDateTime LastOnline;
};

USTRUCT(BlueprintType)
struct FFriendsPage
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Friends")
	TArray<FFriend> Friends;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Friends")
	FString NextCursor;
};
