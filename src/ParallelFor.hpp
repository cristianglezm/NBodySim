#ifndef PARALLEL_FOR_HPP
#define PARALLEL_FOR_HPP

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <memory>
#include <mutex>
#include <thread>
#include <type_traits>
#include <vector>

class ParallelFor{
public:
    ParallelFor()
    : workers()
    , task(nullptr)
    , context(nullptr)
    , count(0)
    , next(0)
    , generation(0)
    , completedWorkers(0)
    , stopping(false){
        const auto hardwareThreads = std::thread::hardware_concurrency();
        const auto workerCount = hardwareThreads > 1
            ? std::min<std::size_t>(hardwareThreads - 1, 8)
            : 0;
        workers.reserve(workerCount);
        try{
            for(std::size_t i = 0; i < workerCount; ++i){
                workers.emplace_back([this]{ workerLoop(); });
            }
        }catch(...){
            {
                std::lock_guard lock(mutex);
                stopping = true;
            }
            workAvailable.notify_all();
            for(auto& worker : workers){
                worker.join();
            }
            throw;
        }
    }

    ParallelFor(const ParallelFor&) = delete;
    ParallelFor& operator=(const ParallelFor&) = delete;

    ~ParallelFor(){
        {
            std::lock_guard lock(mutex);
            stopping = true;
        }
        workAvailable.notify_all();
        for(auto& worker : workers){
            worker.join();
        }
    }

    template<typename Function>
    void run(std::size_t itemCount, Function&& function){
        static_assert(std::is_nothrow_invocable_v<Function&, std::size_t>,
            "ParallelFor callbacks must be noexcept");
        constexpr std::size_t ParallelThreshold = 512;
        if(itemCount < ParallelThreshold || workers.empty()){
            for(std::size_t i = 0; i < itemCount; ++i){
                function(i);
            }
            return;
        }

        {
            std::lock_guard lock(mutex);
            using FunctionType = std::remove_reference_t<Function>;
            task = &invoke<FunctionType>;
            context = std::addressof(function);
            count = itemCount;
            next.store(0, std::memory_order_relaxed);
            completedWorkers = workers.size();
            ++generation;
        }
        workAvailable.notify_all();
        consumeWork();

        std::unique_lock lock(mutex);
        workComplete.wait(lock, [this]{ return completedWorkers == 0; });
        task = nullptr;
        context = nullptr;
    }

private:
    void consumeWork(){
        constexpr std::size_t ChunkSize = 32;
        while(true){
            const auto begin = next.fetch_add(ChunkSize, std::memory_order_relaxed);
            if(begin >= count){
                return;
            }
            const auto end = std::min(begin + ChunkSize, count);
            for(auto i = begin; i < end; ++i){
                task(context, i);
            }
        }
    }

    template<typename Function>
    static void invoke(void* function, std::size_t index){
        (*static_cast<Function*>(function))(index);
    }

    void workerLoop(){
        std::size_t observedGeneration = 0;
        while(true){
            {
                std::unique_lock lock(mutex);
                workAvailable.wait(lock, [this, observedGeneration]{
                    return stopping || generation != observedGeneration;
                });
                if(stopping){
                    return;
                }
                observedGeneration = generation;
            }

            consumeWork();

            {
                std::lock_guard lock(mutex);
                if(--completedWorkers == 0){
                    workComplete.notify_one();
                }
            }
        }
    }

    std::vector<std::thread> workers;
    void (*task)(void*, std::size_t);
    void* context;
    std::size_t count;
    std::atomic<std::size_t> next;
    std::size_t generation;
    std::size_t completedWorkers;
    bool stopping;
    std::mutex mutex;
    std::condition_variable workAvailable;
    std::condition_variable workComplete;
};

#endif
