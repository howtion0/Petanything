#ifndef REMOTE_PROTOCOL_H
#define REMOTE_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REMOTE_CMD_ARG_MAX 48

typedef enum RemoteCmdType {
    REMOTE_CMD_PING = 0,
    REMOTE_CMD_WAVE,
    REMOTE_CMD_SPEAK,
    REMOTE_CMD_MOTION,
    REMOTE_CMD_FACE,
    REMOTE_CMD_LOOK,
    REMOTE_CMD_AUDIO_START,
    REMOTE_CMD_AUDIO_STOP,
    REMOTE_CMD_UNKNOWN,
} RemoteCmdType;

typedef struct RemoteCmd {
    RemoteCmdType type;
    char arg0[REMOTE_CMD_ARG_MAX];
    char arg1[REMOTE_CMD_ARG_MAX];
} RemoteCmd;

bool remote_protocol_parse_text(const char* input, size_t len, RemoteCmd* out);
const char* remote_protocol_cmd_type_name(RemoteCmdType type);

#ifdef __cplusplus
}
#endif

#endif
