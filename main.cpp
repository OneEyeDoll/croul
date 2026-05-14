#include "argparse.hpp"
#include "curl.hpp"
#include "scraper.hpp"
#include <any>
#include <expected>
#include <iostream>
#include <variant>

#define DEFAULT_THREADS 50
#define DEFAULT_DEPTH 0xFFFFFF
using namespace Croul;
using namespace Croul::Argparse;

int main(int argv,char** argc) {
    Curl::CurlHandler c;
    auto parser = ArgParser::make("crawler")
        .add(ArgSpec::flag<bool>("usage", "Show usage "))
        .add(ArgSpec::required<std::string>("url",         "Seed URL to crawl"))
        .add(ArgSpec::optional<int>        ("depth",       "Max crawl depth. How many URIs to check.",    3))
        .add(ArgSpec::optional<int>        ("max-threads", "Concurrent active threads max amount.", 8))
        .build();
 
    std::expected<ParsedArgs, arg_error_t> result = parser.parse(argv, argc);
    
    if (!result) {
        std::cout << parser.usage();
        return 1; 
    }

    if (result->flag("usage")) {
        std::cout << parser.usage();
        return {};
    }

    std::string begin_url = result->get<std::string>("url").value();
    int max_threads = result->get<int>("max-threads")
    .value_or(DEFAULT_THREADS); // set default threads if not available
    int depth = result->get<int>("depth")
    .value_or(DEFAULT_DEPTH);
    
    auto res = Croul::Scraper::Scraper::make()
        .addHandle(c)
        .addUrl(begin_url)
        .addDepth(depth)
        .addMaxThreads(max_threads)
        .run()
        .and_then(
            [](std::monostate) -> std::expected<std::monostate, Scraper::fetch_error_t> {
                std::cout << "Download executed successfully." << std::endl;
                return {};
            }
        )
        .or_else(
            [](Scraper::fetch_error_t f) -> std::expected<std::monostate, Scraper::fetch_error_t> {
                std::cout << "Failure while downloading website data." << std::endl;
                return {};
            }
        );
    }