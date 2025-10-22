#include "lvgl/lvgl.h"
#include "lvgl/demos/lv_demos.h"
#include "codeverify.h"
#include <stdio.h>
#include "ui.h"
#include <mosquitto.h>
/*
验证码
*/

//定义服务器
struct mosquitto *mosq = NULL;
char received_code[7] = {0};

// 处理服务器发来的验证码
void on_message(struct mosquitto *mosq, void *userdata, const struct mosquitto_message *msg)
{
    if(strcmp(msg->topic, TOPIC_RECV) == 0) {
        strncpy(received_code, (char*)msg->payload, msg->payloadlen);
        received_code[msg->payloadlen] = '\0';
        printf("[终端] 收到验证码: %s\n", received_code);
    }
}

void mqtt_init()
{
    mosquitto_lib_init();
    mosq = mosquitto_new(NULL, true, NULL);
    mosquitto_message_callback_set(mosq, on_message);

    if (mosquitto_connect(mosq, MQTT_SERVER, MQTT_PORT, 60) != MOSQ_ERR_SUCCESS) {
        fprintf(stderr, "[终端] 连接 MQTT 失败\n");
        exit(1);
    }
    
    mosquitto_subscribe(mosq, NULL, TOPIC_RECV, 0);
    mosquitto_loop_start(mosq); // 开启一个线程处理收发
}
