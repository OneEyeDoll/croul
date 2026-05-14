#ifndef __CAPI
#define __CAPI
#include <expected>
#include <iostream>
#include <curl/curl.h>

namespace Croul::Curl {
    class CurlHandler {
        private:
            std::expected<CURL*, CURLcode> _curl;
            std::expected<CURL*, CURLcode> duplicate();
        public:
            CurlHandler();
            std::expected<std::string, CURLcode> fetch(const std::string url);
            ~CurlHandler();
    };
}
#endif