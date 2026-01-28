#include "customRounds.h"

CustomRounds CustomRounds;

// SYSTEM API`s
IVEngineServer2* engine = nullptr;
CGlobalVars* gpGlobals = nullptr;
CGameEntitySystem* g_pGameEntitySystem = nullptr;
CEntitySystem* g_pEntitySystem = nullptr;

PLUGIN_EXPOSE(CustomRounds, CustomRounds);

// UTILS API
IAdminApi* admin_api;
IUtilsApi* utils;
IMenusApi* menus_api;

// VARS
static bool pluginLoaded = false;

bool bRoundBinded = false;

int globalRoundCooldown;
int roundCooldownCounter = 0;
int roundsBeforeStart = 0;

map<string, string> phrases;
string adminFlag;
string prefix;

int hpSetting[64] = {100};
int armorSetting[64] = {0};
float speedSetting[64] = {1.0f};
float gravitySetting[64] = {1.0f};
float scaleSetting[64] = {1.0f};
int autoRoundCfg = 0;
int autoRoundCounter = 0;

int hpFixed;
int armorFixed;
float speedFixed;
float gravityFixed;
float scaleFixed;



void OnSettingsButtonUsed(int iSlot);
void HPSettingMenu(int iSlot);
void ArmorSettingMenu(int iSlot);
void GravitySettingMenu(int iSlot);
void ScaleSettingMenu(int iSlot);
void SpeedSettingMenu(int iSlot);
void OnActivateButtonUsed(int iSlot);

// Подгрузка конфига
void LoadConfig() {
    KeyValues* config = new KeyValues("Config");
    const char* path = "addons/configs/CustomRounds/config.ini";
    if (!config->LoadFromFile(g_pFullFileSystem, path)) {
        utils->ErrorLog("%s Failed to load: %s",g_PLAPI->GetLogTag(), path);
        delete config;
        return;
    }
    adminFlag = config->GetString("AdminFlag", "@admin/root");
    prefix = config->GetString("prefix", "");
    globalRoundCooldown = config->GetInt("GlobalCooldown", 5);
    autoRoundCfg = config->GetInt("AutoRound", 0);





    delete config;
}

void LoadTranslations() {
    phrases.clear();
    KeyValues* g_kvPhrases = new KeyValues("Phrases");
    const char *pszPath = "addons/translations/CustomRounds.phrases.txt";

    if (!g_kvPhrases->LoadFromFile(g_pFullFileSystem, pszPath))
    {
        utils->ErrorLog("%s Failed to load %s", g_PLAPI->GetLogTag(), pszPath);
        return;
    }

    const char* language = utils->GetLanguage();

    for (KeyValues *pKey = g_kvPhrases->GetFirstTrueSubKey(); pKey; pKey = pKey->GetNextTrueSubKey()) {
        phrases[string(pKey->GetName())] = string(pKey->GetString(language));
    }
    delete g_kvPhrases;

}

const char* GetTranslation(const char* key) {
    return phrases[string(key)].c_str();
}

bool CheckGlobalCooldown() {
    if (globalRoundCooldown > roundCooldownCounter) return false;

    return true;
}

void PrintToChatAllPrefixed(const char* msg) {
    utils->PrintToChatAll("%s %s",prefix.c_str(), msg);
}
void PrintToChatPrefixed(int iSlot, const char* msg) {
    utils->PrintToChat(iSlot,"%s %s",prefix.c_str(), msg);
}

