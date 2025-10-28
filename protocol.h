#ifndef SDG16_PROTOCOL_H
#define SDG16_PROTOCOL_H

// Simple line-based protocol commands:
// REGISTER <username> <password>
// LOGIN <username> <password>
// CREATE_ELECTION <election_name>
// LIST_ELECTIONS
// VOTE <election_id> <candidate>
// TALLY <election_id>
// LOGOUT
// QUIT
//
// Server replies with one line per command:
// OK <data...>
// ERR <message>

#define SDG16_DEFAULT_PORT 9090

#endif // SDG16_PROTOCOL_H
