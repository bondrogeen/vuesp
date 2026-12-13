#include "./webserver.h"

#include "../const/features.h"
#include "../files/files_web.h"
#include "../tasks/tasks.h"
#include "../utils/log.h"
#if VUESP_STORAGE && VUESP_STORAGE_SD
#include "../storage/storage_web.h"
#endif
#if VUESP_SCRIPT
#include "../runner/bytecode/BytecodeHttp.h"
#include "../runner/bytecode/ScriptProtocol.h"
#endif

#if VUESP_MODBUS
#include "../modbus/modbus.h"
#include "../modbus/modbus_raw.h"
#endif

#if VUESP_SERIAL
#include "../serial/serial.h"
#endif

AsyncWebServer server(80);
AsyncWebSocket ws("/esp");

Ping ping = {KEY_PING};
Progress progress = {KEY_PROGRESS, 5, 0, 0, 0};

uint32_t clientID = 0;
uint32_t lastTime = 0;
uint32_t lastCleanup = 0;
uint32_t lastProgress = 0;

// Upload progress is throttled: a large file must not flood every client with
// a frame per chunk. PING stays at 1 s as the liveness heartbeat.
#define PROGRESS_MIN_INTERVAL_MS 250
#define CLEANUP_INTERVAL_MS 1000

#if VUESP_MODBUS
// Modbus profile and fragmented message buffers: about 14 KB of static RAM,
// so they only exist when the feature is enabled.
static uint8_t profileBuffer[sizeof(ModbusProfile)];
static size_t profileLen = 0;
static bool profileActive = false;
static uint8_t fragmentBuffer[1024];
static size_t fragmentLen = 0;
static uint8_t fragmentTask = 0xFF;
static bool fragmentActive = false;
#endif

static AsyncAuthenticationMiddleware basicAuth;
static AsyncCorsMiddleware cors;

const char* status(uint8_t state) {
  return (state) ? "{\"state\":true}" : "{\"state\":false}";
}

uint8_t wsClientCount() {
  return (uint8_t)ws.count();
}

void wsSend(uint8_t* message, size_t len) {
  if (message == nullptr || len == 0) return;
  if (clientID && ws.hasClient(clientID)) {
    ws.binary(clientID, message, len);
  }
}

void wsSendAll(uint8_t* message, size_t len) {
  if (message == nullptr || len == 0) return;
  ws.binaryAll(message, len);
}

void wsSendTo(uint32_t id, uint8_t* message, size_t len) {
  if (message == nullptr || len == 0 || id == 0) return;
  if (ws.hasClient(id)) ws.binary(id, message, len);
}

void sendProgress(bool force) {
  if (ws.count() == 0) return;

  const uint32_t now = millis();
  if (!force && progress.status == 2 && now - lastProgress < PROGRESS_MIN_INTERVAL_MS) return;

  ws.binaryAll((uint8_t*)&progress, sizeof(progress));
  lastProgress = now;
}

#if VUESP_MODBUS
static void handleWsMessage(const uint8_t* data, size_t len, uint32_t clientId) {
  if (!data || len == 0) return;

  const uint8_t task = data[0];
  if (task > KEY_END) return;

  AwsFrameInfo info = {};
  info.final = 1;
  info.index = 0;
  info.opcode = WS_BINARY;
  info.len = len;

  onWsEventTasks(&info, (uint8_t*)data, len, clientId, task);
  onWsEventDevice(&info, (uint8_t*)data, len, clientId, task);
  onWsEventModbus(&info, (uint8_t*)data, len, clientId, task);
  onWsEventModbusProfile(&info, (uint8_t*)data, len, clientId, task);
  onWsEventModbusRaw(&info, (uint8_t*)data, len, clientId, task);
#if VUESP_SERIAL
  onWsEventSerial(&info, (uint8_t*)data, len, clientId, task);
#endif
}

