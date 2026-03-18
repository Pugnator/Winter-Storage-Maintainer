/**
 * gsm_driver.c — Non-blocking GSM module AT command driver
 *
 * State machine: ABSENT → PROBING → ONLINE → OFFLINE
 * AT probe at init and every 60 s. Retry once on timeout, then OFFLINE.
 * Command queue FIFO depth 4. Per-command timeouts per research.md §5.
 */
#include "gsm_driver.h"
#include "hal/hal_uart.h"
#include "config/charger_config.h"
#include "config/board_config.h"
#include <string.h>
#include <stdio.h>

/* ── Timeouts (ms) ──────────────────────────────────────────────── */
#define AT_PROBE_TIMEOUT_MS     3000
#define SMS_SEND_TIMEOUT_MS     30000
#define PROBE_INTERVAL_MS       60000
#define MAX_LINE_LEN            160

/* ── Command queue ──────────────────────────────────────────────── */
#define CMD_QUEUE_DEPTH         4

typedef enum {
    CMD_NONE,
    CMD_AT_PROBE,
    CMD_SMS_SEND
} cmd_type_t;

typedef struct {
    cmd_type_t type;
    char       payload[MAX_LINE_LEN];
    uint32_t   timeout_ms;
} cmd_entry_t;

static cmd_entry_t cmd_queue[CMD_QUEUE_DEPTH];
static uint8_t     queue_head;
static uint8_t     queue_tail;
static uint8_t     queue_count;

/* ── Driver state ───────────────────────────────────────────────── */
static gsm_module_state_t module_state;
static uint32_t           cmd_sent_tick;
static bool               cmd_active;
static bool               retry_pending;
static uint32_t           last_probe_tick;

/* ── Response buffer ────────────────────────────────────────────── */
static char    rx_line[MAX_LINE_LEN];
static bool    rx_line_ready;

/* ── Incoming SMS line buffer for command processing ────────────── */
static char    inbound_line[MAX_LINE_LEN];
static bool    inbound_ready;

/* ── Internal helpers ───────────────────────────────────────────── */
static bool queue_push(cmd_type_t type, const char *payload, uint32_t timeout_ms) {
    if (queue_count >= CMD_QUEUE_DEPTH) return false;
    cmd_entry_t *e = &cmd_queue[queue_tail];
    e->type = type;
    e->timeout_ms = timeout_ms;
    if (payload != NULL) {
        strncpy(e->payload, payload, MAX_LINE_LEN - 1);
        e->payload[MAX_LINE_LEN - 1] = '\0';
    } else {
        e->payload[0] = '\0';
    }
    queue_tail = (queue_tail + 1) % CMD_QUEUE_DEPTH;
    queue_count++;
    return true;
}

static cmd_entry_t *queue_peek(void) {
    if (queue_count == 0) return NULL;
    return &cmd_queue[queue_head];
}

static void queue_pop(void) {
    if (queue_count == 0) return;
    queue_head = (queue_head + 1) % CMD_QUEUE_DEPTH;
    queue_count--;
}

static void send_at(const char *cmd) {
    hal_uart_send((const uint8_t *)cmd, (uint16_t)strlen(cmd));
    hal_uart_send((const uint8_t *)"\r\n", 2);
}

static void send_sms(const char *msg) {
    /* AT+CMGS="<dest_number>"\r<body>\x1A */
    /* Simplified: we send the message body; actual number from config */
    char at_cmd[32];
    snprintf(at_cmd, sizeof(at_cmd), "AT+CMGS=\"%s\"", GSM_DEST_NUMBER);
    send_at(at_cmd);
    /* Wait briefly for > prompt then send body + Ctrl-Z */
    hal_uart_send((const uint8_t *)msg, (uint16_t)strlen(msg));
    uint8_t ctrlz = 0x1A;
    hal_uart_send(&ctrlz, 1);
}

static bool check_response(const char *expected) {
    return (strstr(rx_line, expected) != NULL);
}

static void start_probe(uint32_t tick) {
    send_at("AT");
    cmd_active = true;
    cmd_sent_tick = tick;
    retry_pending = false;
    module_state = GSM_PROBING;
}

/* ── Public API ─────────────────────────────────────────────────── */

void gsm_driver_init(void) {
    hal_uart_init(GSM_UART_BAUD);

    module_state = GSM_ABSENT;
    cmd_active = false;
    retry_pending = false;
    queue_head = 0;
    queue_tail = 0;
    queue_count = 0;
    rx_line_ready = false;
    inbound_ready = false;
    last_probe_tick = 0;
}

