# Bug: apgn runs two separate searches per move, and with several threads they
# are not deterministic, so the played move can score above the engine's own
# best move. Only an equal score got the best-move label: a better played move
# was labelled "excellent !!", and the worse engine move was still written as
# "the best move".

include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

foreach(name above equal)
    write_file("${WORK_DIR}/${name}.pgn" "${SCHOLARS_MATE_PGN}")
endforeach()

# <ply> <engine best move> <best move score> <played move score>
write_file("${WORK_DIR}/plan-above.txt" [=[
# 1. e4 scores 10 centipawns above the engine's 1. d4
0 d2d4 cp:30 cp:40
1 e7e5 cp:0 cp:0
2 f1c4 cp:0 cp:0
3 b8c6 cp:0 cp:0
4 d1h5 cp:0 cp:0
5 g8f6 cp:0 cp:0
6 h5f7 mate:1 mate:1
]=])

file(READ "${WORK_DIR}/plan-above.txt" plan)
string(REPLACE "0 d2d4 cp:30 cp:40" "0 d2d4 cp:30 cp:30" plan "${plan}")
write_file("${WORK_DIR}/plan-equal.txt" "${plan}")

# ---- above the engine's best move ----

apgn_run(result output
    ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan-above.txt
    ARGS --engine "${FAKE_ENGINE}" above.pgn)
assert_equal("${result}" "0" "apgn should succeed")

read_file(analysed "${WORK_DIR}/analyzed-above.pgn")
assert_matches("${analysed}" "1\\.[ \n]+e4[ \n]+{[ \n]*brilliant[ \n]+!!!" "a move that scores above the engine's best is the best move")
assert_not_matches("${analysed}" "\\(1\\.[ \n]+d4" "a worse engine move must not be written as the best move")

# ---- as good as the engine's best move: the alternative is still shown ----

apgn_run(result output
    ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan-equal.txt
    ARGS --engine "${FAKE_ENGINE}" equal.pgn)
assert_equal("${result}" "0" "apgn should succeed")

read_file(analysed "${WORK_DIR}/analyzed-equal.pgn")
assert_matches("${analysed}" "1\\.[ \n]+e4[ \n]+{[ \n]*brilliant[ \n]+!!!" "an equally good move is the best move")
assert_matches("${analysed}" "\\(1\\.[ \n]+d4" "an equally good engine move is still shown as an alternative")
