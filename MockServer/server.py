"""Mock friends and notifications server for the Unreal client.

One aiohttp process serves REST and WebSockets on http://127.0.0.1:8765. All data is in memory
and regenerated on every start (with a fixed seed, so the friend list is the same each run).

  GET  /friends?cursor=<c>&limit=<n>  a page of friends, sorted by id, plus nextCursor
  POST /party/invite                  {"friendId": "..."}; rejected about 20% of the time
  WS   /events                        presence changes and notifications every 2-5 seconds
  GET  /debug?latencyMs=&failureRate= read or change the fault injection settings
  POST /debug/drop                    close every open WebSocket connection
"""
import asyncio, base64, json, random
from datetime import datetime, timedelta, timezone
from aiohttp import web, WSCloseCode

HOST, PORT = "127.0.0.1", 8765
rng = random.Random(42)
debug = {"latencyMs": 0, "failureRate": 0.0}  # applied to every route except /debug
sockets: set[web.WebSocketResponse] = set()
seq = 0  # increases with every pushed event, so a client can notice it missed some


def iso(t: datetime) -> str:
    return t.strftime("%Y-%m-%dT%H:%M:%SZ")


def make_friends(count=200):
    adjectives = ["Swift", "Quiet", "Brave", "Lucky", "Fuzzy", "Clever", "Sneaky", "Mighty", "Cosmic", "Pixel"]
    animals = ["Otter", "Falcon", "Panda", "Fox", "Badger", "Koala", "Lynx", "Gecko", "Moose", "Raven"]
    now = datetime.now(timezone.utc)
    return {
        f"u{i:04d}": {
            "id": f"u{i:04d}",
            "displayName": f"{rng.choice(adjectives)}{rng.choice(animals)}{rng.randint(1, 99)}",
            "status": "online" if rng.random() < 0.3 else "offline",
            "lastOnline": iso(now - timedelta(minutes=rng.randint(0, 60 * 24 * 14))),
        }
        for i in range(1, count + 1)
    }


friends = make_friends()


# The cursor is the last id of the previous page, base64-encoded so clients treat it as opaque.
# Keying on an id instead of an offset means friends added or removed mid-scroll don't shift pages.
def encode_cursor(friend_id: str) -> str:
    return base64.urlsafe_b64encode(friend_id.encode()).decode()


def decode_cursor(cursor: str) -> str:
    return base64.b64decode(cursor, altchars=b"-_", validate=True).decode()  # raises ValueError if malformed


@web.middleware
async def fault_injection(request, handler):
    if not request.path.startswith("/debug"):
        if debug["latencyMs"]:
            await asyncio.sleep(debug["latencyMs"] / 1000)
        if rng.random() < debug["failureRate"]:
            return web.json_response({"error": "injected_failure"}, status=503)
    return await handler(request)


async def get_friends(request):
    try:
        limit = max(1, min(int(request.query.get("limit", 25)), 100))
        after = decode_cursor(request.query["cursor"]) if request.query.get("cursor") else ""
    except ValueError:
        return web.json_response({"error": "bad_request"}, status=400)
    remaining = [f for fid, f in sorted(friends.items()) if fid > after]
    page = remaining[:limit]
    next_cursor = encode_cursor(page[-1]["id"]) if len(remaining) > limit else None
    return web.json_response({"friends": page, "nextCursor": next_cursor})


async def party_invite(request):
    try:
        friend_id = (await request.json())["friendId"]
    except (ValueError, KeyError, TypeError):
        return web.json_response({"error": "bad_request"}, status=400)
    if friend_id not in friends:
        return web.json_response({"error": "unknown_friend"}, status=404)
    if rng.random() < 0.2:
        return web.json_response({"error": "invite_rejected", "friendId": friend_id}, status=409)
    return web.json_response({"ok": True, "friendId": friend_id})


async def events(request):
    ws = web.WebSocketResponse(heartbeat=20)
    await ws.prepare(request)
    sockets.add(ws)
    print(f"WebSocket connected ({len(sockets)} open)")
    try:
        async for _ in ws:  # the client doesn't send anything; this loop just waits for the close
            pass
    finally:
        sockets.discard(ws)
        print(f"WebSocket closed ({len(sockets)} open)")
    return ws


NOTIFICATION_TEXT = {
    "message": "sent you a message",
    "partyInvite": "invited you to a party",
    "friendRequest": "sent you a friend request",
}


def next_event():
    """Pick a random friend and make something happen to them: 70% presence, 30% notification."""
    global seq
    seq += 1
    friend = rng.choice(list(friends.values()))
    now = iso(datetime.now(timezone.utc))
    if rng.random() < 0.7:
        return presence_event(friend, now)
    return notification_event(friend, now)


def presence_event(friend, now):
    """Flip the friend between online and offline. This changes what GET /friends returns too."""
    friend["status"] = "offline" if friend["status"] == "online" else "online"
    friend["lastOnline"] = now
    return {
        "type": "presence",
        "seq": seq,
        "friendId": friend["id"],
        "status": friend["status"],
        "lastOnline": now,
    }


def notification_event(friend, now):
    kind = rng.choice(list(NOTIFICATION_TEXT))
    return {
        "type": "notification",
        "seq": seq,
        "id": f"n{seq}",
        "kind": kind,
        "friendId": friend["id"],
        "text": f"{friend['displayName']} {NOTIFICATION_TEXT[kind]}",
        "time": now,
    }


async def push_events(app):
    async def loop():
        while True:
            await asyncio.sleep(rng.uniform(2, 5))
            # Friends keep changing while nobody is connected, so a client that reconnects has missed
            # events (a gap in seq) and needs to resync
            message = json.dumps(next_event())
            if sockets:
                await asyncio.gather(*(ws.send_str(message) for ws in list(sockets)), return_exceptions=True)
    task = asyncio.create_task(loop())
    yield
    task.cancel()


async def get_debug(request):
    try:
        if "latencyMs" in request.query:
            debug["latencyMs"] = max(0, int(request.query["latencyMs"]))
        if "failureRate" in request.query:
            debug["failureRate"] = max(0.0, min(float(request.query["failureRate"]), 1.0))
    except ValueError:
        return web.json_response({"error": "bad_request"}, status=400)
    return web.json_response(debug)


async def close_sockets(reason: bytes) -> int:
    count = len(sockets)
    await asyncio.gather(*(ws.close(code=WSCloseCode.GOING_AWAY, message=reason) for ws in list(sockets)))
    return count


async def drop_sockets(request):
    return web.json_response({"dropped": await close_sockets(b"debug drop")})


async def on_shutdown(app):
    # Without this, Ctrl+C can wait a minute or more for open WebSocket connections to end by themselves
    await close_sockets(b"server shutdown")


app = web.Application(middlewares=[fault_injection])
app.cleanup_ctx.append(push_events)
app.on_shutdown.append(on_shutdown)
app.add_routes([
    web.get("/friends", get_friends),
    web.post("/party/invite", party_invite),
    web.get("/events", events),
    web.get("/debug", get_debug),
    web.post("/debug/drop", drop_sockets),
])

if __name__ == "__main__":
    web.run_app(app, host=HOST, port=PORT)
