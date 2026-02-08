#ifndef MQTT_COMM_H
#define MQTT_COMM_H

#include <stdbool.h>
#include <stdint.h>
#include "lwip/ip_addr.h"

// Funções principais do MQTT com TLS
bool mqtt_comm_connect(ip_addr_t* broker_ip, const u8_t* ca_cert, size_t ca_len);
bool mqtt_comm_publish(const char *topic, const char *payload);
void mqtt_comm_disconnect(void);

extern volatile bool mqttConnected;

#endif // MQTT_COMM_H
