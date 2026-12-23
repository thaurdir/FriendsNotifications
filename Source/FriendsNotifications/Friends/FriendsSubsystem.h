#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Friends/FriendTypes.h"
#include "FriendsSubsystem.generated.h"

class FFriendsApiClient;
class FFriendsEventFeed;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnFriendsAdded, const TArray<FFriend>& /*NewFriends*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnFriendsUpdated, const TArray<FFriend>& /*UpdatedFriends*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnNotificationReceived, const FNotificationEvent& /*Event*/);

/** When a loaded page was last fetched, and the cursor to fetch it again. */
struct FLoadedPage
{
	FString Cursor; // empty for the first page
	double FetchedAt = 0.0;
	bool bRefreshing = false;
};

/** Owns the player's friend list and fetches it a page at a time from the friends service. */
UCLASS()
class FRIENDSNOTIFICATIONS_API UFriendsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	UFUNCTION(BlueprintCallable, Category = "Friends")
	void FetchNextPage();
	
	// Broadcast after each page loads, with only the newly added friends
	FOnFriendsAdded OnFriendsAdded;
	
	// Refetches loaded pages older than the time-to-live. Current data stays visible meanwhile.
	UFUNCTION(BlueprintCallable, Category = "Friends")
	void RefreshStalePages();

	// Broadcast after a loaded page is refreshed, with that page's friends
	FOnFriendsUpdated OnFriendsUpdated;
	
	// Broadcast after receiving a notification
	FOnNotificationReceived OnNotificationReceived;
	
	UFUNCTION(BlueprintCallable, Category = "Friends")
	const TArray<FFriend>& GetFriends() const { return Friends; }
	
private:
	void OnFetchNextPageResponseReceived(bool bSuccess, const FFriendsPage& Page);
	void OnRefreshPageResponseReceived(bool bSuccess, const FFriendsPage& Page, int32 PageIndex);
	void OnPresenceEventReceived(const FPresenceEvent& Event);
	void OnNotificationEventReceived(const FNotificationEvent& Event);
	void OnEventFeedReconnected();
	
	TSharedPtr<FFriendsApiClient> ApiClient;
	TSharedPtr<FFriendsEventFeed> FriendsEventFeed;
	
	TArray<FFriend> Friends;
	TArray<FLoadedPage> LoadedPages;
	
	FString NextCursor;
	bool bRequestInFlight = false;
	bool bHasMorePages = true;
};
