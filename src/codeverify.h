#ifndef CODEVERIFY_H
#define CODEVERIFY_H
#include <mosquitto.h>
/*
验证码
*/

// MQTT 主题
#define MQTT_SERVER "8.148.180.246"
#define MQTT_PORT   1883
#define TOPIC_REQ   "device/request_code"
#define TOPIC_RECV  "device/recv_code"
#define TOPIC_REQ  "device/request_code"
#define TOPIC_RECV "device/recv_code"

extern struct mosquitto *mosq;
extern char received_code[7];

void on_message(struct mosquitto *mosq, void *userdata, const struct mosquitto_message *msg);

void mqtt_init();

#endif