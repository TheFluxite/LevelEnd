#pragma once

#include <optional>

namespace mega_hack {
    // The end of the level being played, defined next to the PlayLayer hooks
    std::optional<double> currentEnd();
    void refreshLabels();
}
