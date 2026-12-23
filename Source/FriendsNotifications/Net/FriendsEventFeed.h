#pragma once

#include "CoreMinimal.h"
#include "Friends/FriendTypes.h"

class IWebSocket;

DECLARE_DELEGATE_OneParam(FOnPresenceEvent, const FPresenceEvent& /*Event*/);
DECLARE_DELEGATE_OneParam(FOnNotificationEvent, const FNotificationEvent& /*Event*/);

/** Holds the WebSocket connection and turns its messages into typed events. Holds no friend state. */
class FFriendsEventFeed : public TSharedFromThis<FFriendsEventFeed>
{
public:
	void Connect();
	void Disconnect();

	FOnPresenceEvent OnPresenceEvent;
	FOnNotificationEvent OnNotificationEvent;

private:
	void HandleConnected();
	void HandleConnectionError(const FString& Error);
	void HandleClosed(int32 StatusCode, const FString& Reason, bool bWasClean);
	void HandleMessage(const FString& Message);

	TSharedPtr<IWebSocket> Socket;
};