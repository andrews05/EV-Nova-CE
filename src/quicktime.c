#include <windows.h>
#include <stdio.h>
#include <mmsystem.h>
#include "macros/patch.h"
#include "nova.h"

// Play the intro music via windows native APIs rather than QuickTime.


void setIntroMusicVolume() {
    int volume = g_nv_volume * 125;
    if (volume > 1000) {
        volume = 1000;
    }
    char command[256];
    sprintf(command, "setaudio novamusic volume to %d", volume);
    mciSendString(command, NULL, 0, NULL);
}

LJMP(0x004AB5D0, _playIntroMusic);
void playIntroMusic() {
    if (!g_nv_playIntroMusic) {
        return;
    }

    char fileName[256];
    char temp1[1024];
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
    sprintf(temp1, "open \"%s\" type MPEGVideo alias novamusic", temp2);
    mciSendString(temp1, NULL, 0, NULL);
    setIntroMusicVolume();
    mciSendString("play novamusic", NULL, 0, NULL);
}

LJMP(0x004AB820, _stopIntroMusic);
void stopIntroMusic() {
    mciSendString("stop novamusic", NULL, 0, NULL);
    mciSendString("close novamusic", NULL, 0, NULL);
}

LJMP(0x004AB8D0, _checkIntroMusic);
void checkIntroMusic(bool force) {
    if (force) {
        char mode[32] = {0};
        mciSendString("status novamusic mode", mode, sizeof(mode), NULL);
        if (strcmp(mode, "stopped") == 0) {
            mciSendString("close novamusic", NULL, 0, NULL);
            return;
        }
        setIntroMusicVolume();
    }
}
