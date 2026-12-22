#include "Friends/FriendsSubsystem.h"

#include "FriendsLog.h"
#include "HttpModule.h"
#include "JsonObjectConverter.h"
#include "PlatformHttp.h"
#include "Interfaces/IHttpResponse.h"

DEFINE_LOG_CATEGORY(LogFriends);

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
	
	// Create the request
	FHttpRequestRef FetchNextPageRequest = FHttpModule::Get().CreateRequest();

	// Configure URL and Verb
	// TODO: Move the host URL to a settings class instead of hardcoding it here
	FString Url = TEXT("http://127.0.0.1:8765/friends?limit=25");
	if (!NextCursor.IsEmpty())
	{
		Url += TEXT("&cursor=") + FPlatformHttp::UrlEncode(NextCursor);
	}
	FetchNextPageRequest->SetURL(Url);
	FetchNextPageRequest->SetVerb(TEXT("GET"));

	FetchNextPageRequest->OnProcessRequestComplete().BindUObject(this, &UFriendsSubsystem::OnFetchNextPageResponseReceived);
	bRequestInFlight = true;
	
	FetchNextPageRequest->ProcessRequest();
}

void UFriendsSubsystem::OnFetchNextPageResponseReceived(FHttpRequestPtr Request, FHttpResponsePtr Response,	bool bWasSuccessful)
{
	bRequestInFlight = false;
	
	if (bWasSuccessful && Response.IsValid())
	{
		int32 ResponseCode = Response->GetResponseCode();
		UE_LOG(LogFriends, Verbose, TEXT("FetchNextPage response code: %d"), ResponseCode);
		if (EHttpResponseCodes::IsOk(ResponseCode))
		{
			FString ResponseBody = Response->GetContentAsString();
			
			FFriendsPage OutFriendsPage;
			FText OutFailReason;
			
			bool bSuccess = FJsonObjectConverter::JsonObjectStringToUStruct<FFriendsPage>(
				ResponseBody, 
				&OutFriendsPage, 
				0, 
				0, 
				false,
				&OutFailReason
			);

			if (bSuccess)
			{
				Friends.Append(OutFriendsPage.Friends);
				NextCursor = OutFriendsPage.NextCursor;
				bHasMorePages = !NextCursor.IsEmpty();

				UE_LOG(LogFriends, Log, TEXT("Fetched %d friends (%d total), more pages: %s"),
					OutFriendsPage.Friends.Num(), Friends.Num(), bHasMorePages ? TEXT("yes") : TEXT("no"));
				
				OnFriendsAdded.Broadcast(OutFriendsPage.Friends);
			}
			else
			{
				UE_LOG(LogFriends, Error, TEXT("Failed to parse FFriendsPage from FetchNextPage request. Error: %s"), *OutFailReason.ToString());
			}
		}
		else
		{
			UE_LOG(LogFriends, Error, TEXT("FetchNextPage responded with an invalid response code."));
		}
	}
	else
	{
		UE_LOG(LogFriends, Error, TEXT("FetchNextPage HTTP Request failed. Error: %s"), LexToString(Request->GetFailureReason()));
	}
}
