#pragma once
#include <condition_variable>
#include <expected>
#include <mutex>
#include <queue>
#include <string>
#include <utility>
 
struct {
    std::string text;
} typedef concurrency_error_t;


template <typename A> class WorkQueue {
    private:
        std::mutex m;
        std::condition_variable c;
        int max;
        std::queue<A> q;
    public:
        WorkQueue(int max) : max(max) { };
        /**
         * @brief Push operation. The Work Queue is a futures pool with a limited size.
         * The push will wait until there is a "free" spot.
         * @param el New element of the queue
         */
        std::expected<void, concurrency_error_t> push(A el) {
            std::unique_lock<std::mutex> lock(m);

            std::queue<A>& q = this->q;
            const int max = this->max;
            

            this->c.wait(lock, [&q, max] -> bool {
                return q.size() < max;
            });

            q.push(std::move(el));

            c.notify_one();
            return {};
        }
        /**
         * @brief Pop the first element in the queue. This is done asynchronously.
         * The pop operation blocks only if the queue is empty.
         * @return std::expected<A, concurrency_error_t> 
         */
        std::expected<A, concurrency_error_t>  pop() {
            std::unique_lock<std::mutex> lock(m);
            std::queue<A>& q = this->q;

            c.wait(lock, [&q] {
                return !q.empty();
            });

            // Transfer ownership
            A el = std::move(q.front());

            q.pop();

            this->c.notify_one();
            return std::move(el);
        }

        bool empty() {
            return q.empty();
        }


};
