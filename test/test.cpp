#include "../src/Percent.hpp"

#include <iostream>

using namespace percent;

static int s_failed = 0;

static void check(auto const& actual, auto const& expected, char const* what) {
    if (actual == expected) return;
    s_failed++;
    std::cout << "FAILED " << what << ": got \"" << actual << "\", expected \"" << expected << "\"\n";
}

static std::string shown(std::string const& text, double end, Display display = Display::VanillaFirst) {
    return show(text, toGameplay(find(text)->value, end), display);
}

static void testFind() {
    check(find("Best").has_value(), false, "no percent");
    check(find("%").has_value(), false, "only a sign");
    check(find(".%").has_value(), false, "only a dot");
    check(find("a% 5.125%")->value, 5.125, "skips a sign without a number");
    check(find("5.125%")->decimals, 3, "counts decimals");
    check(find("10%", 1)->value, 0.0, "starts at the offset");
}

static void testShow() {
    check(shown("Best: 63%", 90), "Best: 63% (70%)", "vanilla first");
    check(shown("Best: 63%", 90, Display::AccurateFirst), "Best: 70% (63%)", "accurate first");
    check(shown("Best: 63%", 90, Display::AccurateOnly), "Best: 70%", "accurate only");
    check(shown("Best: 63%", 90, Display::VanillaOnly), "Best: 63%", "vanilla only");
    check(shown("90%", 90), "90% (100%)", "at the end");
    check(shown("95%", 90), "95% (100%)", "after the end");
    check(shown("0%", 90), "0% (0%)", "at the start");
    check(shown("45.900%", 90), "45.900% (51.000%)", "keeps the decimals");
    check(shown("81.69%", 81.7), "81.69% (99.98%)", "just before the end");
    check(format(99.9999, 2), "99.99%", "never 100% early");
    check(shown("90% (85%)", 90), "90% (100%) (85%)", "changes only the first percent");
    for (int end = 1; end < 100; end++) {
        for (int p = 0; p <= end; p++) {
            check(format(toGameplay(p, end), 0), std::to_string(p * 100 / end) + "%", "whole percents");
        }
    }
}

static void testLabels() {
    auto label = [](std::string_view text, bool isPercent, Display display = Display::VanillaFirst) {
        return showAll(text, 90, display, [=](size_t, double) { return isPercent; });
    };
    check(label("63.00%", true), "63.00% (70.00%)", "percent");
    check(label("64.81%", false), "64.81%", "noclip accuracy");
    check(label("4 Deaths", true), "4 Deaths", "no percent in a label");
    check(label("Best Run: 63.00%", false), "Best Run: 63.00% (70.00%)", "run from the start");
    check(label("Best Run: 18.00%-63.00%", false), "Best Run: 18.00%-63.00% (20.00%-70.00%)", "run");
    check(label("18% - 63%", false, Display::AccurateOnly), "20% - 70%", "run with spaces");
    check(label("18%-", true), "18% (20%)-", "dash without a second percent");
    check(
        showAll("a 63% b 99% c", 90, Display::VanillaFirst, [](size_t index, double) { return index == 0; }),
        "a 63% (70%) b 99% c", "several percents"
    );
}

static void testTracker() {
    Tracker percent, still, drifting;
    int wrong = 0;
    for (int run = 0; run < 3; run++) {
        if (run) wrong += !percent.isPercent(80, 0);
        for (double p = 0; p < 80; p += .05) wrong += !percent.isPercent(p, p + .05);
    }
    check(wrong, 0, "tracks the percent through respawns");

    for (double p = 0; p < 100; p += .02) {
        wrong += still.isPercent(64.81, p) + drifting.isPercent(100 - p * .5, p);
    }
    check(wrong, 0, "ignores noclip accuracy");

    Tracker late;
    late.isPercent(50, 0);
    for (double p = 0; p < 10; p += .05) late.isPercent(p, p);
    check(late.isPercent(10, 10), true, "recovers from a wrong start");
}

int main() {
    testFind();
    testShow();
    testLabels();
    testTracker();
    std::cout << (s_failed ? "some tests failed\n" : "all tests passed\n");
    return s_failed != 0;
}
