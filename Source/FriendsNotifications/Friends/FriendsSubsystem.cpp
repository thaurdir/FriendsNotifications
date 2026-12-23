#include "Friends/FriendsSubsystem.h"
#include "FriendsLog.h"
#include "Net/FriendsApiClient.h"
#include "Net/FriendsEventFeed.h"

DEFINE_LOG_CATEGORY(LogFriends);

void UFriendsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	ApiClient = MakeShared<FFriendsApiClient>();
	FriendsEventFeed = MakeShared<FFriendsEventFeed>();
	
	FriendsEventFeed->OnPresenceEvent.BindUObject(this, &UFriendsSubsystem::OnPresenceEventReceived);
	FriendsEventFeed->OnNotificationEvent.BindUObject(this, &UFriendsSubsystem::OnNotificationEventReceived);
	FriendsEventFeed->OnReconnected.BindUObject(this, &UFriendsSubsystem::OnEventFeedReconnected);
	FriendsEventFeed->Connect();
}

void UFriendsSubsystem::Deinitialize()
{
	FriendsEventFeed->Disconnect();
	Super::Deinitialize();
}

void UFriendsSubsystem::FetchNextPage()
{
	if (bRequestInFlight)
	{
		UE_LOG(LogFriends, Verbose, TEXT("FetchNextPage request is already in flight. Skipping FetchNextPage request."));
		return;
	}
	
	if (!bHasMorePages)
	{
		UE_LOG(LogFriends, Verbose, TEXT("There are no more pages. Skipping FetchNextPage request."));
		return;
	}
	
	bRequestInFlight = true;
	ApiClient->FetchFriendsPage(NextCursor, FOnFriendsPageFetched::CreateUObject(this, &UFriendsSubsystem::OnFetchNextPageResponseReceived));
}

void UFriendsSubsystem::RefreshStalePages()
{
	// A loaded page is considered to be a "hit" if it is younger than the time-to-live const
	constexpr double TimeToLive = 30;
	int32 Hits = 0;
	int32 Misses = 0;
	
	for (int32 Index = 0; Index < LoadedPages.Num(); Index++)
	{
		if (!LoadedPages[Index].bRefreshing && FPlatformTime::Seconds() - LoadedPages[Index].FetchedAt > TimeToLive)
		{
			Misses++;
			LoadedPages[Index].bRefreshing = true;
			ApiClient->FetchFriendsPage(LoadedPages[Index].Cursor, FOnFriendsPageFetched::CreateUObject(this, &UFriendsSubsystem::OnRefreshPageResponseReceived, Index));
		}
		else
		{
			Hits++;
		}
	}
	
	UE_LOG(LogFriends, Log, TEXT("Page cache: %d pages, %d fresh, %d refreshing."),
		LoadedPages.Num(), Hits, Misses);
}

void UFriendsSubsystem::OnFetchNextPageResponseReceived(bool bSuccess, const FFriendsPage& Page)
{
	bRequestInFlight = false;
	
	if (bSuccess)
	{
		FLoadedPage LoadedPage{
			.Cursor = NextCursor,
			.FetchedAt = FPlatformTime::Seconds(),
			.bRefreshing = false
		};
		
		LoadedPages.Add(LoadedPage);
		
		Friends.Append(Page.Friends);
		NextCursor = Page.NextCursor;
		bHasMorePages = !NextCursor.IsEmpty();

		UE_LOG(LogFriends, Log, TEXT("Fetched %d friends (%d total), more pages: %s"),
			Page.Friends.Num(), Friends.Num(), bHasMorePages ? TEXT("yes") : TEXT("no"));
				
		OnFriendsAdded.Broadcast(Page.Friends);
	}
}

void UFriendsSubsystem::OnRefreshPageResponseReceived(bool bSuccess, const FFriendsPage& Page, int32 PageIndex)
{
	LoadedPages[PageIndex].bRefreshing = false;
	
	if (bSuccess)
	{
		LoadedPages[PageIndex].FetchedAt = FPlatformTime::Seconds();
		
		for (const FFriend& UpdatedFriend : Page.Friends)
		{
			FFriend* ExistingFriend = Friends.FindByPredicate([&UpdatedFriend](const FFriend& Friend)
			{
				return Friend.Id == UpdatedFriend.Id;
			});

			if (ExistingFriend)
			{
				*ExistingFriend = UpdatedFriend;
			}
		}
		
		OnFriendsUpdated.Broadcast(Page.Friends);
	}
	else
	{
		UE_LOG(LogFriends, Verbose, TEXT("Unable to refresh page."));
	}
}

void UFriendsSubsystem::OnPresenceEventReceived(const FPresenceEvent& Event)
{
	FFriend* ExistingFriend = Friends.FindByPredicate([&Event](const FFriend& Friend)
	{
		return Friend.Id == Event.FriendId;
	});

	if (!ExistingFriend)
	{
		// Not loaded yet. Their page will have the right status when it's fetched.
		UE_LOG(LogFriends, Verbose, TEXT("Presence event received: %s isn't loaded, skipping."), *Event.FriendId);
		return;
	}

	ExistingFriend->Status = Event.Status;
	ExistingFriend->LastOnline = Event.LastOnline;

	UE_LOG(LogFriends, Log, TEXT("Presence event received: %s is %s"), *ExistingFriend->DisplayName, *ExistingFriend->Status);

	OnFriendsUpdated.Broadcast({ *ExistingFriend });
}

void UFriendsSubsystem::OnNotificationEventReceived(const FNotificationEvent& Event)
{
	UE_LOG(LogFriends, Log, TEXT("Notification event received. Text: %s"), *Event.Text);
	OnNotificationReceived.Broadcast(Event);
}

void UFriendsSubsystem::OnEventFeedReconnected()
{
	if (Friends.IsEmpty())
	{
		FetchNextPage();
	}
	else
	{
		for (FLoadedPage& LoadedPage : LoadedPages)
		{
			LoadedPage.FetchedAt = 0.0;
		}
		
		RefreshStalePages();
	}
}
