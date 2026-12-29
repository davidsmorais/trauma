/* What parecord and setpriv do on Linux: record a track, and end with the program that started us. */
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <stdint.h>
#include <string.h>
#include <tlhelp32.h>

enum { RATE = 16000 };

static const GUID clsid_enumerator = {0xBCDE0395, 0xE52F, 0x467C, {0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E}};
static const GUID iid_enumerator = {0xA95664D2, 0x9614, 0x4F35, {0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6}};
static const GUID iid_client = {0x1CB9AD4C, 0xDBFA, 0x4C32, {0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2}};
static const GUID iid_capture = {0xC8ADBD64, 0xE71E, 0x48A0, {0xA4, 0xDE, 0x18, 0x5C, 0x39, 0x5C, 0xD3, 0x17}};

typedef struct {
    IAudioClient *client;
    IAudioCaptureClient *capture;
    WCHAR *id;
} Device;

static void CALLBACK parent_gone(void *unused, BOOLEAN timed_out) {
    (void)unused, (void)timed_out;
    TerminateProcess(GetCurrentProcess(), 1);
}

static uint64_t born(HANDLE process) {
    FILETIME made, x, y, z;
    if (!GetProcessTimes(process, &made, &x, &y, &z)) return 0;
    return (uint64_t)made.dwHighDateTime << 32 | made.dwLowDateTime;
}

static DWORD parent_id(void) {
    DWORD parent = 0, me = GetCurrentProcessId();
    HANDLE all = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (all == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W p = {.dwSize = sizeof p};
    for (BOOL ok = Process32FirstW(all, &p); ok; ok = Process32NextW(all, &p)) {
        if (p.th32ProcessID == me) { parent = p.th32ParentProcessID; break; }
    }
    CloseHandle(all);
    return parent;
}

/* Everything we start ends when we do, also after a crash: Windows closes the job's last handle for
 * us. With to_parent we also end when the program that started us does. */
void trauma_tie(int32_t to_parent) {
    HANDLE job = CreateJobObjectW(NULL, NULL);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits = {.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE};
    if (job && SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof limits)) AssignProcessToJobObject(job, GetCurrentProcess());
    if (!to_parent) return;
    HANDLE parent = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, parent_id());
    /* A parent younger than us is another program that got the id of the real one. */
    if (!parent || born(parent) > born(GetCurrentProcess())) parent_gone(NULL, FALSE);
    HANDLE wait;
    RegisterWaitForSingleObject(&wait, parent, parent_gone, NULL, INFINITE, WT_EXECUTEONLYONCE);
}

static void shut(Device *d) {
    if (d->capture) IAudioCaptureClient_Release(d->capture);
    if (d->client) IAudioClient_Release(d->client);
    CoTaskMemFree(d->id);
    memset(d, 0, sizeof *d);
}

static HRESULT default_device(IMMDeviceEnumerator *all, int system, IMMDevice **out, WCHAR **id) {
    HRESULT r = IMMDeviceEnumerator_GetDefaultAudioEndpoint(all, system ? eRender : eCapture, eConsole, out);
    if (FAILED(r)) return r;
    r = IMMDevice_GetId(*out, id);
    if (FAILED(r)) IMMDevice_Release(*out);
    return r;
}

static HRESULT start(IMMDeviceEnumerator *all, int system, Device *d) {
    IMMDevice *device;
    HRESULT r = default_device(all, system, &device, &d->id);
    if (FAILED(r)) return r;
    /* Windows converts whatever the device uses to what the models want. */
    WAVEFORMATEX f = {.wFormatTag = WAVE_FORMAT_PCM, .nChannels = 1, .nSamplesPerSec = RATE, .nAvgBytesPerSec = RATE * 2, .nBlockAlign = 2, .wBitsPerSample = 16};
    DWORD flags = AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY | (system ? AUDCLNT_STREAMFLAGS_LOOPBACK : 0);
    r = IMMDevice_Activate(device, &iid_client, CLSCTX_ALL, NULL, (void **)&d->client);
    if (SUCCEEDED(r)) r = IAudioClient_Initialize(d->client, AUDCLNT_SHAREMODE_SHARED, flags, 20000000 /* 2 s */, 0, &f, NULL);
    if (SUCCEEDED(r)) r = IAudioClient_GetService(d->client, &iid_capture, (void **)&d->capture);
    if (SUCCEEDED(r)) r = IAudioClient_Start(d->client);
    IMMDevice_Release(device);
    if (FAILED(r)) shut(d);
    return r;
}

