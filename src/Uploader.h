#pragma once

#include "steam/steam_api.h"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace fs = std::filesystem;

class Uploader
{
public:
    Uploader(PublishedFileId_t workshopID, AppId_t appID, bool createNewUgc);
    ~Uploader();

    int UpdateItem(const std::optional<fs::path> &descriptionPath,
        const std::optional<fs::path> &previewPath, const std::optional<fs::path> &contentPath,
        const std::optional<std::string> &title, std::optional<int8_t> visibility,
        const std::optional<std::vector<std::string>> &tags,
        const std::optional<fs::path> &patchNotePath, const std::optional<std::string> &language,
        const bool dryRun);

    bool InitSteamAPI();
    static bool ShutdownSteamAPI();
    static std::pair<bool, EItemUpdateStatus> CheckProgress(UGCUpdateHandle_t updateHandle);

private:
    PublishedFileId_t m_workshopID;
    AppId_t m_appID;
    bool steamInit = false;
    // bool m_isNew;

    //! Creates a new workshop item that defines the `m_workshopID` of the Uploader.
    void CreateWorkshopItem();

    //! Creates the handle used for updating various aspects of a workshop item.
    static UGCUpdateHandle_t CreateUpdateHandle(PublishedFileId_t workshopID);

    // Functions that change UGC item data

    static bool SetItemTitle(UGCUpdateHandle_t handle, const std::optional<std::string> &title);
    static bool SetItemDescription(UGCUpdateHandle_t handle,
        const std::optional<fs::path> &descriptionFile);
    static bool SetItemContent(UGCUpdateHandle_t handle,
        const std::optional<fs::path> &contentPath);
    static bool SetItemPreview(UGCUpdateHandle_t handle,
        const std::optional<fs::path> &previewFile);
    static bool SetItemVisibility(UGCUpdateHandle_t handle, std::optional<int8_t> visibility);
    static bool SetTags(UGCUpdateHandle_t handle,
        const std::optional<std::vector<std::string>> &tags);
    static bool SetUploadLanguage(UGCUpdateHandle_t handle,
        const std::optional<std::string> &language);

    //! Submits the item update with the patch note.
    void SubmitItemUpdate(UGCUpdateHandle_t updateHandle, const std::string &content);

    // CALLBACKS

    //! Gets the result of updating the workshop item.
    void OnSubmitItemUpdateResult(SubmitItemUpdateResult_t *eResult, bool needUserAgreement);
    CCallResult<Uploader, SubmitItemUpdateResult_t> m_callResultSubmit;

    //! Gets the result of creating a new workshop item.
    void OnCreateWorkshopItemResult(CreateItemResult_t *eResult, bool needUserAgreement);
    CCallResult<Uploader, CreateItemResult_t> m_callResultCreate;
};