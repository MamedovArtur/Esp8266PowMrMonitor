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

  void challenge() {
    // Parallel browser requests must be able to answer the same challenge.
    // The core's requestAuthentication() replaces its sole nonce on every 401.
    const auto now = millis();
    if (_snonce.isEmpty() || now - issuedAt >= 60000) {
      issuedAt = now;
      requestAuthentication(DIGEST_AUTH, "PowMR");
      return;
    }
    String header = F("Digest realm=\"PowMR\", qop=\"auth\", nonce=\"");
    header += _snonce;
    header += F("\", opaque=\"");
    header += _sopaque;
    header += '"';
    sendHeader(F("WWW-Authenticate"), header);
    send(401, "text/plain", "Authentication required");
  }

private:
  uint32_t issuedAt = 0;
};
