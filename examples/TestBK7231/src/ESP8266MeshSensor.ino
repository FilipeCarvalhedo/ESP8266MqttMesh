#include <WiFi.h>

#include <ESP8266MQTTMesh.h>

// Set WiFi credentials
#define WIFI_SSID "RainesStar"
#define WIFI_PASS "xxxxxxxxxxx"

// Set AP credentials
#define AP_SSID "ESP8266"
#define AP_PASS "magicword"

void setup()
{
  // Setup serial port
  Serial1.begin(115200);
  Serial1.println();

  // Begin Access Point
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID, AP_PASS);

  // Begin WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  // Connecting to WiFi...
  Serial1.print("Connecting to ");
  Serial1.print(WIFI_SSID);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(100);
    Serial1.print(".");
  }

  // Connected to WiFi
  Serial1.println();
  Serial1.println("Connected!");
  Serial1.print("IP address for network ");
  Serial1.print(WIFI_SSID);
  Serial1.print(" : ");
  Serial1.println(WiFi.localIP());
  Serial1.print("IP address for network ");
  Serial1.print(AP_SSID);
  Serial1.print(" : ");
  Serial1.print(WiFi.softAPIP());
}

void loop()
{
  // put your main code here, to run repeatedly:
}
