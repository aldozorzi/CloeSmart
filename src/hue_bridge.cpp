// hue_bridge.cpp
// Emulazione Philips Hue Bridge per Alexa locale
// Espone "Stufa" come luce on/off. Chiama processCommand() esistente.

#include <Arduino.h>
#include <Espalexa.h>
#include <WiFiUdp.h>
#include "command_handler.h"
#include "localization.h"
#include "config.h"
#include "hue_bridge.h"

static Espalexa espalexa;

// Callback quando Alexa invia comando on/off
void hueCallback(uint8_t brightness, uint32_t rgb) {
  bool state = (brightness > 0);
  LOG(String("Hue cmd: ") + DEVICE_NAME + " -> " + (state ? "ON" : "OFF"));
  String cmd = state ? CMD_ON : CMD_OFF;
  processCommand(cmd);
}

// SSDP responder per M-SEARCH Hue bridge
static void handleSSDP(WiFiUDP &udp) {
  int packetSize = udp.parsePacket();
  if (packetSize <= 0) return;
  
  char packetBuffer[512];
  int len = udp.read(packetBuffer, sizeof(packetBuffer) - 1);
  if (len <= 0) return;
  packetBuffer[len] = '\0';
  String req = String(packetBuffer);
  
  // Check for M-SEARCH
  if (req.indexOf("M-SEARCH") < 0 || req.indexOf("ssdp:discover") < 0) return;
  
  // Check ST header for Hue bridge types
  bool match = req.indexOf("upnp:rootdevice") >= 0 ||
               req.indexOf("urn:schemas-upnp-org:device:basic:1") >= 0 ||
               req.indexOf("urn:schemas-upnp-org:device:Basic:1") >= 0 ||
               req.indexOf("ssdp:all") >= 0;
  
  if (!match) return;
  
  IPAddress remoteIP = udp.remoteIP();
  int remotePort = udp.remotePort();
  
  String ip = WiFi.localIP().toString();
  String uuid = "uuid:2f402f80-da50-11e1-9b23-aca704b7f6e0";
  
  String response = "HTTP/1.1 200 OK\r\n"
                    "CACHE-CONTROL: max-age=1800\r\n"
                    "EXT:\r\n"
                    "LOCATION: http://" + ip + "/description.xml\r\n"
                    "SERVER: Linux/3.14.0 UPnP/1.0 IpBridge/1.24.0\r\n"
                    "ST: upnp:rootdevice\r\n"
                    "USN: " + uuid + "::upnp:rootdevice\r\n"
                    "\r\n";
  
  udp.beginPacket(remoteIP, remotePort);
  udp.print(response);
  udp.endPacket();
  
  // Also send for basic device type
  response.replace("ST: upnp:rootdevice", "ST: urn:schemas-upnp-org:device:basic:1");
  response.replace("USN: " + uuid + "::upnp:rootdevice", "USN: " + uuid + "::urn:schemas-upnp-org:device:basic:1");
  udp.beginPacket(remoteIP, remotePort);
  udp.print(response);
  udp.endPacket();
  
  LOG("Hue SSDP: Responded to M-SEARCH from " + remoteIP.toString());
}

// Separate SSDP responder task for Hue bridge discovery
void taskHueSSDP(void *pvParameters) {
  LOG("Hue SSDP responder task started.");
  
  WiFiUDP udp;
  if (!udp.beginMulticast(IPAddress(239, 255, 255, 250), 1900)) {
    LOG("Hue SSDP: Failed to join multicast group");
    vTaskDelete(NULL);
    return;
  }
  LOG("Hue SSDP: Listening on 239.255.255.250:1900");
  
  char packetBuffer[512];
  for (;;) {
    int packetSize = udp.parsePacket();
    if (packetSize > 0) {
      int len = udp.read(packetBuffer, sizeof(packetBuffer) - 1);
      if (len > 0) {
        packetBuffer[len] = '\0';
        String req = String(packetBuffer);
        
        if (req.indexOf("M-SEARCH") >= 0 && req.indexOf("ssdp:discover") >= 0) {
          bool match = req.indexOf("upnp:rootdevice") >= 0 ||
                       req.indexOf("urn:schemas-upnp-org:device:basic:1") >= 0 ||
                       req.indexOf("urn:schemas-upnp-org:device:Basic:1") >= 0 ||
                       req.indexOf("ssdp:all") >= 0;
          
          if (match) {
            IPAddress remoteIP = udp.remoteIP();
            int remotePort = udp.remotePort();
            
            String ip = WiFi.localIP().toString();
            String uuid = "uuid:2f402f80-da50-11e1-9b23-aca704b7f6e0";
            
            String response = "HTTP/1.1 200 OK\r\n"
                              "CACHE-CONTROL: max-age=1800\r\n"
                              "EXT:\r\n"
                              "LOCATION: http://" + ip + "/description.xml\r\n"
                              "SERVER: Linux/3.14.0 UPnP/1.0 IpBridge/1.24.0\r\n"
                              "ST: upnp:rootdevice\r\n"
                              "USN: " + uuid + "::upnp:rootdevice\r\n"
                              "\r\n";
            
            udp.beginPacket(remoteIP, remotePort);
            udp.print(response);
            udp.endPacket();
            
            response.replace("ST: upnp:rootdevice", "ST: urn:schemas-upnp-org:device:basic:1");
            response.replace("USN: " + uuid + "::upnp:rootdevice", "USN: " + uuid + "::urn:schemas-upnp-org:device:basic:1");
            udp.beginPacket(remoteIP, remotePort);
            udp.print(response);
            udp.endPacket();
            
            LOG("Hue SSDP: Responded to M-SEARCH from " + remoteIP.toString());
          }
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void taskHueBridge(void *pvParameters) {
  LOG("Hue Bridge (Espalexa) task started.");

  espalexa.addDevice(DEVICE_NAME, hueCallback);
  espalexa.begin();
  LOG("Hue Bridge: Espalexa started on port 80");

  for (;;) {
    espalexa.loop();
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}