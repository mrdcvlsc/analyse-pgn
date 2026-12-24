# Bugs in how apgn set up the engine:
#  - Stockfish 11 has a Contempt option, 24 by default: it scores a position
#    about 0.3 pawns better for the player who is to move, so the scores of the
#    two players did not agree with each other;
#  - a --threads or --hash-size above the engine's own maximum was ignored by
#    the engine without a word, which then ran with its default (one thread);
#  - Hash was set before Threads, and the engine clears its hash table again
#    when the number of threads changes;
#  - every game started a new engine, with a new hash table.

include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

write_file("${WORK_DIR}/games.pgn" "${SCHOLARS_MATE_PGN}\n${SCHOLARS_MATE_PGN}")
write_file("${WORK_DIR}/more.pgn" "${SCHOLARS_MATE_PGN}")
write_file("${WORK_DIR}/plan.txt" [=[
0 e2e4 cp:30 cp:30
1 e7e5 cp:0 cp:0
2 f1c4 cp:30 cp:30
3 b8c6 cp:0 cp:0
4 d1h5 cp:30 cp:30
5 g8f6 cp:0 cp:0
6 h5f7 mate:1 mate:1
]=])

set(spin_options "Hash type spin default 16 min 1 max 64|Threads type spin default 1 min 1 max 8")

# run(<options> <command log var> <output var>)
function(run options log_var output_var)
    file(REMOVE "${WORK_DIR}/commands.txt")
    apgn_run(result output
        ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt FAKE_ENGINE_LOG=${WORK_DIR}/commands.txt
            "FAKE_ENGINE_OPTIONS=${options}"
        ARGS --engine "${FAKE_ENGINE}" --threads 9 --hash-size 65 games.pgn more.pgn)
    assert_equal("${result}" "0" "exit status")
    read_file(commands "${WORK_DIR}/commands.txt")
    set(${log_var} "${commands}" PARENT_SCOPE)
    set(${output_var} "${output}" PARENT_SCOPE)
endfunction()

run("${spin_options}|Contempt type spin default 24 min -100 max 100" commands output)

assert_contains("${commands}" "setoption name Contempt value 0\n" "contempt is turned off")
assert_contains("${commands}" "setoption name Threads value 8\n" "--threads is limited to the engine's maximum")
assert_contains("${commands}" "setoption name Hash value 64\n" "--hash-size is limited to the engine's maximum")
assert_contains("${output}" "warning: the chess engine allows at most 8 for Threads" "the thread limit is reported")
assert_contains("${output}" "warning: the chess engine allows at most 64 for Hash" "the hash size limit is reported")
assert_matches("${commands}" "Threads value.*Hash value" "the number of threads is set before the hash size")

count_matches(starts "${commands}" "(^|\n)uci\n")
assert_equal("${starts}" "1" "one engine analyses every game")
count_matches(new_games "${commands}" "ucinewgame\nisready\n")
assert_equal("${new_games}" "3" "the engine is told about every new game, and apgn waits until it is ready")

# a position is only sent to be searched: once for a move that is the engine's best one
count_matches(positions "${commands}" "position ")
count_matches(searches "${commands}" "go ")
assert_equal("${positions}" "${searches}" "every position is searched")

# an engine without these options is not asked to set them
run("" commands output)
assert_not_contains("${commands}" "setoption" "options the engine does not have are not set")
