#include "Net/FriendsEventFeed.h"
#include "FriendsLog.h"
#include "WebSocketsModule.h"
#include "IWebSocket.h"
#include "JsonObjectConverter.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

void FFriendsEventFeed::Connect()
{
	Socket = FWebSocketsModule::Get().CreateWebSocket(TEXT("ws://127.0.0.1:8765/events"));

	Socket->OnConnected().AddSP(this, &FFriendsEventFeed::HandleConnected);
	Socket->OnConnectionError().AddSP(this, &FFriendsEventFeed::HandleConnectionError);
	Socket->OnClosed().AddSP(this, &FFriendsEventFeed::HandleClosed);
	Socket->OnMessage().AddSP(this, &FFriendsEventFeed::HandleMessage);
	
	Socket->Connect();
}

void FFriendsEventFeed::Disconnect()
{
	if (Socket.IsValid())
	{
		Socket->Close();
		Socket.Reset();
	}
}

void FFriendsEventFeed::HandleConnected()
{
	UE_LOG(LogFriends, Log, TEXT("Event feed connected."));
}

void FFriendsEventFeed::HandleConnectionError(const FString& Error)
{
	UE_LOG(LogFriends, Error, TEXT("Event feed failed to connect. Error: %s"), *Error);
}

void FFriendsEventFeed::HandleClosed(int32 StatusCode, const FString& Reason, bool bWasClean)
{
	UE_LOG(LogFriends, Log, TEXT("Event feed closed. Code: %d, reason: %s, clean: %s"), StatusCode, *Reason, bWasClean ? TEXT("yes") : TEXT("no"));
}

void FFriendsEventFeed::HandleMessage(const FString& Message)
{
	TSharedPtr<FJsonObject> JsonObject;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Message), JsonObject) || !JsonObject.IsValid())
	{
		UE_LOG(LogFriends, Error, TEXT("Event feed failed to parse message from socket."));
		return;
	}

	FString Type;
	JsonObject->TryGetStringField(TEXT("type"), Type);
	
	if (Type == TEXT("presence"))
	{
		FPresenceEvent PresenceEvent;
		FText OutFailReason;
		
		bool bSuccess = FJsonObjectConverter::JsonObjectToUStruct<FPresenceEvent>(
			JsonObject.ToSharedRef(),
			&PresenceEvent,
			0,
			0,
			false,
			&OutFailReason
		);

		if (!bSuccess)
		{
			UE_LOG(LogFriends, Error, TEXT("Event feed failed to parse FPresenceEvent from presence message. Error: %s"), *OutFailReason.ToString());
			return;
		}
		
		OnPresenceEvent.ExecuteIfBound(PresenceEvent);
	}
	else
	{
		UE_LOG(LogFriends, Verbose, TEXT("Event feed received unknown message type: %s"), *Type);
	}
}