bool OnMenuCommandUsed(int iSlot, const char* content) {
    if (!admin_api->HasPermission(iSlot, adminFlag.c_str())) {
        PrintToChatPrefixed(iSlot, GetTranslation("NoPermission"));
        return false;
    }
    Menu hMenu;
    menus_api->SetTitleMenu(hMenu, GetTranslation("MainMenuTitle"));
    if (!CheckGlobalCooldown() || bRoundBinded) {
        menus_api->AddItemMenu(hMenu, "", GetTranslation("HaveActiveCooldown"), ITEM_DISABLED);
        menus_api->AddItemMenu(hMenu, "", GetTranslation("StartButton"),ITEM_DISABLED);
        menus_api->AddItemMenu(hMenu, "settings", GetTranslation("SettingsButton"));
    } else {
        menus_api->AddItemMenu(hMenu, "", GetTranslation("NoRoundCooldown"), ITEM_DISABLED);
        menus_api->AddItemMenu(hMenu, "activate", GetTranslation("StartButton"));
        menus_api->AddItemMenu(hMenu, "settings", GetTranslation("SettingsButton"));
    }

    menus_api->SetExitMenu(hMenu, true);

    menus_api->SetCallback(hMenu, [](const char* szBack, const char* szFront, int iItem, int iSlot){
        if (!szBack) return;
        if (strcmp(szBack, "settings") == 0) {
            OnSettingsButtonUsed(iSlot);
            return;
        }
        if (strcmp(szBack, "activate") == 0) {
            OnActivateButtonUsed(iSlot);
            return;
        }
    });


    menus_api->DisplayPlayerMenu(hMenu, iSlot, true, true);

    return true;
}

void OnActivateButtonUsed(int iSlot) {
    if (bRoundBinded) return;
    bRoundBinded = true;
    hpFixed = hpSetting[iSlot];
    armorFixed = armorSetting[iSlot];
    speedFixed = speedSetting[iSlot];
    gravityFixed = gravitySetting[iSlot];
    scaleFixed = scaleSetting[iSlot];
    CCSPlayerController* player = CCSPlayerController::FromSlot(iSlot);
    if (!player) return;
    char buf[256];
    g_SMAPI->Format(buf, sizeof(buf), GetTranslation("AdminStartedCR"), player->GetPlayerName());
    PrintToChatAllPrefixed(buf);
    char buf2[256];
    g_SMAPI->Format(buf2, sizeof(buf2), "HP: %i | Armor: %i | Speed: %.1f | Gravity: %.1f | Scale: %.1f",hpSetting[iSlot],armorSetting[iSlot], speedSetting[iSlot], gravitySetting[iSlot], scaleSetting[iSlot]);
    PrintToChatAllPrefixed(buf2);
}

void OnSettingsButtonUsed(int iSlot) {
    Menu hMenu;
    menus_api->SetTitleMenu(hMenu, GetTranslation("SettingsMenuTitle"));
    menus_api->AddItemMenu(hMenu, "hp", GetTranslation("HPSettingButton"));
    menus_api->AddItemMenu(hMenu, "armor", GetTranslation("ArmorSettingButton"));
    menus_api->AddItemMenu(hMenu, "speed", GetTranslation("SpeedSettingButton"));
    menus_api->AddItemMenu(hMenu, "gravity", GetTranslation("GravitySettingButton"));
    menus_api->AddItemMenu(hMenu, "scale", GetTranslation("ScaleSettingButton"));

    menus_api->SetExitMenu(hMenu, true);
    menus_api->SetBackMenu(hMenu, true);

    menus_api->SetCallback(hMenu,[](const char* szBack, const char* szFront, int iItem, int iSlot) {
        if (!szBack) return;
        if (strcmp(szBack, "back") == 0) {
            OnMenuCommandUsed(iSlot, "");
            return;
        }
        if (strcmp(szBack, "hp") == 0) {
            HPSettingMenu(iSlot);
            return;
        }
        if (strcmp(szBack, "armor") == 0) {
            ArmorSettingMenu(iSlot);
            return;
        }
        if (strcmp(szBack, "speed") == 0) {
            SpeedSettingMenu(iSlot);
            return;
        }
        if (strcmp(szBack, "gravity") == 0) {
            GravitySettingMenu(iSlot);
            return;
        }
        if (strcmp(szBack, "scale") == 0) {
            ScaleSettingMenu(iSlot);
            return;

        }
    });

    // TODO
    // 1. Настройка армора
    // 2. Настройка ХП
    // 3. Настройка скорости
    // 4. Настройка гравити
    // 5. Настройка размера


    menus_api->DisplayPlayerMenu(hMenu, iSlot, true, true);
}

