#include "Net/FriendsApiClient.h"

#include "FriendsLog.h"
#include "HttpModule.h"
#include "JsonObjectConverter.h"
#include "PlatformHttp.h"
#include "Interfaces/IHttpResponse.h"

void FFriendsApiClient::FetchFriendsPage(const FString& Cursor, FOnFriendsPageFetched OnComplete)
{
	// Create the request
	FHttpRequestRef Request = FHttpModule::Get().CreateRequest();

	// Configure URL and Verb
	// TODO: Move the host URL to a settings class instead of hardcoding it here
	FString Url = TEXT("http://127.0.0.1:8765/friends?limit=25");
	if (!Cursor.IsEmpty())
	{
		Url += TEXT("&cursor=") + FPlatformHttp::UrlEncode(Cursor);
	}
	Request->SetURL(Url);
	Request->SetVerb(TEXT("GET"));
	Request->OnProcessRequestComplete().BindSP(this, &FFriendsApiClient::HandleFriendsPageResponse, OnComplete);
	
	Request->ProcessRequest();
}

void FFriendsApiClient::HandleFriendsPageResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful, FOnFriendsPageFetched OnComplete)
{
	FFriendsPage OutFriendsPage;
	
	if (bWasSuccessful && Response.IsValid())
	{
		int32 ResponseCode = Response->GetResponseCode();
		UE_LOG(LogFriends, Verbose, TEXT("FetchNextPage response code: %d"), ResponseCode);
		if (EHttpResponseCodes::IsOk(ResponseCode))
		{
			FString ResponseBody = Response->GetContentAsString();
			FText OutFailReason;
			
			bool bSuccess = FJsonObjectConverter::JsonObjectStringToUStruct<FFriendsPage>(
				ResponseBody, 
				&OutFriendsPage, 
				0, 
				0, 
				false,
				&OutFailReason
			);

			if (!bSuccess)
			{
				OutFriendsPage = FFriendsPage();
				UE_LOG(LogFriends, Error, TEXT("Failed to parse FFriendsPage from FetchNextPage request. Error: %s"), *OutFailReason.ToString());
			}
			
			OnComplete.ExecuteIfBound(bSuccess, OutFriendsPage);
		}
		else
		{
			UE_LOG(LogFriends, Error, TEXT("Friends page request failed with response code %d."), ResponseCode);
			OnComplete.ExecuteIfBound(false, OutFriendsPage);
		}
	}
	else
	{
		UE_LOG(LogFriends, Error, TEXT("FetchNextPage HTTP Request failed. Error: %s"), LexToString(Request->GetFailureReason()));
		OnComplete.ExecuteIfBound(false, OutFriendsPage);
	}
}
