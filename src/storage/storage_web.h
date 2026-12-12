#ifndef STORAGE_WEB_H
#define STORAGE_WEB_H

#include <ESPAsyncWebServer.h>

// Optional SD card API: /sd, /sd/list, /sd/info, /sd/mkdir, /sd/rename,
// /sd/format and /copy between LittleFS and the card.
void onSdInfo(AsyncWebServerRequest* request);
void onSdList(AsyncWebServerRequest* request);
void onSdRequest(AsyncWebServerRequest* request);
void onSdUpload(AsyncWebServerRequest* request, String filename, size_t index, uint8_t* data, size_t len,
                bool final);
void onSdMkdir(AsyncWebServerRequest* request);
void onSdRename(AsyncWebServerRequest* request);
void onSdFormat(AsyncWebServerRequest* request);
void onCopyFile(AsyncWebServerRequest* request);

#endif