static void handleWsFragment(const AwsFrameInfo* info, const uint8_t* data, size_t len, uint32_t clientId) {
  if (!info || !data || len == 0) return;

  if (info->opcode == WS_BINARY && info->index == 0) {
    fragmentLen = 0;
    profileLen = 0;
    fragmentTask = data[0];
    profileActive = fragmentTask == KEY_MODBUSPROFILE;
    fragmentActive = !profileActive && fragmentTask <= KEY_END;
    if (!profileActive && !fragmentActive) return;
  }

  uint8_t* target = profileActive ? profileBuffer : fragmentBuffer;
  const size_t capacity = profileActive ? sizeof(ModbusProfile) : sizeof(fragmentBuffer);
  size_t& used = profileActive ? profileLen : fragmentLen;

  if (!target || used + len > capacity) {
    profileActive = false;
    fragmentActive = false;
    profileLen = 0;
    fragmentLen = 0;
    return;
  }

  memcpy(target + used, data, len);
  used += len;

  const bool frameComplete = info->final && (info->index + len >= info->len);
  if (frameComplete) {
    AwsFrameInfo local = {};
    local.final = 1;
    local.index = 0;
    local.opcode = WS_BINARY;

    if (profileActive && profileLen == sizeof(ModbusProfile)) {
      local.len = profileLen;
      onWsEventModbusProfile(&local, profileBuffer, profileLen, clientId, KEY_MODBUSPROFILE);
    } else if (fragmentActive) {
      local.len = fragmentLen;
      handleWsMessage(fragmentBuffer, fragmentLen, clientId);
    }

    profileActive = false;
    fragmentActive = false;
    profileLen = 0;
    fragmentLen = 0;
    fragmentTask = 0xFF;
  }
}
#endif

void onWsEvent(AsyncWebSocket* server, AsyncWebSocketClient* client, AwsEventType type, void* arg, uint8_t* data, size_t len) {
  clientID = client->id();
  if (type == WS_EVT_DISCONNECT) {
    if (clientID && !ws.hasClient(clientID)) {
      clientID = 0;
    }
  } else if (type == WS_EVT_DATA) {
    AwsFrameInfo* info = (AwsFrameInfo*)arg;
#if VUESP_SCRIPT
    if (info->opcode == WS_BINARY && info->final && info->index == 0 &&
        info->len == len && len == sizeof(ScriptCmd) &&
        data[0] == KEY_SCRIPTCMD) {
      scriptProtocol.onWsCommand(data, len, clientID);
      return;
    }
#endif
#if VUESP_MODBUS
    if (info->opcode == WS_BINARY) {
      handleWsFragment(info, data, len, clientID);
    }
#else
    // Without Modbus there are no messages larger than one WebSocket frame.
    if (info->opcode == WS_BINARY && info->final && info->index == 0 && info->len == len) {
      const uint8_t task = data[0];
      if (task > KEY_END) return;
      onWsEventTasks(arg, data, len, clientID, task);
      onWsEventDevice(arg, data, len, clientID, task);
#if VUESP_SERIAL
      onWsEventSerial(arg, data, len, clientID, task);
#endif
    }
#endif
  }
}

void onReqUpdate(AsyncWebServerRequest* request) {
  uint8_t isReboot = !Update.hasError();
#if VUESP_LOG_LEVEL >= 1
  VUESP_LOG(1, "[ota] result: %s, bytes=%u\n", isReboot ? "ok" : "error", (unsigned)progress.size);
#endif
  AsyncWebServerResponse* response = request->beginResponse(200, RES_TYPE_JSON, status(isReboot));
  response->addHeader("Connection", "close");
  request->send(response);
  tasks[KEY_REBOOT] = true;
}

