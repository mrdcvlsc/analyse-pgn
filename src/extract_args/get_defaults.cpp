#include "get_defaults.hpp"
#include "../utils/get_exe_dir.hpp"

#include <algorithm>
#include <filesystem>
#include <string>
#include <thread>

// the most threads apgn gives the engine by default
static const int MAX_DEFAULT_THREADS = 512;

std::pair<std::filesystem::path, UciOptions> get_defaults() {

    const auto chess_engine = default_engine_path();

    // ~75% of the cpu threads, at least 1 (hardware_concurrency() is 0 when unknown) and at most 512
    auto thread_cnt     = std::thread::hardware_concurrency();
    auto threads_to_use = static_cast<int>(static_cast<float>(thread_cnt) * 0.75f);
    threads_to_use      = std::clamp(threads_to_use, 1, MAX_DEFAULT_THREADS);

    DEBUG_LOG("Threads to use by the chess engine : " + std::to_string(threads_to_use));

    auto options = UciOptions{};

    options.depth            = 11;
    options.threads          = threads_to_use;
    options.hash_size_mb     = 850;
    options.start_on_move    = 0;
    options.until_move       = 1'000;
    options.min_loss_cp      = 0;
    options.stop_at_score_cp = 0;
    options.player_filter    = Side::Both;
    options.move_symbols     = OutputMode::Apgn;
    options.eval_format      = OutputMode::Apgn;

    return std::make_pair(chess_engine, options);
}