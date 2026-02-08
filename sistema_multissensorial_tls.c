#include "pico/stdlib.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "pico/cyw43_arch.h"
#include "lwip/timeouts.h"
#include "lwip/dns.h"
#include <stdio.h>
#include <string.h>

#include "headers/led.h"
#include "headers/wifi_conn.h"
#include "headers/mqtt_comm.h"
#include "headers/sensors.h"
#include "headers/tinyml.h"
#include "headers/certificates.h"
//#include "headers/tls_socket.h"

// ================= CONFIGURAÇÕES =================

// WiFi
#define WIFI_SSID "VIVOFIBRA" 
#define WIFI_PASSWORD "Eduardo1984"
//#define WIFI_SSID     "Infitech"
//#define WIFI_PASSWORD "infitech#dpm"

// MQTT
//#define NOME_DO_DISPOSITIVO "bitdog1ab"
//#define IP_DO_BROKER       "192.168.1.136"
#define IP_DO_BROKER       "f9df58ea3e6949bfabf0abba7d1874ac.s1.eu.hivemq.cloud"
//#define IP_DO_BROKER       "192.168.15.4"
//#define USER_DO_BROKER     "sistema"
//#define SENHA_DO_BROKER    "12345"
#define CANAL_DO_BROKER    "leituras"

// Fila MQTT
#define QUEUE_SIZE 20
QueueHandle_t mqttQueue;

// Flags
bool wifiConnected = false;
volatile bool sensorsReady = false;

// mqttConnected vem de mqtt_comm.c
extern volatile bool mqttConnected;

// machine learning
tinyml_input_t in;

void dns_broker_found(
    const char* name,
    const ip_addr_t* resolved,
    void* arg
) {
    ip_addr_t* broker_ip = (ip_addr_t*)arg;

    if (resolved && resolved->addr != IPADDR_ANY) {
        *broker_ip = *resolved;
        printf("[DNS] Broker resolvido: %s -> %s\n",
            name, ipaddr_ntoa(broker_ip));
    } else {
        printf("[DNS] Falha ao resolver %s\n", name);
        broker_ip->addr = IPADDR_ANY;
    }
}

