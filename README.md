<p align="center">
	<picture>
		<source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/Falcon-MC/Falcon/main/.github/logo-white.png">
		<img src="https://raw.githubusercontent.com/Falcon-MC/Falcon/main/.github/logo.png" alt="Falcon" width="200">
	</picture>
	<br>
	<b>Falcon Broadcaster</b>
	<br>
	Lists a Minecraft: Bedrock Edition server in the Xbox Live friends list, written in C++20
</p>

<p align="center">
	<a href="https://github.com/Falcon-MC/Broadcaster/actions/workflows/ci.yml"><img src="https://github.com/Falcon-MC/Broadcaster/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
	<a href="https://github.com/Falcon-MC/Broadcaster/actions/workflows/release.yml"><img src="https://github.com/Falcon-MC/Broadcaster/actions/workflows/release.yml/badge.svg" alt="Release"></a>
	<img src="https://img.shields.io/badge/minecraft-v1.26.60%20(Bedrock)-56383E" alt="Minecraft">
	<img src="https://img.shields.io/badge/language-C%2B%2B20-00599C" alt="C++20">
	<img src="https://img.shields.io/badge/platform-Windows%20%7C%20Linux-lightgrey" alt="Platform">
</p>

## What is this?

An Xbox Live account runs the broadcaster and publishes a multiplayer session. Its friends see the server as a world
in the Friends tab of Minecraft and join it like any friend's world, including on consoles, where custom servers
cannot be added. Every player who joins is sent straight on to the server.

- **Session** - the server is published as a world joinable by friends, over NetherNet with WebSocket or JSON-RPC
  signaling
- **Transfer** - joining players get a minimal game start, then a transfer to the configured server
- **Routes** - players can be sent to another server by language, platform or name, such as a regional server or a
  lobby
- **Console** - `status`, `friends`, `reload` and `stop`; `reload` applies the settings without a restart
- **Server status** - the server is queried so the world shows its MOTD and player count
- **Friends** - friend requests are accepted, and friends who stopped joining are removed to keep room in the list
- **Presence** - the account stays online, which friends need to see the world
- **Several accounts** - each account has its own friends list, so more players fit once one list is full
- **Reconnection** - a lost session or signaling connection is restored on its own, waiting longer after each
  failure

It is built on [Falcon.Network](https://github.com/Falcon-MC/Falcon/tree/dev/Falcon.Network), which provides the Xbox Live services, the
multiplayer session and the NetherNet transport.

## Falcon plugin

Build the project and copy `build/plugin/Broadcaster` into Falcon's `plugins/` directory.
Start Falcon to generate `plugins/Broadcaster/data/broadcaster.json`. Set `server.host` and
`server.port`, then run `broadcaster reload` from the server console. The plugin also accepts
`broadcaster status`, `broadcaster friends` and `broadcaster stop`.

To migrate an existing embedded setup, copy `broadcaster.json` into the plugin's data directory.
Copy the token and history files there too if your configuration uses relative paths. Those paths
resolve relative to the copied configuration. Absolute paths keep their existing locations.

## Standalone executable

Run `FalconBroadcaster`. The first start writes `broadcaster.json` and exits; set `server.host` and `server.port`
to the server players are sent to, then start it again. It asks you to sign in each broadcasting account with a
Microsoft device code and keeps its token at the path set in `accounts`.

```json
{
  "server": { "host": "play.example.net", "port": 19132 },
  "routes": [
    {
      "server": { "host": "eu.example.net", "port": 19132 },
      "languages": ["fr_*", "de_*"],
      "platforms": [],
      "players": []
    }
  ],
  "session": {
    "hostName": "",
    "worldName": "",
    "maxPlayers": 20,
    "queryServer": true,
    "updateInterval": 30,
    "signaling": "jsonrpc"
  },
  "accounts": [
    { "name": "main", "token": "cache/token.json" }
  ],
  "friendSync": {
    "enabled": true,
    "updateInterval": 60,
    "acceptRequests": true,
    "removeInactive": true,
    "inactiveDays": 8,
    "maxFriends": 1000
  },
  "cache": { "playerHistory": "cache/player_history.json" }
}
```

Empty `hostName` and `worldName` show the MOTD the server reports. Add an entry to `accounts` for each extra
account, with its own token path; an account stops accepting friend requests once it reaches `maxFriends`.

A player goes to the first route they match, or to `server` when none does. Empty lists match everyone. Platforms
are `android`, `ios`, `windows`, `xbox`, `playstation`, `switch`, `macos`, `fireos` and `linux`; `players` takes
gamertags or XUIDs. Another file can be used with `-config path/to/broadcaster.json`.

Players add a broadcasting account as a friend on Xbox, then join it from the Friends tab.

## Docker and Pterodactyl

```
docker run -it -v broadcaster:/data ghcr.io/falcon-mc/broadcaster
```

The settings, tokens and logs live in `/data`. A Pterodactyl egg is in the
[Pterodactyl](https://github.com/Falcon-MC/Pterodactyl) repository.

## Building

Requires CMake 3.16+, a C++20 compiler, zlib and OpenSSL. The first configure needs network access to fetch the
dependencies. On Windows the reference toolchain is MSYS2 UCRT64.

```
cmake -B build -G Ninja
cmake --build build
```

## Related repositories

- [Falcon](https://github.com/Falcon-MC/Falcon) - the server
- [Falcon.Network](https://github.com/Falcon-MC/Falcon/tree/dev/Falcon.Network) - RakNet and NetherNet transport, Xbox Live services
- [Falcon.Protocol](https://github.com/Falcon-MC/Falcon/tree/dev/Falcon.Protocol) - packets and network types
- [Falcon.Shared](https://github.com/Falcon-MC/Falcon/tree/dev/Falcon.Shared) - NBT tags and binary streams

## Licensing information

Falcon Broadcaster is licensed under the [GNU Lesser General Public License v3.0](LICENSE), which supplements the
[GNU General Public License v3.0](COPYING). You may use, modify and redistribute it, as long as changes to it stay
under the same license.

Falcon is not affiliated with Mojang or Microsoft. All brands and trademarks belong to their respective owners.
