#include "headers/mqtt_comm.h"
#include "headers/certificates.h"
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "lwip/altcp_tls.h"
#include "lwip/dns.h"
#include "lwip/ip_addr.h"
#include "lwip/err.h"
#include "lwip/altcp.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static struct altcp_pcb* mqtt_pcb = NULL;
volatile bool mqttConnected = false;

typedef struct {
    struct altcp_tls_config* config;
    bool connected;
    u16_t acknowledged;
} mqtt_cb_arg_t;

// Protótipos de callbacks
static void mqtt_altcp_err(void *arg, err_t err);
static err_t mqtt_altcp_recv(void *arg, struct altcp_pcb* pcb, struct pbuf* p, err_t err);
static err_t mqtt_altcp_sent(void *arg, struct altcp_pcb* pcb, u16_t len);
static err_t mqtt_altcp_connect(void *arg, struct altcp_pcb* pcb, err_t err);
static err_t mqtt_altcp_poll(void *arg, struct altcp_pcb* pcb);
void altcp_free_pcb(struct altcp_pcb *pcb);

bool mqtt_comm_connect(ip_addr_t* broker_ip, const u8_t* ca_cert, size_t ca_len) {
    printf("[MQTT CONNECT] Início da mqtt_comm_connect\n");

    if (!broker_ip || !ca_cert) {
        printf("[MQTT CONNECT] broker_ip ou ca_cert inválido\n");
        return false;
    }

    cyw43_arch_lwip_begin();
    // struct altcp_tls_config* config = altcp_tls_create_config_client(ca_cert, ca_len);
    struct altcp_tls_config *config = altcp_tls_create_config_client(NULL, 0);
    cyw43_arch_lwip_end();

    if (!config) {
        printf("[MQTT CONNECT] altcp_tls_create_config_client retornou NULL\n");
        return false;
    }
    printf("[MQTT CONNECT] TLS config criado: %p\n", (void*)config);

    cyw43_arch_lwip_begin();
    mqtt_pcb = altcp_tls_new(config, IPADDR_TYPE_V4);
    cyw43_arch_lwip_end();

    if (!mqtt_pcb) {
        printf("[MQTT CONNECT] altcp_tls_new falhou\n");
        altcp_tls_free_config(config);
        return false;
    }
    printf("[MQTT CONNECT] altcp_tls_new OK: mqtt_pcb=%p\n", (void*)mqtt_pcb);

    mqtt_cb_arg_t* arg = malloc(sizeof(mqtt_cb_arg_t));
    if (!arg) {
        printf("[MQTT CONNECT] malloc arg falhou\n");
        altcp_free_pcb(mqtt_pcb);
        altcp_tls_free_config(config);
        return false;
    }

    arg->config = config;
    arg->connected = false;
    arg->acknowledged = 0;

    cyw43_arch_lwip_begin();
    altcp_arg(mqtt_pcb, arg);
    altcp_err(mqtt_pcb, mqtt_altcp_err);
    altcp_poll(mqtt_pcb, mqtt_altcp_poll, 100);
    altcp_sent(mqtt_pcb, mqtt_altcp_sent);
    altcp_recv(mqtt_pcb, mqtt_altcp_recv);
    cyw43_arch_lwip_end();

    printf("[MQTT CONNECT] Iniciando altcp_connect para %s:%d\n", ipaddr_ntoa(broker_ip), 8883);
    cyw43_arch_lwip_begin();
    err_t err = altcp_connect(mqtt_pcb, broker_ip, 8883, mqtt_altcp_connect);
    cyw43_arch_lwip_end();

    if (err != ERR_OK) {
        printf("[MQTT CONNECT] altcp_connect retornou erro %d\n", err);
        free(arg);
        altcp_free_pcb(mqtt_pcb);
        altcp_tls_free_config(config);
        return false;
    }

    // Espera o callback de conexão
    while (!arg->connected) {
        sleep_ms(50);
    }

    mqttConnected = true;
    printf("[MQTT CONNECT] Conexão TCP+TLS estabelecida ✅\n");
    return true;
}

bool mqtt_comm_publish(const char *topic, const char *payload) {
    if (!mqtt_pcb || !topic || !payload) return false;

    uint8_t buffer[256];
    size_t topic_len = strlen(topic);
    size_t payload_len = strlen(payload);
    if (topic_len + payload_len + 4 > sizeof(buffer)) return false;

    buffer[0] = 0x30; // PUBLISH
    size_t rem_len = 2 + topic_len + payload_len;
    buffer[1] = (uint8_t)rem_len;
    buffer[2] = (uint8_t)(topic_len >> 8);
    buffer[3] = (uint8_t)(topic_len & 0xFF);
    memcpy(&buffer[4], topic, topic_len);
    memcpy(&buffer[4 + topic_len], payload, payload_len);
    size_t total_len = 4 + topic_len + payload_len;

    cyw43_arch_lwip_begin();
    err_t err = altcp_write(mqtt_pcb, buffer, total_len, 0);
    if (err == ERR_OK) altcp_output(mqtt_pcb);
    cyw43_arch_lwip_end();

    return (err == ERR_OK);
}