static int moved(IMMDeviceEnumerator *all, int system, const Device *d) {
    IMMDevice *device;
    WCHAR *id;
    if (FAILED(default_device(all, system, &device, &id))) return 0;
    int other = wcscmp(id, d->id) != 0;
    CoTaskMemFree(id);
    IMMDevice_Release(device);
    return other;
}

/* samples may be NULL, for silence. */
static int put(HANDLE file, const void *samples, uint64_t count) {
    static const char quiet[RATE * 2];
    while (count) {
        DWORD part = (DWORD)(count < RATE ? count : RATE), done;
        if (!WriteFile(file, samples ? samples : quiet, part * 2, &done, NULL) || done != part * 2) return 0;
        if (samples) samples = (const char *)samples + part * 2;
        count -= part;
    }
    return 1;
}

/* Time the computer spent asleep does not count. */
static uint64_t now_100ns(void) {
    ULONGLONG t;
    QueryUnbiasedInterruptTime(&t);
    return t;
}

/* Records the default microphone, or what the default speakers play, as raw 16-bit mono until this
 * process is ended. A file that exists is added to: that is how a recording goes on after a pause. Every write is complete, so being ended abruptly loses nothing that was heard.
 * Returns only when it fails: -1 without a file, -2 without a device, -3 with a full disk. */
int32_t trauma_record(int32_t system, const uint8_t *path_p, size_t path_n) {
    WCHAR path[4096];
    int n = path_n < 4096 ? MultiByteToWideChar(CP_UTF8, 0, (const char *)path_p, (int)path_n, path, 4095) : 0;
    path[n] = 0;
    HANDLE file = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE || !SetFilePointerEx(file, (LARGE_INTEGER){0}, NULL, FILE_END)) return -1;
    IMMDeviceEnumerator *all;
    Device d = {0};
    if (FAILED(CoInitializeEx(NULL, COINIT_MULTITHREADED)) || FAILED(CoCreateInstance(&clsid_enumerator, NULL, CLSCTX_ALL, &iid_enumerator, (void **)&all))) return -2;
    if (FAILED(start(all, system, &d))) return -2;

    uint64_t began = now_100ns(), looked = began, written = 0;
    for (;;) {
        Sleep(10);
        HRESULT r = S_OK;
        while (d.capture) {
            BYTE *data;
            UINT32 frames;
            DWORD flags;
            r = IAudioCaptureClient_GetBuffer(d.capture, &data, &frames, &flags, NULL, NULL);
            if (r != S_OK) break;
            if (!put(file, flags & AUDCLNT_BUFFERFLAGS_SILENT ? NULL : data, frames)) return -3;
            written += frames;
            IAudioCaptureClient_ReleaseBuffer(d.capture, frames);
        }
        if (FAILED(r)) shut(&d);

        /* Windows sends nothing while the speakers are silent or a device is gone. Without filling
         * that in, the two tracks would drift apart. */
        uint64_t now = now_100ns(), due = (now - began) / 625;
        if (written + RATE * 3 / 10 < due) {
            if (!put(file, NULL, due - written)) return -3;
            written = due;
        }
        /* Follow the user to another headset. */
        if (now - looked > 10000000) {
            looked = now;
            if (d.client && moved(all, system, &d)) shut(&d);
            if (!d.client) start(all, system, &d);
        }
    }
}