void HPSettingMenu(int iSlot) {
    Menu hMenu;
    char title[256];
    g_SMAPI->Format(title,sizeof(title),"HP: %i", hpSetting[iSlot]);
    menus_api->SetTitleMenu(hMenu, title);

    menus_api->AddItemMenu(hMenu, "1", "1");
    menus_api->AddItemMenu(hMenu, "50", "50");
    menus_api->AddItemMenu(hMenu, "100", GetTranslation("DefaultValue"));
    menus_api->AddItemMenu(hMenu, "200", "200");
    menus_api->AddItemMenu(hMenu, "300", "300");

    menus_api->SetExitMenu(hMenu, true);
    menus_api->SetBackMenu(hMenu, true);

    menus_api->SetCallback(hMenu, [](const char* szBack, const char* szFront, int iItem, int iSlot) {
        if (!szBack) return;

        if (strcmp(szBack, "back") == 0) {
            OnSettingsButtonUsed(iSlot);
            return;
        }
        if (iItem < 7) {
            hpSetting[iSlot] = atoi(szBack);
            HPSettingMenu(iSlot);
        }
    });
    menus_api->DisplayPlayerMenu(hMenu,iSlot, true ,true);
}

void ArmorSettingMenu(int iSlot) {
    Menu hMenu;
    char title[256];
    g_SMAPI->Format(title,sizeof(title),"Armor: %i", armorSetting[iSlot]);
    menus_api->SetTitleMenu(hMenu, title);
    menus_api->AddItemMenu(hMenu, "0", GetTranslation("DefaultValue"));
    menus_api->AddItemMenu(hMenu, "25", "25");
    menus_api->AddItemMenu(hMenu, "50", "50");
    menus_api->AddItemMenu(hMenu, "75", "75");
    menus_api->AddItemMenu(hMenu, "100", "100");

    menus_api->SetExitMenu(hMenu, true);
    menus_api->SetBackMenu(hMenu, true);

    menus_api->SetCallback(hMenu, [](const char* szBack, const char* szFront, int iItem, int iSlot) {
        if (!szBack) return;

        if (strcmp(szBack, "back") == 0) {
            OnSettingsButtonUsed(iSlot);
            return;
        }
        if (iItem < 7) {
            armorSetting[iSlot] = atoi(szBack);
            ArmorSettingMenu(iSlot);
        }
    });
    menus_api->DisplayPlayerMenu(hMenu,iSlot, true ,true);
}

void ApplyCustomSettings(CCSPlayerPawn* pPawn) {
    pPawn->m_iHealth = hpFixed;
    pPawn->m_ArmorValue = armorFixed;
    pPawn->m_flVelocityModifier = speedFixed;
    pPawn->m_flGravityScale = gravityFixed;
    pPawn->m_CBodyComponent->m_pSceneNode->m_flScale = scaleFixed;

    utils->SetStateChanged(pPawn, "CCSPlayerPawnBase", "m_iHealth");
    utils->SetStateChanged(pPawn, "CCSPlayerPawnBase", "m_ArmorValue");
    utils->SetStateChanged(pPawn, "CCSPlayerPawnBase", "m_flVelocityModifier");
    utils->SetStateChanged(pPawn, "CCSPlayerPawnBase", "m_flGravityScale");
    utils->SetStateChanged(pPawn, "CBaseModelEntity", "m_flScale");
}

void ApplyDefaultSettingsToPlayer(int iSlot) {
        CCSPlayerController* player = CCSPlayerController::FromSlot(iSlot);
        if (!player || !player->IsConnected() || player->IsBot()) return;
        CCSPlayerPawn* pPawn = player->GetPlayerPawn();
        if (!pPawn || !pPawn->IsAlive()) return;

        pPawn->m_flVelocityModifier = 1.0f;
        pPawn->m_flGravityScale = 1.0f;
        pPawn->m_CBodyComponent->m_pSceneNode->m_flScale = 1.0f;

        utils->SetStateChanged(pPawn, "CCSPlayerPawnBase", "m_iHealth");
        utils->SetStateChanged(pPawn, "CCSPlayerPawnBase", "m_ArmorValue");
        utils->SetStateChanged(pPawn, "CCSPlayerPawnBase", "m_flVelocityModifier");
        utils->SetStateChanged(pPawn, "CCSPlayerPawnBase", "m_flGravityScale");
        utils->SetStateChanged(pPawn, "CBaseModelEntity", "m_flScale");
}

