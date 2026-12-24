# Bug: the statistics file was not valid JSON when a tag had a character that
# JSON does not allow as it is: a byte of a Latin-1 file (older PGN files are
# not UTF-8) or a control character. A quote inside a tag, which PGN writes as
# \", came out as \\\" (with the backslash as part of the text).

include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

string(ASCII 233 latin1_e_acute)
string(ASCII 1 control)

write_file("${WORK_DIR}/game.pgn" "[Event \"The \\\"Open\\\" \\\\ 2024\"]
[Site \"a${control}b\"]
[Date \"????.??.??\"]
[Round \"?\"]
[White \"Jos${latin1_e_acute}\"]
[Black \"Zoë\"]
[Result \"1-0\"]

1. e4 e5 2. Bc4 Nc6 3. Qh5 Nf6 4. Qxf7# 1-0
")

write_file("${WORK_DIR}/plan.txt" [=[
0 e2e4 cp:30 cp:30
1 e7e5 cp:0 cp:0
2 f1c4 cp:30 cp:30
3 b8c6 cp:0 cp:0
4 d1h5 cp:30 cp:30
5 g8f6 cp:0 cp:0
6 h5f7 mate:1 mate:1
]=])

apgn_run(result output
    ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt
    ARGS --engine "${FAKE_ENGINE}" game.pgn)
assert_equal("${result}" "0" "exit status")

read_file(stats "${WORK_DIR}/analyzed-stats-game.json")

# check_tag(<name> <expected>)
function(check_tag name expected)
    string(JSON value ERROR_VARIABLE error GET "${stats}" games 0 tags ${name})
    assert_equal("${error}" "NOTFOUND" "the statistics are valid JSON (tag ${name})")
    assert_equal("${value}" "${expected}" "tag ${name}")
endfunction()

check_tag(Event "The \"Open\" \\ 2024")
check_tag(White "José")
check_tag(Black "Zoë")
assert_contains("${stats}" "a\\u0001b" "a control character is escaped")
