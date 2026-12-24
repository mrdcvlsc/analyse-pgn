#pragma once

// how an annotation is written: apgn's own words, the standard PGN form, or both
enum struct OutputMode : char {
    Apgn,
    Std,
    Both,
};

// a side of the board; --player also takes Both, to analyse both sides
enum struct Side : char {
    White,
    Black,
    Both,
};

struct AnalysisOptions {
    int depth               = 11;
    int thread_count        = 1;
    int hash_size_mb        = 850;
    int start_on_move       = 0;                // start the analysis on move N; 0 and 1 are the first move
    int until_move          = 1'000;            // the last move that is analysed
    int min_loss_cp         = 0;                // smallest centipawn loss worth annotating; 0 = annotate every analysed move
    int stop_at_score_cp    = 0;                // stop analysing a game at this centipawn score; 0 = analyse every move
    Side player_filter      = Side::Both;       // the side whose moves are analysed (--player)
    OutputMode move_symbols = OutputMode::Apgn; // how to write the move assessment (--move-symbols)
    OutputMode eval_format  = OutputMode::Apgn; // how to write the score of a move (--eval-format)
};
