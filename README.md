CROUL Multi-threaded Web Crawler
---

Usage
---

```
  --usage                    Show usage 
  --url                 (required)  Seed URL to crawl
  --depth               (optional)  Max crawl depth. How many URIs to check.
  --max-threads         (optional)  Concurrent active threads max amount. 
```

How it works
---

This scraper empowers a modern C++ approach to guarantee a reliable, concurrent crawler implementation. The main class to use is the "Scraper" class. 

The principal goal was to explore and learn functional C++23. The project explores a functional C++23 style using `std::expected` to wrap unsafe C APIs with explicit error handling. The unsafe CURL operations are wrapped in the `Croul::Curl::CurlHandler`.

All the fetch requests are stored in a `WorkQueue`: each of those operations are asynchronous tasks and the queue can permit at most a certain amount of threads.

Build & Run
---

```
cmake .
make
./bin/croul
```

Author
---

Edoardo Mariziali - OneEyeDoll

License
---

CC BY 4.0 licence - https://creativecommons.org/licenses/by/4.0/

