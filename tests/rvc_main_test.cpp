// Unit tests for Main (RvcMain_Run).
// Traceability: SA Process 0 and the Process 2 tick cycle; Structure Chart
// section 3 execution order; PR-8 (latest value, independent arrivals), PR-10.

#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

extern "C" {
#include "rvc_main.h"
}

namespace {

struct RunResult {
    int status;
    std::string output;
};

// Write `input` to a file, run RvcMain_Run on it, and return status + output.
RunResult RunMain(const std::string &input) {
    const std::string in_path = "rvc_main_test_in.txt";
    const std::string out_path = "rvc_main_test_out.txt";
    {
        std::ofstream f(in_path, std::ios::binary);
        f << input;
    }
    FILE *in = std::fopen(in_path.c_str(), "r");
    FILE *out = std::fopen(out_path.c_str(), "w");
    EXPECT_NE(in, nullptr);
    EXPECT_NE(out, nullptr);
    const int status = RvcMain_Run(in, out);
    std::fclose(in);
    std::fclose(out);
    std::ifstream r(out_path);
    std::stringstream ss;
    ss << r.rdbuf();
    std::remove(in_path.c_str());
    std::remove(out_path.c_str());
    return {status, ss.str()};
}

const char *const kStart = "tick=0 state=Forward direction=forward clean=clean_on\n";

// TC-M-01: NULL streams are rejected (c-coding rule: check pointers).
TEST(RvcMainTest, NullStreamsAreRejected) {
    FILE *f = std::fopen("rvc_main_test_null.txt", "w+");
    ASSERT_NE(f, nullptr);
    EXPECT_EQ(RvcMain_Run(nullptr, f), RVC_MAIN_ERR_ARGS);
    EXPECT_EQ(RvcMain_Run(f, nullptr), RVC_MAIN_ERR_ARGS);
    EXPECT_EQ(RvcMain_Run(nullptr, nullptr), RVC_MAIN_ERR_ARGS);
    std::fclose(f);
    std::remove("rvc_main_test_null.txt");
}

// TC-M-02: Automatic cleaning starts in Forward with clean_on before any tick.
TEST(RvcMainTest, EmptyInputReportsOnlyStart) {
    const RunResult r = RunMain("");
    EXPECT_EQ(r.status, RVC_MAIN_OK);
    EXPECT_EQ(r.output, kStart);
}

// TC-M-03: One tick per line; a front obstacle produces a 3-tick left turn,
// then forward (end-to-end through every module; PR-3, PR-10).
TEST(RvcMainTest, FrontObstacleTurnScenario) {
    const RunResult r = RunMain(
        "0 0 0 0\n"
        "1 0 0 0\n"
        "0 - - -\n"
        "- - - -\n"
        "- - - -\n");
    EXPECT_EQ(r.status, RVC_MAIN_OK);
    EXPECT_EQ(r.output, std::string(kStart) +
                            "tick=1 state=Forward direction=forward clean=clean_on\n"
                            "tick=2 state=TurnLeft direction=turn_left clean=clean_off\n"
                            "tick=3 state=TurnLeft direction=turn_left clean=clean_off\n"
                            "tick=4 state=TurnLeft direction=turn_left clean=clean_off\n"
                            "tick=5 state=Forward direction=forward clean=clean_on\n");
}

// TC-M-04: "-" means no new sample; the latest stored value is used (PR-8).
TEST(RvcMainTest, MissingSampleKeepsLatestValue) {
    const RunResult r = RunMain(
        "0 0 0 1\n"
        "- - - -\n"
        "- - - 0\n");
    EXPECT_EQ(r.status, RVC_MAIN_OK);
    EXPECT_EQ(r.output, std::string(kStart) +
                            "tick=1 state=CleanUpForward direction=forward clean=clean_up\n"
                            "tick=2 state=CleanUpForward direction=forward clean=clean_up\n"
                            "tick=3 state=Forward direction=forward clean=clean_on\n");
}

// TC-M-05: Each sensor arrives independently; one arrival changes only that value.
TEST(RvcMainTest, SingleArrivalsAreIndependent) {
    const RunResult r = RunMain(
        "- 1 - -\n"     // left only: no turn without a front obstacle
        "- - 1 -\n"     // right only
        "1 - - -\n"     // front only: left and right blocked -> backward
        "- - - 1\n"     // dust only: both sides blocked -> backward clean_up pause
        "- 0 - -\n");   // left clears; Pause continues while dust remains
    EXPECT_EQ(r.status, RVC_MAIN_OK);
    EXPECT_EQ(r.output, std::string(kStart) +
                            "tick=1 state=Forward direction=forward clean=clean_on\n"
                            "tick=2 state=Forward direction=forward clean=clean_on\n"
                            "tick=3 state=Backward direction=backward clean=clean_off\n"
                            "tick=4 state=CleanUpBackwardPause direction=stop clean=clean_up\n"
                            "tick=5 state=CleanUpBackwardPause direction=stop clean=clean_up\n");
}

// TC-M-06: Turn-right and backward names are reported correctly.
TEST(RvcMainTest, ReportsTurnRightAndBackwardNames) {
    const RunResult r = RunMain(
        "1 1 0 0\n"
        "- - - -\n"
        "- - - -\n"
        "- - - -\n"
        "1 1 1 0\n");
    EXPECT_EQ(r.status, RVC_MAIN_OK);
    EXPECT_EQ(r.output, std::string(kStart) +
                            "tick=1 state=TurnRight direction=turn_right clean=clean_off\n"
                            "tick=2 state=TurnRight direction=turn_right clean=clean_off\n"
                            "tick=3 state=TurnRight direction=turn_right clean=clean_off\n"
                            "tick=4 state=Forward direction=forward clean=clean_on\n"
                            "tick=5 state=Backward direction=backward clean=clean_off\n");
}

// TC-M-07: Clean-up stopped state name is reported correctly.
TEST(RvcMainTest, ReportsCleanUpStoppedName) {
    const RunResult r = RunMain(
        "0 0 0 1\n"
        "1 - - -\n");
    EXPECT_EQ(r.status, RVC_MAIN_OK);
    EXPECT_EQ(r.output, std::string(kStart) +
                            "tick=1 state=CleanUpForward direction=forward clean=clean_up\n"
                            "tick=2 state=CleanUpStopped direction=stop clean=clean_up\n");
}

// TC-M-08: Blank and comment lines produce no tick; CRLF and extra spaces are accepted.
TEST(RvcMainTest, BlankAndCommentLinesAreSkipped) {
    const RunResult r = RunMain(
        "# scenario header\n"
        "\n"
        "   \t\n"
        "  # indented comment\n"
        "  0   0 0\t0  \r\n");
    EXPECT_EQ(r.status, RVC_MAIN_OK);
    EXPECT_EQ(r.output, std::string(kStart) +
                            "tick=1 state=Forward direction=forward clean=clean_on\n");
}

// TC-M-09: An invalid token stops the run with an error naming the line.
TEST(RvcMainTest, InvalidTokenIsRejected) {
    const RunResult r = RunMain(
        "0 0 0 0\n"
        "0 2 0 0\n"
        "0 0 0 0\n");
    EXPECT_EQ(r.status, RVC_MAIN_ERR_INPUT);
    EXPECT_EQ(r.output, std::string(kStart) +
                            "tick=1 state=Forward direction=forward clean=clean_on\n"
                            "error: line 2: expected four tokens of 0, 1 or -\n");
}

// TC-M-10: Too few or too many tokens are rejected.
TEST(RvcMainTest, WrongTokenCountIsRejected) {
    EXPECT_EQ(RunMain("0 0 0\n").status, RVC_MAIN_ERR_INPUT);
    EXPECT_EQ(RunMain("0 0 0 0 0\n").status, RVC_MAIN_ERR_INPUT);
    EXPECT_EQ(RunMain("00 0 0 0\n").status, RVC_MAIN_ERR_INPUT);
}

// TC-M-12: An invalid token in any position is rejected (front, left, right, dust).
TEST(RvcMainTest, InvalidTokenInEachPositionIsRejected) {
    EXPECT_EQ(RunMain("x 0 0 0\n").status, RVC_MAIN_ERR_INPUT);
    EXPECT_EQ(RunMain("0 x 0 0\n").status, RVC_MAIN_ERR_INPUT);
    EXPECT_EQ(RunMain("0 0 x 0\n").status, RVC_MAIN_ERR_INPUT);
    EXPECT_EQ(RunMain("0 0 0 x\n").status, RVC_MAIN_ERR_INPUT);
}

// TC-M-11: Each run begins automatic cleaning afresh (tick count, D1, FSM).
TEST(RvcMainTest, EachRunStartsFresh) {
    RunMain("1 1 1 1\n1 1 1 1\n");
    const RunResult r = RunMain("- - - -\n");
    EXPECT_EQ(r.status, RVC_MAIN_OK);
    EXPECT_EQ(r.output, std::string(kStart) +
                            "tick=1 state=Forward direction=forward clean=clean_on\n");
}

}  // namespace
