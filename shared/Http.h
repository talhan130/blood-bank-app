#pragma once
#include "Types.h"

namespace http {
bool start();
void stop();
Reply call(const string& method, const string& path, const Row& fields = {});
bool openServer();
void serveOne(Reply (*handle)(const string&, const string&, const Row&));
void closeServer();
}
