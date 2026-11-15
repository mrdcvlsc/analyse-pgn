# Bug (#19): when the engine's best move gets mated but the move played does
# not, apgn compares the played move's centipawns against the mate's 0 and
# labels a move that avoided a mate as a blunder (or only "excellent"), and
# recommends the mated line as "the best move".

include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

foreach(name losing level)
    write_file("${WORK_DIR}/${name}.pgn" "${SCHOLARS_MATE_PGN}")
endforeach()

# <ply> <engine best move> <best move score> <played move score>
# ply 0: the engine's 1. d4 is mated in 3, the played 1. e4 is not
write_file("${WORK_DIR}/plan-losing.txt" [=[
0 d2d4 mate:-3 cp:-300
1 e7e5 cp:0 cp:0
2 f1c4 cp:0 cp:0
3 b8c6 cp:0 cp:0
4 d1h5 cp:0 cp:0
5 g8f6 cp:0 cp:0
6 h5f7 mate:1 mate:1
]=])

file(READ "${WORK_DIR}/plan-losing.txt" plan)
string(REPLACE "0 d2d4 mate:-3 cp:-300" "0 d2d4 mate:-3 cp:20" plan "${plan}")
write_file("${WORK_DIR}/plan-level.txt" "${plan}")

# ---- the played move is still losing: the best defence ----

apgn_run(result output
    ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan-losing.txt
    ARGS --engine "${FAKE_ENGINE}" losing.pgn)
assert_equal("${result}" "0" "apgn should succeed")

read_file(analysed "${WORK_DIR}/analyzed-losing.pgn")
assert_matches("${analysed}" "1\\.[ \n]+e4[ \n]+{[ \n]*accurate[ \n]+!!![ \n]+LOSING" "1. e4 avoided a mate while losing: accurate !!!")
assert_not_contains("${analysed}" "blunder" "a move that avoids a mate is not a blunder")
assert_not_matches("${analysed}" "\\(1\\.[ \n]+d4" "the mated line must not be recommended as the best move")

# ---- the played move keeps a level game: the best move ----

apgn_run(result output
    ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan-level.txt
    ARGS --engine "${FAKE_ENGINE}" level.pgn)
assert_equal("${result}" "0" "apgn should succeed")

read_file(analysed "${WORK_DIR}/analyzed-level.pgn")
assert_matches("${analysed}" "1\\.[ \n]+e4[ \n]+{[ \n]*brilliant[ \n]+!!![ \n]+UNCERTAIN" "1. e4 avoided a mate in a level game: brilliant !!!")
assert_not_matches("${analysed}" "\\(1\\.[ \n]+d4" "the mated line must not be recommended as the best move")
