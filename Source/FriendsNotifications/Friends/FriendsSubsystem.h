#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Friends/FriendTypes.h"
#include "FriendsSubsystem.generated.h"

class FFriendsApiClient;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnFriendsAdded, const TArray<FFriend>& /*NewFriends*/);

/** Owns the player's friend list and fetches it a page at a time from the friends service. */
UCLASS()
class FRIENDSNOTIFICATIONS_API UFriendsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	
	UFUNCTION(BlueprintCallable, Category = "Friends")
	void FetchNextPage();
	
	// Broadcast after each page loads, with only the newly added friends
	FOnFriendsAdded OnFriendsAdded;
	
	UFUNCTION(BlueprintCallable, Category = "Friends")
	const TArray<FFriend>& GetFriends() const { return Friends; }
	
private:
	void OnFetchNextPageResponseReceived(bool bSuccess, const FFriendsPage& Page);
	
	TSharedPtr<FFriendsApiClient> ApiClient;
	
	TArray<FFriend> Friends;
	FString NextCursor;
	bool bRequestInFlight = false;
	bool bHasMorePages = true;
};
