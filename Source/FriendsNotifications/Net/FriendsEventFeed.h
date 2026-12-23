#pragma once

#include "CoreMinimal.h"
#include "Friends/FriendTypes.h"
#include "Containers/Ticker.h"

class IWebSocket;

DECLARE_DELEGATE_OneParam(FOnPresenceEvent, const FPresenceEvent& /*Event*/);
DECLARE_DELEGATE_OneParam(FOnNotificationEvent, const FNotificationEvent& /*Event*/);
DECLARE_DELEGATE(FOnReconnected);

/** Holds the WebSocket connection and turns its messages into typed events. Holds no friend state. */
class FFriendsEventFeed : public TSharedFromThis<FFriendsEventFeed>
{
public:
	void Connect();
	void Disconnect();
	
	// Called when the connection comes back after a failure, so missed changes can be refetched
	FOnReconnected OnReconnected;

	FOnPresenceEvent OnPresenceEvent;
	FOnNotificationEvent OnNotificationEvent;

private:
	void OpenSocket();
		
	void HandleConnected();
	void HandleConnectionError(const FString& Error);
	void HandleClosed(int32 StatusCode, const FString& Reason, bool bWasClean);
	void HandleMessage(const FString& Message);

	void ScheduleReconnect();
	bool HandleReconnectTimer(float DeltaTime);
	
	TSharedPtr<IWebSocket> Socket;
	bool bWantsConnection = false;
	int32 LastSeq = 0;
	
	int32 ReconnectAttempts = 0;
	FTSTicker::FDelegateHandle ReconnectHandle;
};