void gsm_driver_step(uint32_t tick) {
    /* Check for incoming UART data */
    uint16_t len = 0;
    if (hal_uart_receive_line(rx_line, MAX_LINE_LEN, &len)) {
        rx_line_ready = true;
    }

    /* Handle current state */
    switch (module_state) {
    case GSM_ABSENT:
        /* Send initial probe */
        start_probe(tick);
        break;

    case GSM_PROBING:
        if (rx_line_ready) {
            rx_line_ready = false;
            if (check_response("OK")) {
                module_state = GSM_ONLINE;
                cmd_active = false;
                last_probe_tick = tick;
            }
        }
        /* Check probe timeout */
        if (cmd_active && (tick - cmd_sent_tick) > AT_PROBE_TIMEOUT_MS) {
            if (!retry_pending) {
                retry_pending = true;
                send_at("AT");
                cmd_sent_tick = tick;
            } else {
                module_state = GSM_ABSENT;
                cmd_active = false;
            }
        }
        break;

    case GSM_ONLINE:
        /* Process response to active command */
        if (cmd_active && rx_line_ready) {
            rx_line_ready = false;
            cmd_entry_t *cmd = queue_peek();
            if (cmd != NULL) {
                if (check_response("OK") || check_response("+CMGS:")) {
                    /* Command succeeded */
                    queue_pop();
                    cmd_active = false;
                } else if (check_response("ERROR") || check_response("+CME ERROR")) {
                    queue_pop();
                    cmd_active = false;
                }
            }
        } else if (rx_line_ready) {
            rx_line_ready = false;
            /* Unsolicited: check for incoming SMS notification */
            if (strstr(rx_line, "+CMTI:") != NULL) {
                /* TODO: read SMS via AT+CMGR */
            }
            /* Store as potential inbound command line */
            strncpy(inbound_line, rx_line, MAX_LINE_LEN - 1);
            inbound_line[MAX_LINE_LEN - 1] = '\0';
            inbound_ready = true;
        }

        /* Check command timeout */
        if (cmd_active) {
            cmd_entry_t *cmd = queue_peek();
            if (cmd != NULL && (tick - cmd_sent_tick) > cmd->timeout_ms) {
                if (!retry_pending) {
                    /* Retry once */
                    retry_pending = true;
                    if (cmd->type == CMD_AT_PROBE) {
                        send_at("AT");
                    } else if (cmd->type == CMD_SMS_SEND) {
                        send_sms(cmd->payload);
                    }
                    cmd_sent_tick = tick;
                } else {
                    /* Retry failed — go offline */
                    queue_pop();
                    cmd_active = false;
                    module_state = GSM_OFFLINE;
                }
            }
        }

        /* Send next queued command if idle */
        if (!cmd_active && queue_count > 0) {
            cmd_entry_t *cmd = queue_peek();
            retry_pending = false;
            cmd_sent_tick = tick;
            cmd_active = true;
            if (cmd->type == CMD_AT_PROBE) {
                send_at("AT");
            } else if (cmd->type == CMD_SMS_SEND) {
                send_sms(cmd->payload);
            }
        }

        /* Periodic probe */
        if ((tick - last_probe_tick) >= PROBE_INTERVAL_MS) {
            queue_push(CMD_AT_PROBE, NULL, AT_PROBE_TIMEOUT_MS);
            last_probe_tick = tick;
        }
        break;

    case GSM_OFFLINE:
        /* Wait for periodic probe interval, then try again */
        if ((tick - last_probe_tick) >= PROBE_INTERVAL_MS) {
            last_probe_tick = tick;
            start_probe(tick);
        }
        break;
    }
}

gsm_module_state_t gsm_driver_get_state(void) {
    return module_state;
}

bool gsm_driver_send(const char *msg) {
    if (module_state != GSM_ONLINE) return false;
    return queue_push(CMD_SMS_SEND, msg, SMS_SEND_TIMEOUT_MS);
}

bool gsm_driver_line_available(void) {
    return inbound_ready;
}

bool gsm_driver_read_line(char *buf, uint16_t buf_size) {
    if (!inbound_ready) return false;
    strncpy(buf, inbound_line, buf_size - 1);
    buf[buf_size - 1] = '\0';
    inbound_ready = false;
    return true;
}