void ApplyAllDefaultSettings() {
    for  (int i = 0; i<64; i++) {
        CCSPlayerController* player = CCSPlayerController::FromSlot(i);
        if (!player || !player->IsConnected() || player->IsBot()) continue;
        CCSPlayerPawn* pPawn = player->GetPlayerPawn();
        if (!pPawn || !pPawn->IsAlive()) continue;

        pPawn->m_flVelocityModifier = 1.0f;
        pPawn->m_flGravityScale = 1.0f;
        pPawn->m_CBodyComponent->m_pSceneNode->m_flScale = 1.0f;

        utils->SetStateChanged(pPawn, "CCSPlayerPawnBase", "m_iHealth");
        utils->SetStateChanged(pPawn, "CCSPlayerPawnBase", "m_ArmorValue");
        utils->SetStateChanged(pPawn, "CCSPlayerPawnBase", "m_flVelocityModifier");
        utils->SetStateChanged(pPawn, "CCSPlayerPawnBase", "m_flGravityScale");
        utils->SetStateChanged(pPawn, "CBaseModelEntity", "m_flScale");
    }
}

void SpeedSettingMenu(int iSlot) {
    Menu hMenu;
    char title[256];
    g_SMAPI->Format(title,sizeof(title),"Speed: %.1fx", speedSetting[iSlot]);
    menus_api->SetTitleMenu(hMenu, title);
    menus_api->AddItemMenu(hMenu, "0.5", "0.5x");
    menus_api->AddItemMenu(hMenu, "0.7", "0.7x");
    menus_api->AddItemMenu(hMenu, "1.0", GetTranslation("DefaultValue"));
    menus_api->AddItemMenu(hMenu, "1.2", "1.2x");
    menus_api->AddItemMenu(hMenu, "1.5", "1.5x");

    menus_api->SetExitMenu(hMenu, true);
    menus_api->SetBackMenu(hMenu, true);

    menus_api->SetCallback(hMenu, [](const char* szBack, const char* szFront, int iItem, int iSlot) {
        if (!szBack) return;

        if (strcmp(szBack, "back") == 0) {
            OnSettingsButtonUsed(iSlot);
            return;
        }
        if (iItem < 7) {
            speedSetting[iSlot] = atof(szBack);
            SpeedSettingMenu(iSlot);
        }
    });
    menus_api->DisplayPlayerMenu(hMenu,iSlot, true ,true);
}

void GravitySettingMenu(int iSlot) {
    Menu hMenu;
    char title[256];
    g_SMAPI->Format(title,sizeof(title),"Gravity: %.1fx", gravitySetting[iSlot]);
    menus_api->SetTitleMenu(hMenu, title);
    menus_api->AddItemMenu(hMenu, "0.5", "0.5x");
    menus_api->AddItemMenu(hMenu, "0.7", "0.7x");
    menus_api->AddItemMenu(hMenu, "1.0", GetTranslation("DefaultValue"));
    menus_api->AddItemMenu(hMenu, "1.3", "1.3x");
    menus_api->AddItemMenu(hMenu, "2.5", "2.5x");

    menus_api->SetExitMenu(hMenu, true);
    menus_api->SetBackMenu(hMenu, true);

    menus_api->SetCallback(hMenu, [](const char* szBack, const char* szFront, int iItem, int iSlot) {
        if (!szBack) return;

        if (strcmp(szBack, "back") == 0) {
            OnSettingsButtonUsed(iSlot);
            return;
        }
        if (iItem < 7) {
            gravitySetting[iSlot] = atof(szBack);
            GravitySettingMenu(iSlot);
        }
    });
    menus_api->DisplayPlayerMenu(hMenu,iSlot, true ,true);
}

