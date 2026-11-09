#include "remote_protocol.h"

#include <string.h>

static void copy_arg(char* dst, size_t dst_size, const char* src, size_t len)
{
    if (dst_size == 0)
    {
        return;
    }
    if (len >= dst_size)
    {
        len = dst_size - 1;
    }
    memcpy(dst, src, len);
    dst[len] = '\0';
}

static bool starts_with(const char* value, size_t len, const char* prefix)
{
    const size_t prefix_len = strlen(prefix);
    return len >= prefix_len && memcmp(value, prefix, prefix_len) == 0;
}

bool remote_protocol_parse_text(const char* input, size_t len, RemoteCmd* out)
{
    if (!input || !out)
    {
        return false;
    }

    while (len > 0 && (input[len - 1] == '\0' || input[len - 1] == '\n' || input[len - 1] == '\r' || input[len - 1] == ' '))
    {
        len--;
    }
    while (len > 0 && (*input == ' ' || *input == '\t'))
    {
        input++;
        len--;
    }
    if (len == 0)
    {
        return false;
    }

    memset(out, 0, sizeof(*out));
    out->type = REMOTE_CMD_UNKNOWN;

    if (len == 4 && memcmp(input, "ping", 4) == 0)
    {
        out->type = REMOTE_CMD_PING;
        return true;
    }
    if (len == 4 && memcmp(input, "wave", 4) == 0)
    {
        out->type = REMOTE_CMD_WAVE;
        return true;
    }
    if (starts_with(input, len, "speak:"))
    {
        out->type = REMOTE_CMD_SPEAK;
        copy_arg(out->arg0, sizeof(out->arg0), input + 6, len - 6);
        return out->arg0[0] != '\0';
    }
    if (starts_with(input, len, "motion:"))
    {
        out->type = REMOTE_CMD_MOTION;
        copy_arg(out->arg0, sizeof(out->arg0), input + 7, len - 7);
        return out->arg0[0] != '\0';
    }
    if (starts_with(input, len, "face:"))
    {
        out->type = REMOTE_CMD_FACE;
        copy_arg(out->arg0, sizeof(out->arg0), input + 5, len - 5);
        return out->arg0[0] != '\0';
    }
    if (starts_with(input, len, "look:"))
    {
        out->type = REMOTE_CMD_LOOK;
        copy_arg(out->arg0, sizeof(out->arg0), input + 5, len - 5);
        return out->arg0[0] != '\0';
    }
    if (starts_with(input, len, "audio:start:"))
    {
        out->type = REMOTE_CMD_AUDIO_START;
        copy_arg(out->arg0, sizeof(out->arg0), input + 12, len - 12);
        return out->arg0[0] != '\0';
    }
    if (starts_with(input, len, "audio:stop"))
    {
        out->type = REMOTE_CMD_AUDIO_STOP;
        if (len > 11 && input[10] == ':')
        {
            copy_arg(out->arg0, sizeof(out->arg0), input + 11, len - 11);
        }
        return true;
    }

    copy_arg(out->arg0, sizeof(out->arg0), input, len);
    return true;
}

const char* remote_protocol_cmd_type_name(RemoteCmdType type)
{
    switch (type)
    {
    case REMOTE_CMD_PING:
        return "ping";
    case REMOTE_CMD_WAVE:
        return "wave";
    case REMOTE_CMD_SPEAK:
        return "speak";
    case REMOTE_CMD_MOTION:
        return "motion";
    case REMOTE_CMD_FACE:
        return "face";
    case REMOTE_CMD_LOOK:
        return "look";
    case REMOTE_CMD_AUDIO_START:
        return "audio_start";
    case REMOTE_CMD_AUDIO_STOP:
        return "audio_stop";
    case REMOTE_CMD_UNKNOWN:
    default:
        return "unknown";
    }
}
