#pragma once

#include <Geode/Result.hpp>
#include <arc/future/Future.hpp>
#include <array>
#include <optional>
#include <string>
#include <vector>

struct TinyLevel {
    int siteID = 0;
    int levelID = 0;
    int place = 0;

    bool operator==(TinyLevel const&) const = default;
};

namespace TinyList {
    constexpr std::array<const char*, 3> NAMES = { "Default", "Challenge", "Impossible" };
    using Lists = std::array<std::vector<TinyLevel>, 3>;

    Lists const& get();
    bool hasCache();

    // full: read every level page again, not only the new ones
    arc::Future<geode::Result<Lists>> download(bool full);
    // returns true when the lists changed
    bool update(Lists lists);

    struct Placement {
        int list;
        int place;
    };
    std::optional<Placement> find(int levelID);
}
