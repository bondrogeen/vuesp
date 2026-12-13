#ifndef VUESP_BYTECODE_HTTP_H
#define VUESP_BYTECODE_HTTP_H

#include <ESPAsyncWebServer.h>

// Bytecode HTTP API: /vm/bytecode (POST/GET), /vm/capabilities and /vm/list.
// Kept out of webserver.cpp so that file stays plain web infrastructure.
void setupBytecodeHttp(AsyncWebServer& server);

#endif
