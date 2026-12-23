# Friends & Notifications Panel

A console-style friends list with live notifications for Unreal Engine 5.8, built in C++ and UMG against a small local mock server. I'm building it as a hands-on way to learn app-style client networking in Unreal: REST requests, a client cache, a WebSocket event feed, and recovering when the connection drops or the server fails.

> **Status:** work in progress. The mock server, the paginated friends list, the client cache and the WebSocket event feed work, and the feed reconnects and resyncs after a dropped connection. Retries and error states are next. The sections below describe the finished design, so some of it isn't built yet. See [Roadmap](#roadmap).

## What it will include

A UMG panel that shows the player's friends and their online status, updated in real time:

| Feature | What it exercises |
| --- | --- |
| Paginated friends list | REST requests with cursor pagination, JSON parsing into C++ structs, loading the next page as the player scrolls |
| Client cache | In-memory pages with a time-to-live: cached data shows at once, then refreshes in the background (stale-while-revalidate) |
| Live presence and notifications | A WebSocket event feed applied to one shared store, so the list and the notifications never disagree |
| Reconnect and resync | Exponential backoff with jitter after a dropped connection, then refetching anything missed |
| Retries and error states | Retrying safe requests with backoff, loading and error states in the UI, and nothing blocking the game thread |
| Party invites (optional) | An optimistic update that rolls back if the server rejects it |

The mock server has debug controls to add latency, fail a share of requests, and drop every WebSocket connection, so each of these can be tested under bad conditions.

## Architecture

The client has two inputs and one source of truth:

- **Mock server:** a small Python (`aiohttp`) process on `127.0.0.1` that serves `GET /friends` (cursor pages of about 200 fake friends), `POST /party/invite`, and a `WS /events` feed of presence changes and notifications. All data lives in memory.
- **API client:** sends HTTP requests, parses JSON into `USTRUCT`s, retries failed GETs, and keeps fetched pages in a cache.
- **Event feed:** holds the WebSocket connection, reconnects with backoff, and asks for a resync after reconnecting.
- **Friends store:** the one place friend state lives. Both the API client and the event feed write to it; nothing else does.
- **View:** a UMG panel (a `ListView` of friends plus notification toasts) that reads from the store, optionally through a UMG Viewmodel.

Keeping state in one store means a presence change from the WebSocket and a page from REST can't leave the list and the notifications out of step. It also keeps the networking code free of widget code.

_Diagrams and a walkthrough of how one event flows from the server to the screen will be added as the project takes shape._

## Getting started

### Requirements

- Unreal Engine 5.8
- Visual Studio 2022 or later with the C++ game development workload, or JetBrains Rider
- Python 3 with [`aiohttp`](https://docs.aiohttp.org/), for the mock server
- [Git LFS](https://git-lfs.com/) (binary assets such as `.uasset` and `.umap` are stored in LFS)

### Build and run

1. Clone the repository, then run `git lfs pull` if your Git client didn't fetch LFS files automatically.
2. Right-click `FriendsNotifications.uproject` and choose **Generate Visual Studio project files**.
3. Open `FriendsNotifications.sln`, set the configuration to **Development Editor**, and build.
4. Launch the editor from Visual Studio, or open `FriendsNotifications.uproject` directly.

### Mock server

Start the server before playing in the editor. From the repository root, set it up once:

```powershell
python -m venv MockServer/.venv
MockServer/.venv/Scripts/python -m pip install -r MockServer/requirements.txt
```

Then run it (it listens on `http://127.0.0.1:8765` until you press Ctrl+C):

```powershell
MockServer/.venv/Scripts/python MockServer/server.py
```

| Endpoint | What it does |
| --- | --- |
| `GET /friends?cursor=<c>&limit=<n>` | A page of friends sorted by id (default 25, at most 100), plus `nextCursor` (`null` on the last page) |
| `POST /party/invite` | Body `{"friendId": "u0001"}`. Returns 200, or 409 about 20% of the time to simulate a rejected invite |
| `WS /events` | Pushes `presence` and `notification` events every 2–5 seconds. Each has a `seq` number, so a gap means events were missed |
| `GET /debug?latencyMs=<ms>&failureRate=<0-1>` | Adds latency to every other request and fails a share of them with 503. With no parameters, shows the current settings |
| `POST /debug/drop` | Closes every open WebSocket connection |

The friends are generated with a fixed seed, so the list is the same on every start. Presence keeps changing while the server runs, even with no client connected.

## Project layout

```
Config/                       Engine, game, and editor settings
Content/                      Widgets and maps (Git LFS)
MockServer/                   Local mock server (Python, aiohttp)
Source/FriendsNotifications/  C++ game module (networking client, store, and UI code)
```

## Roadmap

- [x] **1. Paginated friends list:** fetch pages over REST with a cursor and load the next page on scroll
- [x] **2. Client cache:** in-memory pages with a time-to-live and stale-while-revalidate
- [x] **3. WebSocket event feed:** apply presence changes and notifications to a single store
- [x] **4. Reconnect with backoff:** exponential backoff with jitter, then resync after reconnecting
- [ ] **5. Retries and error states:** retry safe requests with backoff, with loading and error states in the UI
- [ ] **6. Optimistic party invites (optional):** update the UI at once and roll back on rejection

## Resources

- Unreal Engine source for the modules this project uses: `Engine/Source/Runtime/Online/HTTP`, `Engine/Source/Runtime/Online/WebSockets`, and `Engine/Source/Runtime/JsonUtilities`
- [UMG Viewmodel for Unreal Engine](https://dev.epicgames.com/documentation/en-us/unreal-engine/umg-viewmodel-for-unreal-engine) (Epic documentation)
- [aiohttp documentation](https://docs.aiohttp.org/)
