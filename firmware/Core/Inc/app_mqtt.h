/*
 * app_mqtt.h
 *
 *  Created on: Nov 27, 2026
 *      Author: User
 */

#ifndef INC_APP_MQTT_H_
#define INC_APP_MQTT_H_

void AppMqtt_Start(void);    // asynchronous connection to the broker.
int  AppMqtt_IsConnected(void);  /* 1 = connect, 0 = disconnect */

int AppMqtt_Publish(const char *topic, const char *payload);

#endif /* INC_APP_MQTT_H_ */



