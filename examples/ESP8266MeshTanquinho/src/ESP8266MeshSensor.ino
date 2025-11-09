/*
 *  Copyright (C) 2016 PhracturedBlue
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 *  HLW8012 code Copyright (C) 2016-2017 by Xose Pérez <xose dot perez at gmail dot com>
 */
/* See credentials.h.examle for contents of credentials.h */
#include "credentials.h"
#include "capabilities.h"
#include <ESP8266WiFi.h>
#include <FS.h>
#if HAS_DS18B20
#include <OneWire.h>
#include <DallasTemperature.h>
#endif
#if HAS_HLW8012
#include <HLW8012.h>
#endif

#include <ESP8266MQTTMesh.h>

#include <Servo.h>

#include "tanquinho.h"

Servo myservo;

#if HAS_DS18B20 && HAS_HLW8012
#define FIRMWARE_ID 0x4455
#elif HAS_DS18B20
#define FIRMWARE_ID 0x4454
#elif HAS_HLW8012
#define FIRMWARE_ID 0x4453
#else
#define FIRMWARE_ID 0x4452
#endif

#define FIRMWARE_VER "0.8.1"
// const char*  networks[]       = NETWORK_LIST;
const wifi_conn networks[] = {
    WIFI_CONN("RainesStar_D_2", "vR29bP9mDi", NULL, false),
    WIFI_CONN("bar", NETWORK_PASSWORD, "XX:XX:XX:XX:XX:XX", true),
    NULL};
const char *mesh_password = MESH_PASSWORD;
const char *mqtt_server = MQTT_SERVER;

ESP8266MQTTMesh mesh = ESP8266MQTTMesh::Builder(networks, mqtt_server)
                           .setVersion(FIRMWARE_VER, FIRMWARE_ID)
                           .setMeshPassword(mesh_password)
                           .build();

bool relayState = false;
bool stateChanged = false;
int heartbeat = 2000;
float temperature = 0.0;

void read_config();
void save_config();
void callback(const char *topic, const char *msg);
String build_json();

void setup()
{

    // pinMode(GREEN_LED, OUTPUT);
    // pinMode(RELAY,     OUTPUT);
    // pinMode(BUTTON,     INPUT);

    Serial.begin(115200);
    tanquinho_init();

    // delay(5000);
    // mesh.setCallback(callback);
    // mesh.begin();
    // // //mesh.setup will initialize the filesystem
    // if (SPIFFS.exists("/config")) {
    //     read_config();
    // }

    mesh.setCallback(callback);
    mesh.begin();

    // mesh.setup will initialize the filesystem
    if (SPIFFS.exists("/config"))
    {
        read_config();
    }

    ESP.wdtDisable();  // desativa primeiro, se já estiver ligado
    ESP.wdtEnable(WDTO_8S); // ativa o watchdog com timeout de 8 segundos
}

uint32 last_time = 0;
uint32_t last_time_on = 0;
uint8_t flag_on = 0;
uint8_t temp_count = 0;

void mqtt_loop()
{
    // ESP.wdtFeed(); // "Alimenta" o watchdog

    static unsigned long pressed = 0;
    static unsigned long lastSend = 0;
    static bool needToSend = false;

    unsigned long now = millis();

    if (stateChanged)
    {
        save_config();
        needToSend = true;
        stateChanged = false;
    }
    else if (now - lastSend > heartbeat)
    {
        needToSend = true;
    }
    if (!mesh.connected())
    {
        return;
    }
    if (needToSend)
    {
        lastSend = now;
        String data = build_json();
        mesh.publish("status", data.c_str());
        needToSend = false;
    }

    if (last_time + 1000 < now)
    // if(pos == 1)
    {
        if (temp_count++ >= 10)
        {
            temp_count = 0;
        }
        // uint8_t state = tanquinho_get_state();
        // Serial.println("Test");

        // pos = 0;

        last_time = now;
    }

    if (flag_on)
    {
        if (last_time_on + 200 < now)
        {
            flag_on = 0;
        }
    }
}

void loop()
{
    ESP.wdtFeed(); // "Alimenta" o watchdog

    mqtt_loop();
    tanquinho_update();
}

void callback(const char *topic, const char *msg)
{
    if (0 == strcmp(topic, "heartbeat"))
    {
        unsigned int hb = strtoul(msg, NULL, 10);
        if (hb > 10000)
        {
            heartbeat = hb;
            save_config();
        }
    }
    else if (0 == strcmp(topic, "state"))
    {
        bool nextState = strtoul(msg, NULL, 10) ? true : false;
        if (relayState != nextState)
        {
            relayState = nextState;
            //    digitalWrite(RELAY, relayState);
            stateChanged = true;
        }
    }
}

String build_json()
{
    uint16_t mode;
    uint16_t water;
    uint8_t capacity;
    tanquinho_get_data(&mode, &water, &capacity);

    String msg = "{";
    msg += " \"Millis\":" + String(millis());
    msg += ",";
    msg += "\"Stage\":" + String(tanquinho_get_state());
    msg += ",";
    msg += "\"Mode\":" + String(mode);
    msg += ",";
    msg += "\"Water\":" + String(water);
    msg += ",";
    msg += "\"Cap\":" + String(water);
    msg += "}";
    return msg;
}

void read_config()
{
    File f = SPIFFS.open("/config", "r");
    if (!f)
    {
        Serial.println("Failed to read config");
        return;
    }
    while (f.available())
    {
        char s[32];
        char key[32];
        const char *value;
        s[f.readBytesUntil('\n', s, sizeof(s) - 1)] = 0;
        if (!ESP8266MQTTMesh::keyValue(s, '=', key, sizeof(key), &value))
        {
            continue;
        }
        if (0 == strcmp(key, "RELAY"))
        {
            relayState = value[0] == '0' ? 0 : 1;
        }
        else if (0 == strcmp(key, "HEARTBEAT"))
        {
            heartbeat = atoi(value);
            if (heartbeat < 1000)
            {
                heartbeat = 1000;
            }
            else if (heartbeat > 60 * 60 * 1000)
            {
                heartbeat = 5 * 60 * 1000;
            }
        }
    }
    f.close();
}

void save_config()
{
    File f = SPIFFS.open("/config", "w");
    if (!f)
    {
        Serial.println("Failed to write config");
        return;
    }
    f.print("RELAY=" + String(relayState ? "1" : "0") + "\n");
    f.print("HEARTBEAT=" + String(heartbeat) + "\n");
    f.close();
}
