#pragma once

#include "CoreMinimal.h"
#include "Interfaces/IHttpRequest.h"
#include "Friends/FriendTypes.h"

// Page is empty when bSuccess is false
DECLARE_DELEGATE_TwoParams(FOnFriendsPageFetched, bool /*bSuccess*/, const FFriendsPage& /*Page*/);

/** Sends requests to the friends service and parses its responses. Holds no friend state. */
class FFriendsApiClient : public TSharedFromThis<FFriendsApiClient>
{
public:
	void FetchFriendsPage(const FString& Cursor, FOnFriendsPageFetched OnComplete);

private:
	void HandleFriendsPageResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful, FOnFriendsPageFetched OnComplete);
};