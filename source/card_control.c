#include "card_control.h"
#include "lab_log.h"
#include <string.h>

Result labReadInsertedCardControl(u64 application_id, void *buffer,
    size_t capacity, size_t *actual_size) {
    if (actual_size) *actual_size = 0;
    if (!application_id || !buffer || capacity < sizeof(NacpStruct) || !actual_size)
        return MAKERESULT(Module_Libnx, LibnxError_BadInput);

    Result rc = nsEnsureGameCardAccess();
    labLogResult("Card control ensure GameCard access", rc);
    if (R_FAILED(rc)) return rc;
    enum { CardCapacity = 16 };
    u64 card_ids[CardCapacity] = {0};
    s32 count = 0;
    rc = nsListApplicationIdOnGameCard(card_ids, CardCapacity, &count);
    labLogResult("Card control read inserted IDs", rc);
    if (R_FAILED(rc)) return rc;
    if (count < 0) count = 0;
    if (count > CardCapacity) count = CardCapacity;
    bool card_has_app = false;
    for (s32 i = 0; i < count; i++) {
        if (card_ids[i] == application_id) {
            card_has_app = true;
            break;
        }
    }
    if (!card_has_app)
        return MAKERESULT(Module_Libnx, LibnxError_BadInput);

    rc = ncmInitialize();
    labLogResult("Card control initialize NCM", rc);
    if (R_FAILED(rc)) return rc;
    NcmContentMetaDatabase db = {0};
    NcmContentStorage cs = {0};
    FsFileSystem fs = {0};
    FsFile file = {0};
    bool db_open = false, cs_open = false, fs_initialized = false;
    bool fs_open = false, file_open = false;
    rc = ncmOpenContentMetaDatabase(&db, NcmStorageId_GameCard);
    labLogResult("Card control open GameCard metadata", rc);
    if (R_FAILED(rc)) goto done;
    db_open = true;
    NcmContentMetaKey key = {0};
    rc = ncmContentMetaDatabaseGetLatestContentMetaKey(&db, &key, application_id);
    labLogResult("Card control get Application key", rc);
    if (R_FAILED(rc)) goto done;
    if (key.id != application_id || key.type != NcmContentMetaType_Application) {
        rc = MAKERESULT(Module_Libnx, LibnxError_BadInput); goto done;
    }
    NcmContentInfo control = {0};
    bool found = false;
    for (s32 offset = 0; offset < 32; offset++) {
        NcmContentInfo info = {0}; count = 0;
        rc = ncmContentMetaDatabaseListContentInfo(&db, &count,
            &info, 1, &key, offset);
        if (R_FAILED(rc) || count == 0) break;
        if (info.content_type == NcmContentType_Control) {
            control = info; found = true; break;
        }
    }
    if (R_FAILED(rc)) { labLogResult("Card control list content", rc); goto done; }
    if (!found) { rc = MAKERESULT(Module_Libnx, LibnxError_BadInput); goto done; }
    rc = ncmOpenContentStorage(&cs, NcmStorageId_GameCard);
    labLogResult("Card control open GameCard storage", rc);
    if (R_FAILED(rc)) goto done;
    cs_open = true;
    char path[0x300] = {0};
    rc = ncmContentStorageGetPath(&cs, path, sizeof(path), &control.content_id);
    labLogResult("Card control resolve content path", rc);
    if (R_FAILED(rc)) goto done;
    rc = fsInitialize();
    labLogResult("Card control initialize FS", rc);
    if (R_FAILED(rc)) goto done;
    fs_initialized = true;
    rc = fsOpenFileSystemWithId(&fs, application_id,
        FsFileSystemType_ContentControl, path, (FsContentAttributes)control.attr);
    labLogResult("Card control mount Control FS", rc);
    if (R_FAILED(rc)) goto done;
    fs_open = true;
    rc = fsFsOpenFile(&fs, "/control.nacp", FsOpenMode_Read, &file);
    labLogResult("Card control open NACP", rc);
    if (R_FAILED(rc)) goto done;
    file_open = true;
    s64 size = 0;
    rc = fsFileGetSize(&file, &size);
    labLogResult("Card control get NACP size", rc);
    if (R_FAILED(rc)) goto done;
    if (size != (s64)sizeof(NacpStruct)) {
        rc = MAKERESULT(Module_Libnx, LibnxError_BadInput); goto done;
    }
    u64 read = 0;
    memset(buffer, 0, capacity);
    rc = fsFileRead(&file, 0, buffer, sizeof(NacpStruct), FsReadOption_None, &read);
    labLogResult("Card control read NACP", rc);
    if (R_SUCCEEDED(rc) && read != sizeof(NacpStruct))
        rc = MAKERESULT(Module_Libnx, LibnxError_IoError);
    if (R_SUCCEEDED(rc)) {
        *actual_size = sizeof(NacpStruct);
        labLog("Card control fallback supplied %zu NACP bytes; card icons are not copied",
            *actual_size);
    }
done:
    if (file_open) fsFileClose(&file);
    if (fs_open) fsFsClose(&fs);
    if (fs_initialized) fsExit();
    if (cs_open) ncmContentStorageClose(&cs);
    if (db_open) ncmContentMetaDatabaseClose(&db);
    ncmExit();
    return rc;
}
