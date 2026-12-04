#ifndef WIFI_H
#define WIFI_H

#include <stdint.h>

/* 供调试器观察的 WiFi 状态变量 */
extern volatile uint8_t g_wifi_at_ok;        /* 1 = AT 指令响应 OK */
extern volatile uint8_t g_wifi_ap_ok;        /* 1 = AP 热点及 TCP Server(8080) 就绪 */
extern volatile uint8_t g_wifi_client_conn;  /* 1 = 检测到客户端连入 */
extern volatile uint16_t g_wifi_rx_len;      /* 最近一次接收缓存长度 */
extern volatile uint32_t g_wifi_rx_bytes;    /* 累计收到的字节数 */
extern char g_wifi_rx_buf[256];              /* 最近接收缓冲区 */

/**
 * @brief 初始化 ESP8266 为 AP 热点模式并启动 TCP Server (192.168.4.1:8080)
 *        热点名称: ZIMIAO_CAR，密码: 12345678
 */
void wifi_init_ap_server(void);

/**
 * @brief 轮询串口接收缓冲区，更新接收计数与客户端连接状态
 */
void wifi_poll_rx(void);

/**
 * @brief 若未就绪则周期性重试初始化；就绪且有客户端连接时周期发送遥测数据
 * @param line1        当前 1 号循迹状态
 * @param sample_count 当前采样计数
 * @note  建议每 1ms 调用一次
 */
void wifi_task_1ms(uint8_t line1, uint32_t sample_count);

#endif /* WIFI_H */
