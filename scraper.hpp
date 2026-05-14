
#pragma once

#include "curl.hpp"
#include <expected>
#include <future>
#include <string>
#include <vector>

namespace Croul::Scraper {
    struct  {
        CURLcode error_code;
        std::string text;
    } typedef fetch_error_t;

    /**
    * @brief  Fetch future method. This perform a Get HTTP request asynchronously.
    * 
    * 
    * @param curl CURL handler instance.
    * @param url URL to download.
    * @return std::future<std::expected<std::string, fetch_error_t>> 
    */
    std::future<
    std::expected<std::vector<std::string>, fetch_error_t>
    >  fetch(Curl::CurlHandler& curl, const std::string url);

    /**
     * @brief Scraper class. Needs to set up all the required and optional command arguments.
     * 
     */
    class Scraper {
        private:
            //Scraper scraper;
            Curl::CurlHandler curl;
            std::string url;
            int depth;
            int max_threads;
        public:
            // Setters
            Scraper addHandle(Curl::CurlHandler);
            Scraper addUrl(std::string Url);
            Scraper addDepth(int depth);
            Scraper addMaxThreads(int max_threads);

            std::expected<std::monostate, fetch_error_t> run();

            static Scraper make();
    };
}