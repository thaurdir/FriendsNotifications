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

USTRUCT(BlueprintType)
struct FPresenceEvent
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Friends")
	int32 Seq = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Friends")
	FString FriendId;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Friends")
	FString Status;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Friends")
	FDateTime LastOnline;
};

USTRUCT(BlueprintType)
struct FNotificationEvent
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Friends")
	int32 Seq = 0;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Friends")
	FString Id;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Friends")
	FString Kind;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Friends")
	FString FriendId;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Friends")
	FString Text;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Friends")
	FDateTime Time;
};