void mqtt_comm_disconnect(void) {
    if (!mqtt_pcb) return;

    mqtt_cb_arg_t* arg = (mqtt_cb_arg_t*)mqtt_pcb->arg;
    cyw43_arch_lwip_begin();
    altcp_close(mqtt_pcb);
    cyw43_arch_lwip_end();

    if (arg) {
        if (arg->config) altcp_tls_free_config(arg->config);
        free(arg);
    }

    mqtt_pcb = NULL;
    mqttConnected = false;
}

// =================== CALLBACKS ===================

static void mqtt_altcp_err(void *arg, err_t err) {
    printf("[MQTT] altcp_err called err=%d\n", err);
    mqtt_cb_arg_t* cb = (mqtt_cb_arg_t*)arg;
    if (cb) {
        if (cb->config) altcp_tls_free_config(cb->config);
        free(cb);
    }
    mqtt_pcb = NULL;
    mqttConnected = false;
}

static err_t mqtt_altcp_recv(void *arg, struct altcp_pcb* pcb, struct pbuf* p, err_t err) {
    if (!p) return ERR_OK;

    printf("[MQTT] altcp_recv data (tot_len=%u)\n", (unsigned)p->tot_len);

    struct pbuf* head = p;
    while (p) {
        for (uint16_t i = 0; i < p->len; i++) putchar(((uint8_t*)p->payload)[i]);
        p = p->next;
    }
    altcp_recved(pcb, head->tot_len);
    pbuf_free(head);
    return ERR_OK;
}

static err_t mqtt_altcp_sent(void *arg, struct altcp_pcb* pcb, u16_t len) {
    mqtt_cb_arg_t* cb = (mqtt_cb_arg_t*)arg;
    if (cb) cb->acknowledged = len;
    return ERR_OK;
}

static err_t mqtt_altcp_connect(void *arg, struct altcp_pcb *pcb, err_t err) {
    mqtt_cb_arg_t *cb = (mqtt_cb_arg_t*)arg;

    if (err != ERR_OK) {
        cb->connected = false;
        return ERR_OK;
    }

    cb->connected = true;

    // Envia MQTT CONNECT
    const char *clientId = "bitdog1abs";
    const char *username = "hivemq.webclient.1770413027433";
    const char *password = "4oY@6vnm#O%DE2NL&r9i";
    uint16_t keepalive = 60;

    uint8_t buffer[256];
    size_t len = 0;

    buffer[len++] = 0x10;
    size_t rem_len_pos = len++;
    buffer[len++] = 0x00;
    buffer[len++] = 0x04;
    memcpy(&buffer[len], "MQTT", 4);
    len += 4;
    buffer[len++] = 0x04;
    buffer[len++] = 0xC2;
    buffer[len++] = (uint8_t)(keepalive >> 8);
    buffer[len++] = (uint8_t)(keepalive & 0xFF);

    buffer[len++] = (uint8_t)(strlen(clientId) >> 8);
    buffer[len++] = (uint8_t)(strlen(clientId) & 0xFF);
    memcpy(&buffer[len], clientId, strlen(clientId));
    len += strlen(clientId);

    buffer[len++] = (uint8_t)(strlen(username) >> 8);
    buffer[len++] = (uint8_t)(strlen(username) & 0xFF);
    memcpy(&buffer[len], username, strlen(username));
    len += strlen(username);

    buffer[len++] = (uint8_t)(strlen(password) >> 8);
    buffer[len++] = (uint8_t)(strlen(password) & 0xFF);
    memcpy(&buffer[len], password, strlen(password));
    len += strlen(password);

    size_t rem_len = len - (rem_len_pos + 1);
    buffer[rem_len_pos] = (uint8_t)rem_len;

    cyw43_arch_lwip_begin();
    altcp_write(pcb, buffer, len, 0);
    altcp_output(pcb);
    cyw43_arch_lwip_end();

    return ERR_OK;
}

static err_t mqtt_altcp_poll(void *arg, struct altcp_pcb* pcb) {
    return ERR_OK;
}

// Função auxiliar para fechar PCB
void altcp_free_pcb(struct altcp_pcb *pcb) {
    if (!pcb) return;
    cyw43_arch_lwip_begin();
    err_t err = altcp_close(pcb);
    cyw43_arch_lwip_end();
    while (err != ERR_OK) {
        sleep_ms(100);
        cyw43_arch_lwip_begin();
        err = altcp_close(pcb);
        cyw43_arch_lwip_end();
    }
}
