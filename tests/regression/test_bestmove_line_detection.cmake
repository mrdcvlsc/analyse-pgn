# Bug: get_ucigo_bestmove() ends a search at the first engine line that
# contains "bestmove" anywhere, so an "info string" that mentions the word is
# taken as the result: the search ends early, the real score and best move are
# read as the answer to the next search, and every annotation after it is off.

include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

write_file("${WORK_DIR}/game.pgn" "${SCHOLARS_MATE_PGN}")

write_file("${WORK_DIR}/plan.txt" [=[
0 d2d4 cp:50 cp:30
1 d7d5 cp:0 cp:-40
2 g1f3 cp:60 cp:40
3 g8f6 cp:0 cp:-30
4 g1f3 cp:50 cp:20
5 g7g6 cp:0 cp:-40
6 a2a4 cp:20 cp:10
]=])

apgn_run(result output
    ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt FAKE_ENGINE_MODE=info_string_bestmove
    ARGS --engine "${FAKE_ENGINE}" game.pgn)
assert_equal("${result}" "0" "apgn should succeed")

read_file(analysed "${WORK_DIR}/analyzed-game.pgn")
count_matches(comments "${analysed}" "[A-Z]+[ \n]+(CP|MATE_IN):-?[0-9]+[ \n]*}")
assert_equal("${comments}" "7" "every move is annotated")
assert_matches("${analysed}" "1\\.[ \n]+e4[ \n]+{[^}]*CP:30[ \n]*}[ \n]+\\(1\\.[ \n]+d4[ \n]+{[^}]*CP:50" "1. e4 has its own score and best move")
assert_matches("${analysed}" "Qxf7#[ \n]+{[^}]*CP:10[ \n]*}[ \n]+\\(4\\.[ \n]+a4[ \n]+{[^}]*CP:20" "the last move still has its own score and best move")
