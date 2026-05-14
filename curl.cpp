#include "curl.hpp"
#include <curl/curl.h>
#include <curl/easy.h>
#include <expected>
#include <string>
#include <variant>

using namespace Croul::Curl;


size_t write_callback(void *contents, size_t size, size_t nmemb, void *userp)
{
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

template <typename Func, typename... Args> constexpr 
    auto wrap_ret_ptr(Func f, Args&&... args) 
    -> std::expected<decltype(f(std::forward<Args>(args)...)), CURLcode>
{
    auto result = f(args...);

    if (!result) {
        return std::unexpected(CURLE_FAILED_INIT);
    }

    return result;
}

template <typename Func, typename... Args> constexpr
    auto wrap(Func f, Args&&... args)  -> std::expected<std::monostate, CURLcode>
{
    CURLcode v = f(args...);
    if(v == 0) {
        return {};
    }
    return std::unexpected(v);
}

/**
 * @brief Duplicate internal curl initialized instance. This operation permits thread safety
 * and the capability to execute multiple fetch operations.
 *
 * @return std::expected<CURL*, CURLcode> 
 */
std::expected<CURL*, CURLcode> CurlHandler::duplicate() {
    //Validate curl duplicated instance
    auto curl_res = wrap_ret_ptr(curl_easy_duphandle, this->_curl.value());
    if (!curl_res) {
        return nullptr;
    }
    return curl_res.value();
}


std::expected<std::string, CURLcode> CurlHandler::fetch(const std::string url) {
    std::expected<std::monostate, CURLcode> opt_res;
    std::string buffer;
    std::expected<CURL*, CURLcode> curl_handle = duplicate();
    if (!curl_handle) {
        return std::unexpected(curl_handle.error());
    }
    opt_res = wrap(curl_easy_setopt, curl_handle.value(), CURLOPT_URL, url.c_str());
    if (!opt_res) {
        return std::unexpected(opt_res.error());
    }
    opt_res = wrap(curl_easy_setopt, curl_handle.value(), CURLOPT_WRITEFUNCTION, write_callback);
    if (!opt_res) {
        return std::unexpected(opt_res.error());
    }
    opt_res = wrap(curl_easy_setopt, curl_handle.value(), CURLOPT_WRITEDATA, &buffer);
    if (!opt_res) {
        return std::unexpected(opt_res.error());
    }
    auto fetch_res = wrap(curl_easy_perform, curl_handle.value());
    if (!fetch_res) {
        return std::unexpected(fetch_res.error()); 
    }
    return buffer;
}

CurlHandler::CurlHandler() {
    std::expected<std::monostate ,CURLcode> res = wrap(curl_global_init, CURL_SSLVERSION_DEFAULT);
    if (!res) {
        this->_curl = std::unexpected(res.error());
    }
    
    auto curl_res = wrap_ret_ptr(curl_easy_init);
    if (!curl_res) {
        this->_curl = std::unexpected(curl_res.error());
    }
    this->_curl = curl_res.value();
}

//bad :(
CurlHandler::~CurlHandler() {
    if (!_curl) {
        return;
    }
    curl_easy_cleanup(this->_curl.value());
}

