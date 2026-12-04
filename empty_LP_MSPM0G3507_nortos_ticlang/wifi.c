#include "wifi.h"
#include "ti_msp_dl_config.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

volatile uint8_t g_wifi_at_ok = 0;
volatile uint8_t g_wifi_ap_ok = 0;
volatile uint8_t g_wifi_client_conn = 0;
volatile uint16_t g_wifi_rx_len = 0;
volatile uint32_t g_wifi_rx_bytes = 0;
char g_wifi_rx_buf[256] = {0};

static uint32_t s_tx_tick = 0;

static void wifi_uart_send_str(const char *str)
{
    while (*str != '\0') {
        DL_UART_Main_transmitDataBlocking(UART_WIFI_INST, (uint8_t)(*str));
        str++;
    }
}

static void wifi_uart_flush_rx(void)
{
    while (!DL_UART_Main_isRXFIFOEmpty(UART_WIFI_INST)) {
        (void)DL_UART_Main_receiveData(UART_WIFI_INST);
    }
}

static bool wifi_send_at_wait(const char *cmd, const char *expect, uint32_t timeout_ms)
{
    uint32_t elapsed = 0;
    uint16_t idx = 0;

    wifi_uart_flush_rx();
    memset(g_wifi_rx_buf, 0, sizeof(g_wifi_rx_buf));
    g_wifi_rx_len = 0;

    wifi_uart_send_str(cmd);

    while (elapsed < timeout_ms) {
        while (!DL_UART_Main_isRXFIFOEmpty(UART_WIFI_INST)) {
            uint8_t ch = DL_UART_Main_receiveData(UART_WIFI_INST);
            g_wifi_rx_bytes++;
            if (idx < (sizeof(g_wifi_rx_buf) - 1U)) {
                g_wifi_rx_buf[idx++] = (char)ch;
                g_wifi_rx_buf[idx] = '\0';
                g_wifi_rx_len = idx;
            }
        }
        if ((expect != NULL) && (strstr(g_wifi_rx_buf, expect) != NULL)) {
            return true;
        }
        delay_cycles(CPUCLK_FREQ / 1000U); /* 1ms */
        elapsed++;
    }
    return false;
}

void wifi_init_ap_server(void)
{
    /* 上电等待 ESP8266 启动完成 */
    delay_cycles(CPUCLK_FREQ / 2U); /* 500ms */

    /* 退出可能残留的透传模式 */
    wifi_uart_send_str("+++");
    delay_cycles(CPUCLK_FREQ / 5U); /* 200ms */

    /* 1. 测试 AT 握手 */
    g_wifi_at_ok = 0U;
    for (uint8_t retry = 0; retry < 3U; retry++) {
        if (wifi_send_at_wait("AT\r\n", "OK", 500U)) {
            g_wifi_at_ok = 1U;
            break;
        }
    }
    if (g_wifi_at_ok == 0U) {
        return;
    }

    /* 2. 配置为 AP 热点模式并开启 TCP Server (192.168.4.1:8080) */
    if (!wifi_send_at_wait("AT+CWMODE=2\r\n", "OK", 1000U)) {
        return;
    }
    if (!wifi_send_at_wait("AT+CWSAP=\"ZIMIAO_CAR\",\"12345678\",5,3\r\n", "OK", 2000U)) {
        return;
    }
    if (!wifi_send_at_wait("AT+CIPMUX=1\r\n", "OK", 1000U)) {
        return;
    }
    if (!wifi_send_at_wait("AT+CIPSERVER=1,8080\r\n", "OK", 1000U)) {
        return;
    }

    g_wifi_ap_ok = 1U;
    memset(g_wifi_rx_buf, 0, sizeof(g_wifi_rx_buf));
    g_wifi_rx_len = 0;
}

void wifi_poll_rx(void)
{
    while (!DL_UART_Main_isRXFIFOEmpty(UART_WIFI_INST)) {
        uint8_t ch = DL_UART_Main_receiveData(UART_WIFI_INST);
        g_wifi_rx_bytes++;
        if (g_wifi_rx_len >= (sizeof(g_wifi_rx_buf) - 1U)) {
            g_wifi_rx_len = 0U;
            memset(g_wifi_rx_buf, 0, sizeof(g_wifi_rx_buf));
        }
        g_wifi_rx_buf[g_wifi_rx_len++] = (char)ch;
        g_wifi_rx_buf[g_wifi_rx_len] = '\0';

        if ((strstr(g_wifi_rx_buf, "0,CONNECT") != NULL) ||
            (strstr(g_wifi_rx_buf, "+IPD,0,") != NULL)) {
            g_wifi_client_conn = 1U;
        }
        if (strstr(g_wifi_rx_buf, "0,CLOSED") != NULL) {
            g_wifi_client_conn = 0U;
        }
    }
}

static void wifi_send_telemetry_if_connected(uint8_t line1, uint32_t sample_count)
{
    char payload[64];
    char cmd[32];
    int len;

    if (g_wifi_client_conn == 0U) {
        return;
    }

    len = snprintf(payload, sizeof(payload), "line1=%u,cnt=%lu\r\n",
                   (unsigned int)line1, (unsigned long)sample_count);
    if (len <= 0) {
        return;
    }

    snprintf(cmd, sizeof(cmd), "AT+CIPSEND=0,%d\r\n", len);
    if (wifi_send_at_wait(cmd, ">", 200U)) {
        wifi_uart_send_str(payload);
    }
}

void wifi_task_1ms(uint8_t line1, uint32_t sample_count)
{
    wifi_poll_rx();

    s_tx_tick++;
    if (g_wifi_ap_ok == 0U) {
        if (s_tx_tick >= 2000U) { /* 未就绪时每 2s 自动重试一次 */
            s_tx_tick = 0U;
            wifi_init_ap_server();
        }
    } else if (s_tx_tick >= 1000U) { /* 就绪且有客户端连入后每 1s 发送遥测 */
        s_tx_tick = 0U;
        wifi_send_telemetry_if_connected(line1, sample_count);
    }
}
