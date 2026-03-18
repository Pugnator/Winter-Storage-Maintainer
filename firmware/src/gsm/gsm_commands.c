/**
 * gsm_commands.c — GSM SMS command parser and ACK response formatter
 *
 * Parses first word of inbound SMS (STATUS/START/STOP), case-insensitive.
 * Unknown commands silently discarded.
 */
#include "gsm_commands.h"
#include "gsm/gsm_driver.h"
#include <string.h>
#include <ctype.h>
#include <stdio.h>

static gsm_command_t pending_command;

static const char *state_name(charger_state_t s) {
    static const char *names[] = {
        "BOOT", "SELF_TEST", "IDLE", "DETECT", "PRECHECK",
        "RECOVERY", "BULK_CC", "ABSORPTION_CV", "FLOAT",
        "MAINT_MONITOR", "MAINT_TOPUP", "FAULT", "SHUTDOWN"
    };
    if (s < STATE_COUNT) return names[s];
    return "UNKNOWN";
}

void gsm_commands_init(void) {
    pending_command = GSM_CMD_NONE;
}

gsm_command_t gsm_commands_parse(const char *line) {
    if (line == NULL || line[0] == '\0') return GSM_CMD_NONE;

    /* Extract first word, uppercase in-place comparison */
    char word[16];
    int i = 0;
    while (line[i] != '\0' && line[i] != ' ' && line[i] != '\r'
           && line[i] != '\n' && i < 15) {
        word[i] = (char)toupper((unsigned char)line[i]);
        i++;
    }
    word[i] = '\0';

    if (strcmp(word, "STATUS") == 0) return GSM_CMD_STATUS;
    if (strcmp(word, "START") == 0)  return GSM_CMD_START;
    if (strcmp(word, "STOP") == 0)   return GSM_CMD_STOP;

    return GSM_CMD_NONE;
}

gsm_command_t gsm_commands_get_pending(void) {
    gsm_command_t cmd = pending_command;
    pending_command = GSM_CMD_NONE;
    return cmd;
}

void gsm_commands_format_ack(char *buf, uint16_t buf_size,
                              const char *verb, bool accepted,
                              const char *reason, charger_state_t state) {
    if (accepted) {
        snprintf(buf, buf_size,
            "BIKECHARGER ACK %s\n"
            "RESULT: OK\n"
            "STATE: %s",
            verb, state_name(state));
    } else {
        snprintf(buf, buf_size,
            "BIKECHARGER ACK %s\n"
            "RESULT: REJECTED\n"
            "REASON: %s\n"
            "STATE: %s",
            verb, reason ? reason : "Unknown", state_name(state));
    }
}

/**
 * Called each main loop iteration to check for inbound SMS commands.
 * Stores at most one pending command per iteration.
 */
void gsm_commands_step(void) {
    if (pending_command != GSM_CMD_NONE) return; /* Already have one pending */

    char line[160];
    if (gsm_driver_line_available()) {
        if (gsm_driver_read_line(line, sizeof(line))) {
            gsm_command_t cmd = gsm_commands_parse(line);
            if (cmd != GSM_CMD_NONE) {
                pending_command = cmd;
            }
        }
    }
}
