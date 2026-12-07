#include "Util/Updater.h"

#include "Uploader.h"

#include "cxxopts.hpp"

#include "spdlog/sinks/stdout_color_sinks.h"
#include "spdlog/spdlog.h"

#include "steam/steam_api.h"

#include <iostream>
#include <string>

// NOTE: Project macros are defined in CMake! Change it there.

#define LOGGER_PATTERN "[%Y-%m-%d %H:%M:%S] [%^%l%$] %v"
#define BACKTRACE_SIZE 5

// Implements this:
// https://partner.steamgames.com/doc/features/workshop/implementation#uploading_a_workshop_item

//! Checks to see if any one optional has a value.
//! @param args a list of optionals to check
//! @return if any one optional has a value
template <typename... Args> bool anyHasValue(const Args &...args)
{
    return (... || args.has_value());
}

int main(const int argc, const char *argv[])
{
    spdlog::set_default_logger(spdlog::stdout_color_mt(PROJECT_NAME));
    spdlog::set_pattern(LOGGER_PATTERN);
    spdlog::enable_backtrace(BACKTRACE_SIZE);
    spdlog::set_level(spdlog::level::info);

    // clang-format off
    cxxopts::Options options(PROJECT_NAME, PROJECT_DESCRIPTION);
    options.add_options()
        ("h,help", "Shows help message with program usage.")
        ("V,verbose", "Enables verbose logging.")
        ("version", "Shows the current version of the program.")
        ("U,update", "Force update SteamUploader to the latest version.")
        ("D,dry-run", "Performs a dry run without actually uploading anything.");
    options.add_options("UGC")
        ("a,appID", "App ID of the game", cxxopts::value<AppId_t>()->default_value("0"))
        (
            "w,workshopID",
            "Workshop ID of the item. Overwritten by --new",
            cxxopts::value<PublishedFileId_t>()
        );
    options.add_options("Uploader")
        (
            "d,description",
            "Path to a text file which contains the description for the UGC item."
                " Follows the BBCode markdown format.",
            cxxopts::value<std::filesystem::path>()
        )
        (
            "p,preview",
            "Path to the preview image or gif with maximum file size of 1 MiB."
                " Suggest using JPG/PNG/GIF with (possibly) no limit to image dimensions.",
            cxxopts::value<std::filesystem::path>()
        )
        (
            "c,content",
            "Path to the folder containing the content to upload.",
            cxxopts::value<std::filesystem::path>()
        )
        (
            "t,title",
            "Title of the UGC item.",
            cxxopts::value<std::string>()
        )
        (
            "v,visibility",
            "Visibility of the item on the workshop. Defaults to public visibility."
                " [0 = public, 1 = friends-only, 2 = private/hidden, 3 = unlisted]",
            cxxopts::value<int8_t>()
        )
        (
            "T,tags",
            "A comma-separated list of tags for the UGC item, or empty to remove all tags."
                " Predefined tags are set by the developers of the game and thus only those should be used."
                " If the tags have spaces, wrap the list of tags in double-quotes.",
            cxxopts::value<std::vector<std::string>>()
        )
        (
            "n,new",
            "Creates a new UGC item (along with a new workshop ID)."
                " This will result in an empty workshop item without any details on the workshop page."
        )
        (
            "P,patchNote",
            "[OPTIONAL] Path to a text file which contains the patch notes for the update."
                " Only needed if you upload new content. Follows the BBCode markdown format.",
            cxxopts::value<std::filesystem::path>()
        )
        (
            "L,language",
            "[OPTIONAL] Target language code for the description and title of this specific upload."
                " Defaults to 'english'."
                " See more: https://partner.steamgames.com/doc/store/localization/languages",
            cxxopts::value<std::string>()->default_value("english")
        );
    const auto opts = options.parse(argc, argv);
    // clang-format on

    // updater
    const std::string latestVersion = fetch_latest_version();
    int latestMaj, latestMin, latestPatch = -1;
    {
        std::stringstream ss(latestVersion);
        char sep;
        ss >> latestMaj >> sep >> latestMin >> sep >> latestPatch;
    }

    bool update = opts.count("update") > 0;
    if (!latestVersion.empty() && latestVersion != PROJECT_VERSION &&
        (latestMaj != -1 && latestMin != -1 && latestPatch != -1) &&
        (latestMaj > PROJECT_VERSION_MAJOR || latestMin > PROJECT_VERSION_MINOR ||
            latestPatch > PROJECT_VERSION_PATCH))
    {
        spdlog::warn("A new version ({}) is available!", latestVersion);

        // if (!update) {
            spdlog::warn("Run with -U/--update to update or download it from: https://github.com/simkdt/Steam-Uploader/releases");
        // }
    }

    // if (update) {
    //     perform_update();
    //     return 0;
    // }

    if (opts.count("version")) {
        std::cout << PROJECT_VERSION << '\n';
        return 0;
    }

    // show help and exit if no arguments given
    if (opts.count("help") || opts.count("appID") <= 0 ||
        (opts.count("workshopID") <= 0 && opts.count("new") <= 0))
    {
        spdlog::info(options.help({"", "UGC", "Uploader"}));
        return 0;
    }

    if (opts.count("verbose")) {
        spdlog::set_level(spdlog::level::trace);
    }

    const auto appID = opts["appID"].as<AppId_t>();
    const auto workshopID = opts["workshopID"].as_optional<PublishedFileId_t>();
    const auto dryRun = opts["dry-run"].as<bool>();

    auto descriptionPath = opts["description"].as_optional<std::filesystem::path>();
    auto previewPath = opts["preview"].as_optional<std::filesystem::path>();
    auto contentPath = opts["content"].as_optional<std::filesystem::path>();
    const auto title = opts["title"].as_optional<std::string>();
    const auto visibility = opts["visibility"].as_optional<int8_t>();
    const auto tags = opts["tags"].as_optional<std::vector<std::string>>();

    const auto createNewUgc = opts["new"].as<bool>();
    auto patchNotePath = opts["patchNote"].as_optional<std::filesystem::path>();
    const auto language = opts["language"].as<std::string>();

    // resolve all paths to absolute paths
    try {
        if (descriptionPath.has_value()) {
            descriptionPath = fs::canonical(*descriptionPath);
        }
        if (previewPath.has_value()) {
            previewPath = fs::canonical(*previewPath);
        }
        if (contentPath.has_value()) {
            contentPath = fs::canonical(*contentPath);
        }
        if (patchNotePath.has_value()) {
            patchNotePath = fs::canonical(*patchNotePath);
        }
    } catch (const std::exception& e) {
        spdlog::error("Failed to resolve paths: {}", e.what());
        return 1;
    }

    bool anyParam = anyHasValue(descriptionPath, previewPath, contentPath, title, visibility, tags);

    if (!createNewUgc) {
        // no param given, skip
        if (!anyParam) {
            spdlog::error("All required arguments are empty. There is nothing to upload so skipping.");
            return 0;

        // no workshop ID given, skip
        } else if (!workshopID.has_value()) {
            spdlog::error("Workshop ID must be specified if --new is not used.");
            return 0;
        }
    }

    // Initialize the uploader
    Uploader uploader(workshopID.value_or(k_PublishedFileIdInvalid), appID, createNewUgc);
    // update parameters if needed
    if (anyParam) {
        return uploader.UpdateItem(descriptionPath, previewPath, contentPath, title, visibility, tags,
        patchNotePath, language, dryRun);
    }
    return 0;
}
