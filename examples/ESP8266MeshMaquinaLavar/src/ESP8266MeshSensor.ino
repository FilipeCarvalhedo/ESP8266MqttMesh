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
// #include <FS.h>
#include "SPISlave.h"

#include <ESP8266MQTTMesh.h>

#if HAS_DS18B20 && HAS_HLW8012
    #define      FIRMWARE_ID        0x4455
#elif HAS_DS18B20
    #define      FIRMWARE_ID        0x4454
#elif HAS_HLW8012
    #define      FIRMWARE_ID        0x4453
#else
    #define      FIRMWARE_ID        0x4452
#endif

#define      FIRMWARE_VER       "0.8.1"
//const char*  networks[]       = NETWORK_LIST;
const wifi_conn networks[] = {
    WIFI_CONN("RainesStar", NETWORK_PASSWORD, NULL, false),
    WIFI_CONN("bar", NETWORK_PASSWORD, "XX:XX:XX:XX:XX:XX", true),
    NULL
};
const char*  mesh_password    = MESH_PASSWORD;
const char*  mqtt_server      = MQTT_SERVER;


#define MAQUINA_LAVAR_DATA 13
#define MAQUINA_LAVAR_CLK 14
#define MAQUINA_LAVAR_SW 16
#define MAQUINA_LAVAR_LATCH 5

#define MAQUINA_LAVAR_SW_ON 13
#define MAQUINA_LAVAR_LED_ON 0
#define MAQUINA_LAVAR_LED_STATE_1 4
#define MAQUINA_LAVAR_LED_STATE_2 16
#define MAQUINA_LAVAR_LED_STATE_3 14
#define MAQUINA_LAVAR_LED_STATE_4 5
#define MAQUINA_LAVAR_LED_STATE_5 12
#define MAQUINA_LAVAR_LED_STATE_6 15


typedef struct
{
    uint16_t nothing:1;
    uint16_t btn_on:1;
    uint16_t turbo_agit:1;
    uint16_t btn_turbo_dry:1;
    uint16_t btn_recycle:1;
    uint16_t turbo_dry:1;
    uint16_t recycle:1;
    uint16_t btn_avance:1;
    uint16_t state:6;
    uint16_t on:1;
    uint16_t btn_turbo_agit:1;
    
}maquina_lavar_state_t;


ESP8266MQTTMesh mesh = ESP8266MQTTMesh::Builder(networks, mqtt_server)
                     .setVersion(FIRMWARE_VER, FIRMWARE_ID)
                     .setMeshPassword(mesh_password)
                     .build();

bool relayState = false;
bool stateChanged = false;
int  heartbeat  = 2000;
float temperature = 0.0;

static maquina_lavar_state_t state;

volatile uint16_t maquina_lavar_state = 0;

volatile double maquina_lavar_clknum = 0;
volatile double maquina_lavar_latchnum = 0;

void read_config();
void save_config();
void callback(const char *topic, const char *msg);
String build_json();

double capacity;

volatile uint16_t maquina_lavar_buffer = 0;
volatile uint8_t pos = 0;
volatile uint8_t first_pin = 1;

uint8_t buffer[32];

uint16_t buffer_try[100];
uint8_t buffer_count = 0;


const int length = 2;              // length of packet minus the first byte
uint8_t data_spi[length];               // raw data received
volatile bool data_ready = false;   // set by HSPI interrupt handler when data is received

uint16_t samples;
uint16_t new_readings;

#include "hspi_slave.h"
#include "esp8266_peri.h"
#include "ets_sys.h"

void setup() {
  
    mesh.setCallback(callback);
    mesh.begin();

    

    //mesh.setup will initialize the filesystem
    if (SPIFFS.exists("/config")) {
        read_config();
    }
    // Serial.println("config end");

    pinMode(MAQUINA_LAVAR_DATA, INPUT);
    pinMode(MAQUINA_LAVAR_CLK, INPUT);
    pinMode(MAQUINA_LAVAR_SW, INPUT);
    pinMode(MAQUINA_LAVAR_LATCH, INPUT);

    pinMode(MAQUINA_LAVAR_SW_ON, OUTPUT);
    digitalWrite(MAQUINA_LAVAR_SW_ON, LOW);

    // pinMode(MAQUINA_LAVAR_LED_ON, INPUT_PULLUP);

    

    // attachInterrupt(MAQUINA_LAVAR_CLK, maquina_lavar_clk_handler, FALLING);
    // attachInterrupt(MAQUINA_LAVAR_LATCH,  maquina_lavar_latch_handler,  CHANGE);

    // pinMode(15, OUTPUT);
    // digitalWrite(15, HIGH);

    memset(&state, 0, sizeof(uint16_t));
}


uint32 last_time = 0;

uint32_t last_time_on = 0;
uint8_t flag_on = 0;

maquina_lavar_state_t temp_state;
uint8_t temp_count = 0;

uint16_t get_state()
{
    uint16_t state = 0;
    state |= digitalRead(MAQUINA_LAVAR_LED_STATE_1) << 0;
    state |= digitalRead(MAQUINA_LAVAR_LED_STATE_2) << 1;
    state |= digitalRead(MAQUINA_LAVAR_LED_STATE_3) << 2;
    state |= digitalRead(MAQUINA_LAVAR_LED_STATE_4) << 3;
    state |= digitalRead(MAQUINA_LAVAR_LED_STATE_5) << 4;
    state |= digitalRead(MAQUINA_LAVAR_LED_STATE_6) << 5;

    return state; 
}

