# Bug: generate_stats() picks a label's accuracy weight by searching the label
# text, and "mistake ??" is found inside "mistake ???". The "mistake ??" branch
# comes first, so a "mistake ???" move counts with weight 0.10 instead of 0.05
# and the accuracy is overstated.

include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

write_file("${WORK_DIR}/game.pgn" "${SCHOLARS_MATE_PGN}")

# <ply> <engine best move> <best move score> <played move score>
# 1. e4 loses 180 centipawns -> "mistake ???". every other move is the engine's
# best move -> "brilliant !!!".
write_file("${WORK_DIR}/plan.txt" [=[
0 d2d4 cp:200 cp:20
1 e7e5 cp:0 cp:0
2 f1c4 cp:0 cp:0
3 b8c6 cp:0 cp:0
4 d1h5 cp:0 cp:0
5 g8f6 cp:0 cp:0
6 h5f7 mate:1 mate:1
]=])

apgn_run(result output
    ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt
    ARGS --engine "${FAKE_ENGINE}" game.pgn)
assert_equal("${result}" "0" "apgn should succeed")

read_file(analysed "${WORK_DIR}/analyzed-game.pgn")
assert_matches("${analysed}" "e4[ \n]+{[ \n]*mistake[ \n]+\\?\\?\\?" "1. e4 is a mistake ???")

read_file(stats "${WORK_DIR}/analyzed-stats-game.json")
string(JSON color GET "${stats}" games 0 player_stats 0 player_color)
string(JSON accuracy GET "${stats}" games 0 player_stats 0 accuracy)
assert_equal("${color}" "white" "the first player listed is white")

# 3 x brilliant !!! (1.00) + 1 x mistake ??? (0.05), over 4 moves = 0.7625; cmake's json reader may print it as
# 0.76249999999999996. with the 0.10 weight it would be 0.775.
assert_matches("${accuracy}" "^0\\.762(5|4999)" "white's accuracy uses the mistake ??? weight (0.05), not 0.10: got ${accuracy}")