void ScaleSettingMenu(int iSlot) {
    Menu hMenu;
    char title[256];
    g_SMAPI->Format(title,sizeof(title),"Scale: %.1fx", scaleSetting[iSlot]);
    menus_api->SetTitleMenu(hMenu, title);
    menus_api->AddItemMenu(hMenu, "0.5", "0.5x");
    menus_api->AddItemMenu(hMenu, "0.7", "0.7x");
    menus_api->AddItemMenu(hMenu, "1.0", GetTranslation("DefaultValue"));
    menus_api->AddItemMenu(hMenu, "1.3", "1.3x");
    menus_api->AddItemMenu(hMenu, "1.5", "1.5x");

    menus_api->SetExitMenu(hMenu, true);
    menus_api->SetBackMenu(hMenu, true);

    menus_api->SetCallback(hMenu, [](const char* szBack, const char* szFront, int iItem, int iSlot) {
        if (!szBack) return;

        if (strcmp(szBack, "back") == 0) {
            OnSettingsButtonUsed(iSlot);
            return;
        }
        if (iItem < 7) {
            scaleSetting[iSlot] = atof(szBack);
            ScaleSettingMenu(iSlot);
        }
    });
    menus_api->DisplayPlayerMenu(hMenu,iSlot, true ,true);
}

void OnRoundStart(const char* szName, IGameEvent* pEvent, bool bDontBroadcast) {
    if (!bRoundBinded) {
        ApplyAllDefaultSettings();
        return;
    }
    utils->CreateTimer(1.0f, []() {
        for (int i = 0; i < 64;i++) {
            CCSPlayerController* player = CCSPlayerController::FromSlot(i);
            if (!player || !player->IsConnected() || player->IsBot()) continue;
            CCSPlayerPawn* pPawn = player->GetPlayerPawn();
            if (!pPawn || !pPawn->IsAlive()) continue;

            ApplyCustomSettings(pPawn);
        }
        return -1.0f;
    });
    bRoundBinded = false;
    roundCooldownCounter = 0;
    autoRoundCounter = 0;
}

void AutoRoundFunc() {
    if (bRoundBinded || !CheckGlobalCooldown() || autoRoundCfg == 0) return;
    bRoundBinded = true;

    static random_device rd;
    static mt19937 gen(rd());

    hpFixed      = uniform_int_distribution<int>(1, 300)(gen);
    armorFixed   = uniform_int_distribution<int>(0, 100)(gen);
    speedFixed   = uniform_real_distribution<float>(0.5f, 1.5f)(gen);
    gravityFixed = uniform_real_distribution<float>(0.5f, 2.5f)(gen);
    scaleFixed   = uniform_real_distribution<float>(0.5f, 1.5f)(gen);

    char buf[256];
    g_SMAPI->Format(buf, sizeof(buf), GetTranslation("AdminStartedCR"), "Auto");
    PrintToChatAllPrefixed(buf);
    char buf2[256];
    g_SMAPI->Format(buf2, sizeof(buf2), "HP: %i | Armor: %i | Speed: %.1f | Gravity: %.1f | Scale: %.1f",hpFixed,armorFixed,speedFixed,gravityFixed,scaleFixed);
    PrintToChatAllPrefixed(buf2);
}

void OnRoundEnd(const char* szName, IGameEvent* pEvent, bool bDontBroadcast) {
    roundCooldownCounter += 1;
    if (roundCooldownCounter >= globalRoundCooldown) {
        autoRoundCounter += 1;
        if (roundCooldownCounter == globalRoundCooldown) PrintToChatAllPrefixed(GetTranslation("CooldownGone"));;
    }
    if (autoRoundCounter == autoRoundCfg) AutoRoundFunc();
}

void OnPlayerDisconnect(const char* szName, IGameEvent* pEvent, bool bDontBroadcast) {
    int iSlot = pEvent->GetInt("userid");
    hpSetting[iSlot] = 100;
    armorSetting[iSlot] = 0;
    speedSetting[iSlot] = 1.0;
    gravitySetting[iSlot] = 1.0;
    scaleSetting[iSlot] = 1.0;
}

CGameEntitySystem* GameEntitySystem()
{
    return utils ? utils->GetCGameEntitySystem() : nullptr;
}

void StartupServer()
{
    g_pGameEntitySystem = GameEntitySystem();
    g_pEntitySystem = utils->GetCEntitySystem();
    gpGlobals = utils->GetCGlobalVars();
    META_CONPRINTF("%s Plugin started successfully. Marking system ready.\n", g_PLAPI->GetLogTag());
}

