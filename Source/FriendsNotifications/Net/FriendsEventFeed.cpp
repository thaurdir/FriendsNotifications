#include "Net/FriendsEventFeed.h"
#include "FriendsLog.h"
#include "WebSocketsModule.h"
#include "IWebSocket.h"
#include "JsonObjectConverter.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	template <typename EventType>
	bool ParseEvent(const TSharedRef<FJsonObject>& JsonObject, EventType& OutEvent)
	{
		FText FailReason;
		if (!FJsonObjectConverter::JsonObjectToUStruct(JsonObject, &OutEvent, 0, 0, false, &FailReason))
		{
			UE_LOG(LogFriends, Error, TEXT("Failed to parse %s. Error: %s"), *EventType::StaticStruct()->GetName(), *FailReason.ToString());
			return false;
		}
		return true;
	}
}

void FFriendsEventFeed::Connect()
{
	bWantsConnection = true;
	OpenSocket();
}

void FFriendsEventFeed::Disconnect()
{
	bWantsConnection = false;
	FTSTicker::RemoveTicker(ReconnectHandle);
	
	if (Socket.IsValid())
	{
		Socket->Close();
		Socket.Reset();
	}
}

void FFriendsEventFeed::OpenSocket()
{
	Socket = FWebSocketsModule::Get().CreateWebSocket(TEXT("ws://127.0.0.1:8765/events"));

	Socket->OnConnected().AddSP(this, &FFriendsEventFeed::HandleConnected);
	Socket->OnConnectionError().AddSP(this, &FFriendsEventFeed::HandleConnectionError);
	Socket->OnClosed().AddSP(this, &FFriendsEventFeed::HandleClosed);
	Socket->OnMessage().AddSP(this, &FFriendsEventFeed::HandleMessage);
	
	Socket->Connect();
}

void FFriendsEventFeed::HandleConnected()
{
	UE_LOG(LogFriends, Log, TEXT("Event feed connected."));
	if (ReconnectAttempts > 0)
	{
		ReconnectAttempts = 0;
		OnReconnected.ExecuteIfBound();
	}
}

void FFriendsEventFeed::HandleConnectionError(const FString& Error)
{
	UE_LOG(LogFriends, Error, TEXT("Event feed failed to connect. Error: %s"), *Error);
	ScheduleReconnect();
}

void FFriendsEventFeed::HandleClosed(int32 StatusCode, const FString& Reason, bool bWasClean)
{
	UE_LOG(LogFriends, Log, TEXT("Event feed closed. Code: %d, reason: %s, clean: %s"), StatusCode, *Reason, bWasClean ? TEXT("yes") : TEXT("no"));
	ScheduleReconnect();
}

void FFriendsEventFeed::HandleMessage(const FString& Message)
{
	TSharedPtr<FJsonObject> JsonObject;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Message), JsonObject) || !JsonObject.IsValid())
	{
		UE_LOG(LogFriends, Error, TEXT("Event feed failed to parse message from socket."));
		return;
	}
	
	int32 Seq = 0;
	if (JsonObject->TryGetNumberField(TEXT("seq"), Seq))
	{
		if (LastSeq > 0 && Seq > LastSeq + 1)
		{
			UE_LOG(LogFriends, Log, TEXT("Event feed missed %d events."), Seq - LastSeq - 1);
		}
		LastSeq = Seq;
	}

	FString Type;
	JsonObject->TryGetStringField(TEXT("type"), Type);
	
	if (Type == TEXT("presence"))
	{
		FPresenceEvent PresenceEvent;		
		if (ParseEvent(JsonObject.ToSharedRef(), PresenceEvent))
		{
			OnPresenceEvent.ExecuteIfBound(PresenceEvent);
		}
	}
	else if (Type == TEXT("notification"))
	{
		FNotificationEvent NotificationEvent;
		if (ParseEvent(JsonObject.ToSharedRef(), NotificationEvent))
		{
			OnNotificationEvent.ExecuteIfBound(NotificationEvent);
		}
	}
	else
	{
		UE_LOG(LogFriends, Verbose, TEXT("Event feed received unknown message type: %s"), *Type);
	}
}

void FFriendsEventFeed::ScheduleReconnect()
{
	if (!bWantsConnection)
	{
		return;
	}

	constexpr float BaseDelay = 1.0f;
	constexpr float MaxDelay = 30.0f;

	// 1, 2, 4, 8... seconds, up to the cap
	const float Backoff = FMath::Min(BaseDelay * FMath::Pow(2.0f, ReconnectAttempts), MaxDelay);

	// Wait between half and all of that, so clients don't all return at once
	const float Delay = FMath::FRandRange(Backoff * 0.5f, Backoff);
	ReconnectAttempts++;

	UE_LOG(LogFriends, Log, TEXT("Event feed reconnecting in %.1f seconds (attempt %d)."), Delay, ReconnectAttempts);
	ReconnectHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateSP(this, &FFriendsEventFeed::HandleReconnectTimer), Delay);
}

bool FFriendsEventFeed::HandleReconnectTimer(float DeltaTime)
{
	OpenSocket();
	return false;
}
