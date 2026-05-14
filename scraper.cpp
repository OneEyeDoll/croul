#include "curl.hpp"
#include "work_queue.hpp"
#include "scraper.hpp"

#include <algorithm>
#include <bitset>
#include <curl/curl.h>
#include <expected>
#include <fstream>
#include <future>
#include <iterator>
#include <regex>
#include <semaphore>
#include <string>
#include <thread>
#include <variant>
#include <vector>

#define DEFAULT_PATTERN "((http|https)://)(www.)?[a-zA-Z0-9@:%._\\+~#?&//=]{2,256}\\.[a-z]{2,6}\\b([-a-zA-Z0-9@:%._\\+~#?&//=]*)"
#define OUTPUT_DIR "output"

using namespace Croul::Scraper;
using namespace Croul::Curl;

std::string extract_filename(std::string uri) {
    size_t end = uri.find_first_of("?#");
    std::string clean = uri.substr(0, end);

    size_t pos = clean.find_last_of('/');

    if (pos == std::string::npos)
        return clean;

    std::string name = clean.substr(pos + 1);

    if (name.empty())
        return "index";

    return name;
}

std::expected<std::monostate, fetch_error_t> save(std::string body, std::string filename) {
    std::ofstream ofs;
    ofs.open(std::string(OUTPUT_DIR) + "/" + filename);
    ofs << body;
    ofs.close();
    if (!ofs) {

    }
    return {};
}


std::vector<std::string> scan_for_routes(std::string &body) {
    std::regex expression(DEFAULT_PATTERN);
    auto begin_iter = std::sregex_iterator(body.begin(), body.end(), expression);
    auto end_iter = std::sregex_iterator();
    std::vector<std::string> v;
    std::transform(
        begin_iter,
        end_iter,
        std::back_inserter(v),
        [] (std::smatch s) -> std::string {
            return s.str();
        }
    );
    return v;
}

std::future<
    std::expected<std::vector<std::string>, fetch_error_t>
    >  Croul::Scraper::fetch(CurlHandler& curl, const std::string url) {
    return std::async(std::launch::async, 
        [&curl, url]() -> std::expected<std::vector<std::string>, fetch_error_t> { 
            return curl.fetch(url)
            .and_then([url](std::string body) -> std::expected<std::vector<std::string>, CURLcode>{
                std::string filename = extract_filename(url);
                if (!save(body, filename)) {
                    
                };
                return scan_for_routes(body);
            })
            .or_else([](CURLcode c) -> std::expected<std::vector<std::string>, fetch_error_t> {
                    fetch_error_t err;
                    err.error_code = c;
                    err.text = "Error during the fetch operation";
                    return std::unexpected(err);
            });
    });
}

Scraper Scraper::addHandle(Curl::CurlHandler curl) {
    this->curl = curl;
    return *this;
}

Scraper Scraper::addUrl(std::string url) {
    this->url = url;
    return *this;
}

Scraper Scraper::addDepth(int depth) {
    this->depth = depth;
    return *this;
}

Scraper Scraper::addMaxThreads(int max_threads) {
    this->max_threads = max_threads;
    return *this;
}

std::expected<std::monostate, fetch_error_t> Croul::Scraper::Scraper::run() {
    WorkQueue<std::future<std::expected<std::vector<std::string>, fetch_error_t>>> bodyQueue (this->max_threads);
    std::counting_semaphore sem(100);

    bodyQueue.push(fetch(this->curl, this->url));
    for (;depth > 0 && !bodyQueue.empty(); depth--) {
        auto f = bodyQueue.pop()
        .value();

        auto new_routes = f.get().value_or(std::vector<std::string>());

        std::vector r_v = new_routes;
        std::for_each(
            r_v.begin(),
            r_v.end(),
            [&bodyQueue, this] (std::string new_route) {
                std::cout << "Downloading: " << new_route << std::endl;
                bodyQueue.push(fetch(this->curl, new_route));
            }
        );
    }
    return {};
}

Scraper Croul::Scraper::Scraper::make() {
    return Scraper();
}