// ================= TASKS =================
void vWifiTask(void *pvParameters) {
    (void)pvParameters;

    static uint32_t lastTry = 0;

    for (;;) {

        // 1) Conectar Wi‑Fi
        if (!wifiConnected) {
            printf("[WiFi Task] Conectando...\n");

            if (connect_to_wifi(WIFI_SSID, WIFI_PASSWORD)) {
                wifiConnected = true;
                printf("[WiFi Task] Wi‑Fi conectado!\n");
            } else {
                printf("[WiFi Task] Falha ao conectar Wi‑Fi — tentando novamente...\n");
                vTaskDelay(pdMS_TO_TICKS(5000));
                continue;
            }
        }

        // 2) Se Wi‑Fi estiver ok e MQTT *não* estiver conectado
        if (wifiConnected && !mqttConnected) {
            uint32_t now = to_ms_since_boot(get_absolute_time());
            if (now - lastTry > 15000) {  // tenta a cada ~15s
                lastTry = now;

                printf("[WiFi Task] Resolvendo broker MQTT \"%s\"...\n", IP_DO_BROKER);

                // Resolve hostname do broker
                ip_addr_t broker_ip;
                broker_ip.addr = IPADDR_ANY;

                cyw43_arch_lwip_begin();
                err_t dns_err = dns_gethostbyname(
                    IP_DO_BROKER,
                    &broker_ip,
                    dns_broker_found,
                    &broker_ip
                );
                cyw43_arch_lwip_end();

                // Se o DNS pediu resolução, aguarde pelo callback
                if (dns_err == ERR_INPROGRESS) {
                    printf("[WiFi Task] DNS em andamento...\n");
                    // Espera até o callback preencher o broker_ip
                    while (broker_ip.addr == IPADDR_ANY) {
                        vTaskDelay(pdMS_TO_TICKS(50));
                    }
                }
                else if (dns_err != ERR_OK) {
                    // Erro real (ex.: hostname inválido)
                    printf("[WiFi Task] DNS erro (%d)\n", dns_err);
                    vTaskDelay(pdMS_TO_TICKS(5000));
                    continue;
                }

                printf("[WiFi Task] Broker resolvido: %s\n", ipaddr_ntoa(&broker_ip));

                printf("[WiFi Task] Conectando MQTT via TLS...\n");

                // tenta conexão MQTT usando o CA definido em mqtt_comm
                bool ok = mqtt_comm_connect(
                    &broker_ip,
                    (const u8_t*)ca_cert,
                    ca_cert_len
                );

                if (ok) {
                    mqttConnected = true;
                    printf("[WiFi Task] MQTT conectado com sucesso! ✅\n");
                } else {
                    mqttConnected = false;
                    printf("[WiFi Task] Falha ao conectar MQTT 😕\n");
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

void vSensorsTask(void *pvParameters) {
    (void) pvParameters;
    sensors_data_t data;

    while (!sensorsReady) {
        vTaskDelay(pdMS_TO_TICKS(500));
    }

    for (;;) {
        if (sensors_read(&data)) {

            if (wifiConnected) {
                if (xQueueSend(mqttQueue, &data, 0) != pdPASS) {
                    printf("[Sensors Task] Fila MQTT cheia!\n");
                }
            }

        } else {
            printf("[Sensors Task] Erro ao ler sensores!\n");
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

void vMqttTask(void *pvParameters) {
    (void) pvParameters;
    sensors_data_t data;
    char payload[128];

    for (;;) {

        // 🔥 SEMPRE consome a fila
        if (xQueueReceive(mqttQueue, &data, pdMS_TO_TICKS(500))) {

            // se não estiver conectado ao Wi‑Fi ou MQTT, descarta
            if (!wifiConnected || !mqttConnected) {
                continue;
            }

            // Monta um JSON simples — mas isso será sobrescrito
            // logo em seguida pelo resultado da ML
            snprintf(payload, sizeof(payload),
                "{ \"temp\": %.1f, \"hum\": %.1f, \"lux\": %.0f }",
                data.aht_temperature,
                data.aht_humidity,
                data.lux
            );

            // classificação dos dados (ML)
            in.temperatura  = data.aht_temperature;
            in.umidade      = data.aht_humidity;
            in.luminosidade = data.lux;

            ambiente_t classe = tinyml_predict(&in);

            // Recria o payload com os valores e a classe obtida
            snprintf(payload, sizeof(payload),
                "{\"temp\":%.2f,\"umidade\":%.2f,\"lux\":%.2f,\"classe\":%d}",
                in.temperatura,
                in.umidade,
                in.luminosidade,
                classe
            );

            // Publica no tópico usando mqtt_comm_publish (sua função)
            if (!mqtt_comm_publish(
                    CANAL_DO_BROKER,
                    (uint8_t*)payload)) {

                printf("[MQTT Task] Erro ao publicar MQTT\n");

            } else {
                printf("[MQTT Task] Mensagem publicada: %s\n", payload);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void vLwipTask(void *pvParameters) {
    (void) pvParameters;

    for (;;) {
        cyw43_arch_poll();
        sys_check_timeouts();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

// ================= MAIN =================
int main(void) {
    stdio_init_all();
    sleep_ms(2000);

    printf("[Main] Iniciando sistema...\n");

    if (cyw43_arch_init()) {
        printf("[Main] ERRO CYW43\n");
        while (1);
    }

    cyw43_arch_enable_sta_mode();
    printf("[Main] CYW43 pronto\n");

    sensors_init();
    sensorsReady = true;

    mqttQueue = xQueueCreate(QUEUE_SIZE, sizeof(sensors_data_t));

    xTaskCreate(vSensorsTask, "Sensors", 1024, NULL, 1, NULL);
    xTaskCreate(vWifiTask,    "WiFi",    2048, NULL, 2, NULL);
    xTaskCreate(vMqttTask,    "MQTT",    4096, NULL, 2, NULL);
    xTaskCreate(vLwipTask,    "lwip",    1024, NULL, 3, NULL);

    vTaskStartScheduler();

    while (1);
}
