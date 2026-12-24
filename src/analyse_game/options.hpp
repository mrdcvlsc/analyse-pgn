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

struct UciOptions {
    int depth;
    int threads;
    int hash_size_mb;
    int start_on_move;       // start analysis on move N
    int until_move;          // analyse only until move N
    int min_loss_cp;         // smallest centipawn loss worth annotating; 0 = annotate every analysed move
    int stop_at_score_cp;    // stop analysing a game at this centipawn score; 0 = analyse every move
    Side player_filter;      // the side whose moves are analysed (--player)
    OutputMode move_symbols; // how to write the move assessment (--move-symbols)
    OutputMode eval_format;  // how to write the score of a move (--eval-format)
};
