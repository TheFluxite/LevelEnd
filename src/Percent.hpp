#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>

// No game code in here, so that test/test.cpp can run on its own
namespace percent {
    enum class Display { VanillaFirst, AccurateFirst, AccurateOnly, VanillaOnly };

    struct Found {
        size_t start;
        size_t end;
        double value;
        int decimals;
    };

    inline double toGameplay(double vanilla, double end) {
        return std::clamp(vanilla / end * 100.0, 0.0, 100.0);
    }

    // The first number followed by a '%', at or after `from`
    inline std::optional<Found> find(std::string_view text, size_t from = 0) {
        for (auto sign = text.find('%', from); sign != text.npos; sign = text.find('%', sign + 1)) {
            auto start = sign;
            auto dot = text.npos;
            while (start > from && ((text[start - 1] >= '0' && text[start - 1] <= '9') || text[start - 1] == '.')) {
                if (text[--start] == '.') dot = start;
            }
            if (start == sign || dot == start) continue;
            return Found {
                start, sign + 1, std::strtod(text.data() + start, nullptr),
                dot == text.npos ? 0 : static_cast<int>(sign - dot - 1)
            };
        }
        return std::nullopt;
    }

    // Always rounds down, so that 100% is never shown early. The small extra
    // makes up for floating point errors, like 63 / 90 being 69.999...
    inline std::string format(double value, int decimals) {
        auto scale = std::pow(10.0, decimals);
        char buffer[32];
        std::snprintf(buffer, sizeof(buffer), "%.*f%%", decimals, std::floor(value * scale + 1e-4) / scale);
        return buffer;
    }

    inline std::string combine(std::string_view vanilla, std::string_view accurate, Display display) {
        auto withBrackets = [](std::string_view first, std::string_view second) {
            return std::string(first).append(" (").append(second).append(")");
        };
        switch (display) {
            case Display::VanillaFirst: return withBrackets(vanilla, accurate);
            case Display::AccurateFirst: return withBrackets(accurate, vanilla);
            case Display::AccurateOnly: return std::string(accurate);
            default: return std::string(vanilla);
        }
    }

    // "Best: 63%" -> "Best: 63% (70%)"
    inline std::string show(std::string text, double gameplay, Display display) {
        auto found = find(text);
        if (!found) return text;
        auto length = found->end - found->start;
        auto shown = combine(text.substr(found->start, length), format(gameplay, found->decimals), display);
        return text.replace(found->start, length, shown);
    }

    // Tells the current percent apart from noclip accuracy, which looks the
    // same but doesn't move together with the player
    class Tracker {
        enum class State { Unknown, Percent, Other };
        State m_state = State::Unknown;
        int m_misses = 0;
        double m_matchingSince = -1.0;

    public:
        bool isPercent(double shown, double current) {
            bool matches = std::abs(shown - current) <= 1.25;
            switch (m_state) {
                case State::Unknown:
                    m_state = matches ? State::Percent : State::Other;
                    break;
                case State::Percent:
                    m_misses = matches ? 0 : m_misses + 1;
                    if (m_misses > 10) *this = Tracker(State::Other);
                    break;
                case State::Other:
                    if (!matches) m_matchingSince = -1.0;
                    else if (m_matchingSince < 0.0 || current < m_matchingSince) m_matchingSince = current;
                    // Further than a number standing still could match
                    else if (current - m_matchingSince > 3.0) *this = Tracker(State::Percent);
                    break;
            }
            return m_state == State::Percent;
        }

        Tracker() = default;

    private:
        explicit Tracker(State state) : m_state(state) {}
    };

    // For Mega Hack's labels, which can have several percents. Runs always
    // count, `isPercent(index, value)` decides about all other numbers.
    template <class F>
    std::string showAll(std::string_view text, double end, Display display, F&& isPercent) {
        std::string out;
        size_t pos = 0;
        size_t index = 0;
        while (auto first = find(text, pos)) {
            auto before = text.substr(pos, first->start - pos);
            auto accurate = format(toGameplay(first->value, end), first->decimals);
            auto until = first->end;
            bool isRun = before.ends_with("Best Run: ");

            for (std::string_view dash : { "-", " - " }) {
                auto next = first->end + dash.size();
                if (!text.substr(first->end).starts_with(dash)) continue;
                if (auto second = find(text, next); second && second->start == next) {
                    accurate.append(dash).append(format(toGameplay(second->value, end), second->decimals));
                    until = second->end;
                    isRun = true;
                }
            }

            auto vanilla = text.substr(first->start, until - first->start);
            out += before;
            if (isRun || isPercent(index++, first->value)) out += combine(vanilla, accurate, display);
            else out += vanilla;
            pos = until;
        }
        return out.append(text.substr(pos));
    }
}
