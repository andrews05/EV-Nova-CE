#include <windows.h>
#include <stdio.h>
#include <string>
#include <mfapi.h>
#include <mfplay.h>
#include "macros/patch.h"
#include "nova.h"

// Play the intro music via windows native APIs rather than QuickTime.


extern "C" {
    IMFPMediaPlayer* g_player = nullptr;

    void setIntroMusicVolume() {
        if (!g_player) {
            return;
        }
        float volume = g_nv_volume * 1.0/8;
        if (volume > 1.0) {
            volume = 1.0;
        }
        g_player->SetVolume(volume);
    }

    LJMP(0x004AB5D0, _playIntroMusic);
    void playIntroMusic() {
        if (!g_nv_playIntroMusic) {
            return;
        }

        char fileName[256];
        char temp1[512];
        char temp2[512];
        // Load the intro music file name from STR# 130, entry 2
        nv_LoadStringFromList(temp1, 130, 2);
        nv_CStringFromPString(fileName, temp1);
        if (g_pluginsFallback) {
            sprintf(temp1, "Plug-ins:%s", fileName);
        } else {
            sprintf(temp1, "Nova Plug-ins:%s", fileName);
        }
        nv_ConvertMacPathToWin(temp2, temp1);
        if (!nv_FileExists(temp2)) {
            if (g_novaFilesFallback) {
                sprintf(temp1, "9:Nova Files:%s", fileName);
            } else {
                sprintf(temp1, "Nova Files:%s", fileName);
            }
            nv_ConvertMacPathToWin(temp2, temp1);
            if (!nv_FileExists(temp2)) {
                return;
            }
        }

        HRESULT hr = MFStartup(MF_VERSION);
        if (FAILED(hr)) {
            return;
        }
        std::wstring widePath(temp2, temp2 + strlen(temp2));
        MFPCreateMediaPlayer(widePath.c_str(), TRUE, 0, nullptr, nullptr, &g_player);
        setIntroMusicVolume();
    }

    LJMP(0x004AB820, _stopIntroMusic);
    void stopIntroMusic() {
        if (g_player) {
            g_player->Shutdown();
            g_player->Release();
            g_player = nullptr;
        }
    }

    LJMP(0x004AB8D0, _checkIntroMusic);
    void checkIntroMusic(bool force) {
        if (force && g_player) {
            MFP_MEDIAPLAYER_STATE state = MFP_MEDIAPLAYER_STATE_EMPTY;
            g_player->GetState(&state);
            if (state == MFP_MEDIAPLAYER_STATE_STOPPED) {
                stopIntroMusic();
                return;
            }
            setIntroMusicVolume();
        }
    }
};
