# SDG16 Distributed Online Voting System (C)

Minimal client-server voting system for a miniproject, built in C with a simple line-based protocol over TCP.

- Server: multi-client (select-based), users/elections persisted to CSV files under `data/`.
- Client: interactive CLI.
- Platform: Windows (Winsock) via CMake.

## Build

From a Developer Command Prompt or PowerShell:

```
mkdir build
cmake -S . -B build
cmake --build build --config Release
```

## Run

- Start server:
```
build/Release/sdg16_server.exe
```

- Start client (another terminal):
```
build/Release/sdg16_client.exe
```

## Commands

- REGISTER <user> <pass>
- LOGIN <user> <pass>
- CREATE_ELECTION <name>
- LIST_ELECTIONS
- VOTE <election_id> <candidate>
- TALLY <election_id>
- LOGOUT
- QUIT

## Notes

- Passwords are hashed with a simple salted FNV-1a based hash (not cryptographically strong) to keep dependencies zero; acceptable for a classroom miniproject. Replace with a real crypto hash if required.
- One vote per user per election is enforced via per-election vote files.
- This is not production-grade security; it is a teaching example that demonstrates basic distributed systems concepts.
