#include <windows.h>
#include <stdio.h>
#include <string>
#include <mfapi.h>
#include <mfplay.h>
#include <mfmediaengine.h>
#include <shlwapi.h>
#include "macros/patch.h"
#include "nova.h"

// Play the intro music via windows native APIs rather than QuickTime.


extern "C" {
    class EngineNotify final : public IMFMediaEngineNotify {
        volatile LONG refs_ = 1;
        IMFMediaEngine* engine_ = nullptr;

    public:
        void SetEngine(IMFMediaEngine* engine) {
            engine_ = engine;
        }

        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** out) override {
            if (!out) return E_POINTER;
            *out = nullptr;
            if (IsEqualIID(iid, __uuidof(IUnknown)) || IsEqualIID(iid, __uuidof(IMFMediaEngineNotify))) {
                *out = static_cast<IMFMediaEngineNotify*>(this);
                AddRef();
                return S_OK;
            }
            return E_NOINTERFACE;
        }

        ULONG STDMETHODCALLTYPE AddRef() override {
            return InterlockedIncrement(&refs_);
        }

        ULONG STDMETHODCALLTYPE Release() override {
            ULONG n = InterlockedDecrement(&refs_);
            if (n == 0) delete this;
            return n;
        }

        HRESULT STDMETHODCALLTYPE EventNotify(DWORD event, DWORD_PTR param1, DWORD param2) override {
            if (event == MF_MEDIA_ENGINE_EVENT_CANPLAY && engine_) {
                return engine_->Play();
            }
            if (event == MF_MEDIA_ENGINE_EVENT_ERROR) {
                char msg[256];
                sprintf(msg, "Media Engine error: 0x%08lX, 0x%08lX", param1, param2);
                MessageBoxA(nullptr, msg, "Error", MB_OK);
            }
            return S_OK;
        }
    };

    IMFPMediaPlayer* g_player = nullptr;
    IMFMediaEngine* g_engine = nullptr;
    EngineNotify* g_notify = nullptr;
    bool didMfStartup = false;

    bool ensureMfStartup() {
        if (!didMfStartup) {
            HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
            if (SUCCEEDED(hr)) {
                hr = MFStartup(MF_VERSION);
                if (SUCCEEDED(hr)) {
                    g_notify = new EngineNotify();
                }
            }
            didMfStartup = SUCCEEDED(hr);
        }
        return didMfStartup;
    }

    bool locateMediaFile(char *fileNamePStr, char *outCstr) {
        char fileName[256];
        char temp1[512];
        nv_CStringFromPString(fileName, fileNamePStr);
        if (g_pluginsFallback) {
            sprintf(temp1, "Plug-ins:%s", fileName);
        } else {
            sprintf(temp1, "Nova Plug-ins:%s", fileName);
        }
        nv_ConvertMacPathToWin(outCstr, temp1);
        if (nv_FileExists(outCstr)) {
            return true;
        }
        if (g_novaFilesFallback) {
            sprintf(temp1, "9:Nova Files:%s", fileName);
        } else {
            sprintf(temp1, "Nova Files:%s", fileName);
        }
        nv_ConvertMacPathToWin(outCstr, temp1);
        if (nv_FileExists(outCstr)) {
            return true;
        }
        return false;
    }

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
        char filePath[MAX_PATH];
        // Load the intro music file name from STR# 130, entry 2
        nv_LoadStringFromList(fileName, 130, 2);
        if (!locateMediaFile(fileName, filePath)) {
            return;
        }

        if (!ensureMfStartup()) {
            return;
        }
        std::wstring widePath(filePath, filePath + strlen(filePath));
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

    // Shipyard
    LJMP(0x0049D7C0, _playShipyardMovie);
    void playShipyardMovie(char *name, NVContext context, QDRect *rect) {
        char filePath[MAX_PATH];
        if (!locateMediaFile(name, filePath)) {
            return;
        }
        if (!ensureMfStartup()) {
            return;
        }

        IMFMediaEngineClassFactory* factory = nullptr;
        IMFAttributes* attributes = nullptr;
        HRESULT hr = CoCreateInstance(CLSID_MFMediaEngineClassFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
        if (FAILED(hr)) {
            return;
        }
        hr = MFCreateAttributes(&attributes, 2);
        hr = attributes->SetUnknown(MF_MEDIA_ENGINE_CALLBACK, g_notify);
        hr = attributes->SetUINT64(MF_MEDIA_ENGINE_PLAYBACK_HWND, reinterpret_cast<UINT64>(g_nv_hwnd));
        hr = factory->CreateInstance(0, attributes, &g_engine);
        g_notify->SetEngine(g_engine);
        std::wstring widePath(filePath, filePath + strlen(filePath));
        wchar_t url[4096];
        DWORD urlLength = ARRAYSIZE(url);
        hr = UrlCreateFromPathW(widePath.c_str(), url, &urlLength, 0);
        hr = g_engine->SetSource(url);
    }
};