void onUpdate(AsyncWebServerRequest* request, String filename, size_t index, uint8_t* data, size_t len, bool final) {
  progress.size += len;
  progress.status = !index ? 1 : 2;

  if (!index) {
    progress.size = 0;
    progress.length = request->contentLength();
#if defined(ESP8266)
    Update.runAsync(true);
#endif
    int cmd = (filename == "littlefs.bin") ? 100 : U_FLASH;
    size_t maxSketchSpace = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
    if (!Update.begin((cmd == 100) ? infoFS.totalBytes : maxSketchSpace, cmd)) {
      Update.printError(Serial);
      request->send(400, RES_TYPE_JSON, status(0));
      return;
    }
#if VUESP_LOG_LEVEL >= 1
    VUESP_LOG(1, "[ota] begin: %s, contentLength=%u\n", (cmd == 100) ? "littlefs" : "firmware",
              (unsigned)request->contentLength());
#endif
  }

  if (!Update.hasError()) {
    size_t written = Update.write(data, len);
    if (written != len) {
      Update.printError(Serial);
    }
  }

  if (final) {
    if (Update.hasError()) {
      Update.printError(Serial);
      request->send(500, RES_TYPE_JSON, status(0));
      return;
    }
    if (!Update.end(true)) {
      Update.printError(Serial);
      request->send(500, RES_TYPE_JSON, status(0));
      return;
    }
  }

  sendProgress(final);
}

void onRecovery(AsyncWebServerRequest* request) {
  const bool hasIndex = LittleFS.exists("/www/index.html") || LittleFS.exists("/www/index.html.gz");
  if (hasIndex && !request->hasParam("force")) {
    request->redirect("/");
  } else {
    AsyncWebServerResponse* response = request->beginResponse_P(200, "text/html", recovery, sizeof(recovery));
    response->addHeader("Content-Encoding", "gzip");
    request->send(response);
  }
}

void onRoot(AsyncWebServerRequest* request) {
  if (!LittleFS.exists("/www/index.html") && !LittleFS.exists("/www/index.html.gz")) {
    request->redirect("/recovery");
    return;
  }

  AsyncWebServerResponse* response = request->beginResponse(LittleFS, "/www/index.html", "text/html");
  response->addHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
  response->addHeader("Pragma", "no-cache");
  response->addHeader("Expires", "0");
  request->send(response);
}

void onRedirectHome(AsyncWebServerRequest* request) {
  request->redirect("/");
}

void setupServer() {

  ws.onEvent(onWsEvent);
  server.addHandler(&ws);

  server.on("/", HTTP_GET, onRoot);
  server.serveStatic("/assets/", LittleFS, "/www/assets/").setCacheControl("public, max-age=31536000, immutable");
  server.serveStatic("/", LittleFS, "/www/").setCacheControl("no-store");

  server.on("/fs", HTTP_ANY, onFsRequest, onFsUpload);
#if VUESP_STORAGE && VUESP_STORAGE_SD
  server.on("/sd/info", HTTP_GET, onSdInfo);
  server.on("/sd/list", HTTP_GET, onSdList);
  server.on("/sd/mkdir", HTTP_POST, onSdMkdir);
  server.on("/sd/rename", HTTP_POST, onSdRename);
  server.on("/sd/format", HTTP_POST, onSdFormat);
  server.on("/sd", HTTP_ANY, onSdRequest, onSdUpload);
  server.on("/copy", HTTP_ANY, onCopyFile);
#endif
  server.on("/update", HTTP_POST, onReqUpdate, onUpdate);
  server.on("/recovery", HTTP_GET, onRecovery);

#if VUESP_SCRIPT
  setupBytecodeHttp(server);
#endif

  server.on("*", HTTP_ANY, onRoot);

  if (settings.authMode) {
    basicAuth.setUsername(settings.authLogin);
    basicAuth.setPassword(settings.authPass);
    basicAuth.setRealm("vuesp");
    basicAuth.setAuthFailureMessage("Authentication failed");
    basicAuth.setAuthType(AsyncAuthType::AUTH_BASIC);
    basicAuth.generateHash();
    server.addMiddleware(&basicAuth);
  }

  server.begin();
}

void loopServer(uint32_t now) {
  // Scanning clients every millisecond is wasteful; once per second is enough
  // to release disconnected sockets.
  if (now - lastCleanup >= CLEANUP_INTERVAL_MS) {
    lastCleanup = now;
    ws.cleanupClients();
  }

  if (!ws.count()) return;

  if (now - lastTime > 1000) {
    lastTime = now;
    if (progress.status == 0) {
      sendProgress();
      progress.status = 5;
    } else {
      ws.binaryAll((uint8_t*)&ping, sizeof(ping));
    }
  }
}