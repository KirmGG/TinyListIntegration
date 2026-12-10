#include "TinyList.hpp"
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/Log.hpp>
#include <Geode/loader/Mod.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/web.hpp>
#include <unordered_map>

using namespace geode::prelude;

namespace {
    constexpr const char* SITE = "https://tinygdps.ru";
    constexpr std::array<const char*, 3> KEYS = { "default", "challenge", "impossible" };

    TinyList::Lists g_lists;
    bool g_loaded = false;

    auto cachePath() {
        return Mod::get()->getSaveDir() / "lists.json";
    }

    void loadCache() {
        if (g_loaded) return;
        g_loaded = true;

        auto json = file::readJson(cachePath());
        if (!json) return;

        for (size_t i = 0; i < KEYS.size(); i++) {
            auto const& list = json.unwrap()[KEYS[i]];
            if (!list.isArray()) continue;

            for (auto const& item : list) {
                TinyLevel level;
                level.siteID = item["site"].asInt().unwrapOr(0);
                level.levelID = item["id"].asInt().unwrapOr(0);
                level.place = item["place"].asInt().unwrapOr(0);
                if (level.levelID) g_lists[i].push_back(level);
            }
        }
    }

    void saveCache() {
        auto json = matjson::Value::object();
        for (size_t i = 0; i < KEYS.size(); i++) {
            auto list = matjson::Value::array();
            for (auto const& level : g_lists[i]) {
                list.push(matjson::makeObject({
                    { "site", level.siteID },
                    { "id", level.levelID },
                    { "place", level.place }
                }));
            }
            json.set(KEYS[i], std::move(list));
        }

        if (auto res = file::writeString(cachePath(), json.dump()); !res) {
            log::error("Failed to save the lists: {}", res.unwrapErr());
        }
    }

    int numberAfter(std::string_view text, std::string_view marker) {
        auto pos = text.find(marker);
        if (pos == std::string_view::npos) return 0;

        int value = 0;
        for (pos += marker.size(); pos < text.size() && std::isdigit(static_cast<unsigned char>(text[pos])); pos++) {
            value = value * 10 + (text[pos] - '0');
        }
        return value;
    }

    std::vector<TinyLevel> parseList(std::string_view html) {
        constexpr std::string_view marker = "class=\"level\"";

        std::vector<TinyLevel> levels;
        auto pos = html.find(marker);
        while (pos != std::string_view::npos) {
            auto next = html.find(marker, pos + marker.size());
            auto block = html.substr(pos, next == std::string_view::npos ? next : next - pos);

            TinyLevel level;
            level.siteID = numberAfter(block, "/level/");
            level.place = numberAfter(block, "place-badge\">#");
            if (!level.place) level.place = levels.size() + 1;
            if (level.siteID) levels.push_back(level);

            pos = next;
        }
        return levels;
    }

    int parseLevelID(std::string_view html) {
        if (int id = numberAfter(html, "Level ID</span><span class=\"info-chip-value\">")) return id;
        return numberAfter(html, "name=\"gd_level_id\" value=\"");
    }

    arc::Future<Result<std::string>> fetch(std::string url) {
        web::WebRequest req;
#if GEODE_COMP_GD_VERSION >= 22091
        req.timeout(asp::Duration::fromSecs(20));
#else
        req.timeout(std::chrono::seconds(20));
#endif
        auto res = co_await req.get(url);
        if (!res.ok()) co_return Err(fmt::format("{} failed with code {}", url, res.code()));
        co_return res.string();
    }

    arc::Future<Result<TinyList::Lists>> downloadLists(std::unordered_map<int, int> known) {
        TinyList::Lists lists;
        for (size_t i = 0; i < KEYS.size(); i++) {
            GEODE_CO_UNWRAP_INTO(auto html, co_await fetch(fmt::format("{}/demonlist?list={}", SITE, KEYS[i])));
            lists[i] = parseList(html);

            for (auto& level : lists[i]) {
                if (auto it = known.find(level.siteID); it != known.end()) {
                    level.levelID = it->second;
                    continue;
                }

                GEODE_CO_UNWRAP_INTO(auto page, co_await fetch(fmt::format("{}/level/{}", SITE, level.siteID)));
                level.levelID = parseLevelID(page);
                if (!level.levelID) co_return Err(fmt::format("No level ID on {}/level/{}", SITE, level.siteID));
                known[level.siteID] = level.levelID;
            }
        }

        if (std::ranges::all_of(lists, [](auto const& list) { return list.empty(); })) {
            co_return Err("No levels found on the site");
        }
        co_return Ok(std::move(lists));
    }
}

namespace TinyList {
    Lists const& get() {
        loadCache();
        return g_lists;
    }

    bool hasCache() {
        loadCache();
        return std::ranges::any_of(g_lists, [](auto const& list) { return !list.empty(); });
    }

    arc::Future<Result<Lists>> download(bool full) {
        loadCache();

        std::unordered_map<int, int> known;
        if (!full) {
            for (auto const& list : g_lists) {
                for (auto const& level : list) known[level.siteID] = level.levelID;
            }
        }
        return downloadLists(std::move(known));
    }

    bool update(Lists lists) {
        if (lists == g_lists) return false;

        g_lists = std::move(lists);
        saveCache();
        return true;
    }

    std::optional<Placement> find(int levelID) {
        loadCache();

        for (int i = 0; i < static_cast<int>(g_lists.size()); i++) {
            for (auto const& level : g_lists[i]) {
                if (level.levelID == levelID) return Placement{ i, level.place };
            }
        }
        return std::nullopt;
    }
}

$on_game(Loaded) {
    async::spawn(TinyList::download(false), [](Result<TinyList::Lists> result) {
        if (result.isOk()) TinyList::update(std::move(result).unwrap());
        else log::warn("Could not update the lists: {}", result.unwrapErr());
    });
}
