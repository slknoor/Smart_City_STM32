/*
 * app_mqtt.c
 *
 */
#include "app_mqtt.h"
#include "lwip/apps/mqtt.h"
#include "lwip/tcpip.h"      /* LOCK_TCPIP_CORE */
#include "stm32f4xx_hal.h"   /* LED */
#include <string.h>          /* memset */


/* ---------------------- CONFIGURATION ------------------------- */
#define MQTT_CLIENT_ID     "stm32_car1"
#define MQTT_BROKER_PORT   1883
#define MQTT_KEEPALIVE_S   60          /* send a PINGREQ when idle for 60 s */
#define TOPIC_STATUS       "car/status"

#define LED_MQTT_PORT      GPIOD
#define LED_MQTT_PIN       GPIO_PIN_12 /* green = MQTT session up */


static mqtt_client_t *s_client = NULL;

/* ---------------------- CALLBACK (tcpip_thread) ------------------------ */
static void mqtt_conn_cb(mqtt_client_t *client, void *arg,
                         mqtt_connection_status_t status)
{
   (void)arg;

  if (status == MQTT_CONNECT_ACCEPTED) {
	  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_SET);
	  static const char online[] = "online";

	     mqtt_publish(client, TOPIC_STATUS, online, sizeof(online) - 1U,  1 /* QoS */, 1 /* retain */, NULL, NULL);

  } else {
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_RESET);
  }
}


/* ---------------- PUBLIC API (called from our task) ---------------- */
void AppMqtt_Start(void)
{
  ip_addr_t broker;
  struct mqtt_connect_client_info_t ci;
  err_t err;

  IP_ADDR4(&broker, 192, 168, 137, 1);

  memset(&ci, 0, sizeof(ci));
  ci.client_id  = MQTT_CLIENT_ID;
  ci.keep_alive = 60;                   // a pick inside 60 sec

  ci.will_topic  = TOPIC_STATUS;
  ci.will_msg    = "offline";
  ci.will_qos    = 1;
  ci.will_retain = 1;


  LOCK_TCPIP_CORE();

  if (s_client == NULL) {
    s_client = mqtt_client_new();
  }

  if (s_client != NULL) {
	mqtt_disconnect(s_client);
    err = mqtt_client_connect(s_client, &broker, 1883, mqtt_conn_cb, NULL, &ci);
    if (err != ERR_OK) {
      HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_RESET);
    }
  }

  UNLOCK_TCPIP_CORE();
}

int AppMqtt_IsConnected(void)
{
  int connected  = 0;
  LOCK_TCPIP_CORE();
  if (s_client != NULL) {
	  connected = mqtt_client_is_connected(s_client);
  }
  UNLOCK_TCPIP_CORE();
  return connected;
}



int AppMqtt_Publish(const char *topic, const char *payload)
{
  err_t  err = ERR_CONN;
  size_t len;

  if ((s_client == NULL) || (topic == NULL) || (payload == NULL)) {
    return -1;
  }

  /* The payload is bytes, not necessarily text, so the API needs the
   * length. Our payloads are text, so strlen() is fine here. */
  len = strlen(payload);
  if (len > 0xFFFFU) {
    return -1;
  }

  LOCK_TCPIP_CORE();
  if (mqtt_client_is_connected(s_client)) {
    /* QoS 0 + no retain: telemetry is sent often, so a lost sample is OK
     * and the next one replaces it. */
    err = mqtt_publish(s_client, topic, payload, (u16_t)len,
                       0 /* QoS */, 0 /* retain */, NULL, NULL);
  }
  UNLOCK_TCPIP_CORE();

  return (err == ERR_OK) ? 0 : -1;
}

