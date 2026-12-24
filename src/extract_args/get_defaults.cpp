#include "get_defaults.hpp"
#include "../utils/get_exe_dir.hpp"

#include <algorithm>
#include <thread>

// the most threads apgn gives the engine by default
static const int MAX_DEFAULT_THREADS = 512;

Arguments get_defaults() {
    // ~75% of the cpu threads, at least 1 (hardware_concurrency() is 0 when unknown) and at most 512
    const auto cpu_threads = std::thread::hardware_concurrency();
    const int thread_count = static_cast<int>(static_cast<float>(cpu_threads) * 0.75f);

    Arguments defaults;
    defaults.chess_engine_exe     = default_engine_path();
    defaults.options.thread_count = std::clamp(thread_count, 1, MAX_DEFAULT_THREADS);
    return defaults;
}