void loop() {
    static unsigned long pressed = 0;
    static unsigned long lastSend = 0;
    static bool needToSend = false;

    unsigned long now = millis();

    if (stateChanged) {
        save_config();
        needToSend = true;
        stateChanged = false;
    } else if (now - lastSend > heartbeat) {
        needToSend = true;
    }
    if (! mesh.connected()) {
        return;
    }
    if (needToSend) {
        lastSend = now;
        String data = build_json();
        mesh.publish("status", data.c_str());
        needToSend = false;
    }   

    if(last_time + 100 < now)
    // if(pos == 1)
    {
        // temp_state.on |= digitalRead(MAQUINA_LAVAR_LED_ON);
        // state.state = digitalRead(MAQUINA_LAVAR_LED_ON);

        // uint8_t state = 0;

        // state.state = 0;
        
        temp_state.state |= digitalRead(MAQUINA_LAVAR_LED_STATE_1) << 0;
        temp_state.state |= digitalRead(MAQUINA_LAVAR_LED_STATE_2) << 1;
        temp_state.state |= digitalRead(MAQUINA_LAVAR_LED_STATE_3) << 2;
        temp_state.state |= digitalRead(MAQUINA_LAVAR_LED_STATE_4) << 3;
        temp_state.state |= digitalRead(MAQUINA_LAVAR_LED_STATE_5) << 4;
        temp_state.state |= digitalRead(MAQUINA_LAVAR_LED_STATE_6) << 5;
        

        if(temp_count++ >= 10)
        {
            if(temp_state.state)
            {
                temp_state.on = 1;
            }
            else
            {
                temp_state.on = 0;
            }
        
            memcpy(&state, &temp_state, sizeof(state));
            memset(&temp_state, 0, sizeof(temp_state));
            temp_count = 0;

        }

        // pos = 0;

         last_time = now;
    }

    if(flag_on)
    {
        if(last_time_on + 200 < now)
       {
            digitalWrite(MAQUINA_LAVAR_SW_ON, LOW); 
            flag_on = 0;
       }
    }

    // sync_isr();
}

void callback(const char *topic, const char *msg) {
    if (0 == strcmp(topic, "heartbeat")) {
       unsigned int hb = strtoul(msg, NULL, 10);
       if (hb > 10000) {
           heartbeat = hb;
           save_config();
       }
    }
    else if (0 == strcmp(topic, "state")) {
       bool nextState = strtoul(msg, NULL, 10) ? true : false;
       if (relayState != nextState) {
           relayState = nextState;
        //    digitalWrite(RELAY, relayState);
           stateChanged = true;
       }
    }
    else if (0 == strcmp(topic, "send")) {
        if(0 == strcmp(msg, "on"))
        {

            // uint8_t state_on = digitalRead(MAQUINA_LAVAR_LED_ON);
            if(state.on == 0)
            {
                digitalWrite(MAQUINA_LAVAR_SW_ON, HIGH);
                last_time_on = millis();
                flag_on = 1;
            }

        
            // light(0xFF,0xFF,0xFF);
            // rgb_state = RGB_STATE_ON;
            

        }
        else if(0 == strcmp(msg, "off"))
        {
            // light(0,0,0);
            // rgb_state = RGB_STATE_OFF;
            // digitalWrite(MAQUINA_LAVAR_SW_ON, LOW);

            // uint8_t state_on = digitalRead(MAQUINA_LAVAR_LED_ON);
            if(state.on)
            {
                digitalWrite(MAQUINA_LAVAR_SW_ON, HIGH);
                last_time_on = millis();
                flag_on = 1;
            }
         

        }
    }
}

String build_json() {
    String msg = "{";
    // msg += " \"relay\":\"" + String(relayState ? "ON" : "OFF") + "\"";
    // msg += ", \"capacity\":" + String(capacity, 3);
    // msg += ", \"state\":" + String(maquina_lavar_state, 3);
    // msg += ", \"clknum\":" + String(maquina_lavar_clknum, 3);
    // msg += ", \"latchnum\":" + String(maquina_lavar_latchnum, 0);
    msg += " \"Millis\":" + String(millis());
    msg += ", \"On\":" + String(state.on);
    msg += ", \"State\":" + String(state.state);
    // msg += ", \"Recycle\":" + String(state.recycle);
    // msg += ", \"Turbo Dry\":" + String(state.turbo_dry);
    // msg += ", \"Turbo Agit\":" + String(state.turbo_agit);

    // msg += ", \"Read\":" + String(digitalRead(MAQUINA_LAVAR_DATA));

    msg += "}";
    return msg;
}

void read_config() {
    File f = SPIFFS.open("/config", "r");
    if (! f) {
        // Serial.println("Failed to read config");
        return;
    }
    while(f.available()) {
        char s[32];
        char key[32];
        const char *value;
        s[f.readBytesUntil('\n', s, sizeof(s)-1)] = 0;
        if (! ESP8266MQTTMesh::keyValue(s, '=', key, sizeof(key), &value)) {
            continue;
        }
        if (0 == strcmp(key, "RELAY")) {
            relayState = value[0] == '0' ? 0 : 1;
        }
        else if (0 == strcmp(key, "HEARTBEAT")) {
            heartbeat = atoi(value);
            if (heartbeat < 1000) {
                heartbeat = 1000;
            } else if (heartbeat > 60 * 60 * 1000) {
                heartbeat = 5 * 60 * 1000;
            }
        }
    }
    f.close();
}

void save_config() {
    File f = SPIFFS.open("/config", "w");
    if (! f) {
        // Serial.println("Failed to write config");
        return;
    }
    f.print("RELAY=" + String(relayState ? "1" : "0") + "\n");
    f.print("HEARTBEAT=" + String(heartbeat) + "\n");
    f.close();
}