bool CustomRounds::Load(PluginId id, ISmmAPI* ismm, char* error, size_t maxlen, bool late)
{
    PLUGIN_SAVEVARS();

    GET_V_IFACE_CURRENT(GetEngineFactory, g_pCVar, ICvar, CVAR_INTERFACE_VERSION);
    GET_V_IFACE_ANY(GetEngineFactory, g_pSchemaSystem, ISchemaSystem, SCHEMASYSTEM_INTERFACE_VERSION);
    GET_V_IFACE_CURRENT(GetFileSystemFactory, g_pFullFileSystem, IFileSystem, FILESYSTEM_INTERFACE_VERSION);
    GET_V_IFACE_CURRENT(GetEngineFactory, engine, IVEngineServer2, SOURCE2ENGINETOSERVER_INTERFACE_VERSION);
    GET_V_IFACE_ANY(GetServerFactory, g_pSource2Server, ISource2Server, SOURCE2SERVER_INTERFACE_VERSION);
    GET_V_IFACE_ANY(GetServerFactory, g_pSource2GameClients, IServerGameClients, SOURCE2GAMECLIENTS_INTERFACE_VERSION);

    ConVar_Register(FCVAR_SERVER_CAN_EXECUTE | FCVAR_GAMEDLL);
    g_SMAPI->AddListener(this, this);

    return true;
}

void CustomRounds::AllPluginsLoaded() {
    int ret;
    utils = (IUtilsApi*)g_SMAPI->MetaFactory(Utils_INTERFACE, &ret, nullptr);
    if (ret == META_IFACE_FAILED) {
        ConColorMsg(Color(255,0,0,255), "[%s] Missing Utils system plugin\n", g_PLAPI->GetLogTag());
        engine->ServerCommand(("meta unload " + std::to_string(g_PLID)).c_str());
        return;
    }

    menus_api = (IMenusApi*)g_SMAPI->MetaFactory(Menus_INTERFACE, &ret, nullptr);
    if (ret == META_IFACE_FAILED) {
        ConColorMsg(Color(255,0,0,255), "[%s] Missing Utils system plugin\n", g_PLAPI->GetLogTag());
        engine->ServerCommand(("meta unload " + std::to_string(g_PLID)).c_str());
        return;
    }

    admin_api = (IAdminApi*)g_SMAPI->MetaFactory(Admin_INTERFACE, &ret, nullptr);
    if (ret == META_IFACE_FAILED) {
        ConColorMsg(Color(255,0,0,255), "[%s] Missing Admin system plugin\n", g_PLAPI->GetLogTag());
        engine->ServerCommand(("meta unload " + std::to_string(g_PLID)).c_str());
        return;
    }
    // HOOKS
    utils->HookEvent(g_PLID, "round_start", OnRoundStart);
    utils->HookEvent(g_PLID, "round_end", OnRoundEnd);
    utils->HookEvent(g_PLID, "player_disconnect", OnPlayerDisconnect);

    // COMMANDS
    utils->RegCommand(g_PLID,{"mm_cr","mm_customrounds"}, {"!cr","!customrounds"}, OnMenuCommandUsed);

    LoadTranslations();
    LoadConfig();

    utils->StartupServer(g_PLID, StartupServer);
    pluginLoaded = true;

}

bool CustomRounds::Unload(char* error, size_t maxlen)
{
    utils->ClearAllHooks(g_PLID);
    ConVar_Unregister();
    return true;
}

const char* CustomRounds::GetAuthor() { return "niffox"; }
const char* CustomRounds::GetDate() { return __DATE__; }
const char* CustomRounds::GetDescription() { return "Custom rounds for admin system"; }
const char* CustomRounds::GetLicense() { return "Free"; }
const char* CustomRounds::GetLogTag() { return "[AS] CR"; }
const char* CustomRounds::GetName() { return "[AS] Custom Rounds"; }
const char* CustomRounds::GetURL() { return ""; }
const char* CustomRounds::GetVersion() { return "1.0.0"; }