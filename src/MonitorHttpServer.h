#pragma once
#include <ESP8266WebServer.h>

class MonitorHttpServer : public ESP8266WebServer {
public:
  using ESP8266WebServer::ESP8266WebServer;

  WiFiClient takeHistoryClient() {
    WiFiClient socket=_currentClient;
    _currentClient=WiFiClient();
    _responseHeaders="";
    _chunked=false;
    return socket;
  }
};
