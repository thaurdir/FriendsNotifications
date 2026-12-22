#include "Friends/FriendsSubsystem.h"

#include "FriendsLog.h"
#include "Net/FriendsApiClient.h"

DEFINE_LOG_CATEGORY(LogFriends);

void UFriendsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	ApiClient = MakeShared<FFriendsApiClient>();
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

void UFriendsSubsystem::OnFetchNextPageResponseReceived(bool bSuccess, const FFriendsPage& Page)
{
	bRequestInFlight = false;
	
	if (bSuccess)
	{
		Friends.Append(Page.Friends);
		NextCursor = Page.NextCursor;
		bHasMorePages = !NextCursor.IsEmpty();

		UE_LOG(LogFriends, Log, TEXT("Fetched %d friends (%d total), more pages: %s"),
			Page.Friends.Num(), Friends.Num(), bHasMorePages ? TEXT("yes") : TEXT("no"));
				
		OnFriendsAdded.Broadcast(Page.Friends);
	}
}
