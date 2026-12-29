#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "play_api.h"

#define ROM_BYTES 2097152u
#define ROM_TITLE 0x7FC0u
#define WIDTH 256
#define HEIGHT 224
#define RAW_WIDTH 512
#define RAW_HEIGHT 480
#define TOP 8
#define SCALE 3
#define SAMPLES 534u
#define SAMPLE_RATE 32040u
#define CHANNELS 2u
#define BUFFERS 6u
#define FRAMES_A_SECOND 60

typedef struct {
    HWAVEOUT device;
    HANDLE ready;
    WAVEHDR headers[BUFFERS];
    int16_t samples[BUFFERS][SAMPLES * CHANNELS];
    uint32_t next;
} Speaker;

typedef struct {
    const char *rom;
    uint32_t frames;
    bool verify;
    bool hidden;
} Options;

typedef struct {
    int key;
    uint32_t button;
} Key;

static const Key keys[] = {
    {'Z', 1u << 0},      {'X', 1u << 1},     {VK_RSHIFT, 1u << 2}, {VK_RETURN, 1u << 3},
    {VK_UP, 1u << 4},    {VK_DOWN, 1u << 5}, {VK_LEFT, 1u << 6},   {VK_RIGHT, 1u << 7},
    {'C', 1u << 8},      {'S', 1u << 9},     {'A', 1u << 10},      {'D', 1u << 11},
};

static uint8_t raw[RAW_WIDTH * RAW_HEIGHT * 4];
static uint32_t picture[WIDTH * HEIGHT];
static bool is_open = true;

static void paint(HWND window, HDC target) {
    BITMAPINFO info = {.bmiHeader = {.biSize = sizeof(BITMAPINFOHEADER), .biWidth = WIDTH, .biHeight = -HEIGHT, .biPlanes = 1, .biBitCount = 32}};
    RECT area;
    GetClientRect(window, &area);
    StretchDIBits(target, 0, 0, area.right, area.bottom, 0, 0, WIDTH, HEIGHT, picture, &info, DIB_RGB_COLORS, SRCCOPY);
}

static LRESULT CALLBACK handle(HWND window, UINT message, WPARAM first, LPARAM second) {
    if (message == WM_DESTROY || (message == WM_KEYDOWN && first == VK_ESCAPE)) {
        is_open = false;
        return 0;
    }
    if (message == WM_PAINT) {
        PAINTSTRUCT area;
        paint(window, BeginPaint(window, &area));
        EndPaint(window, &area);
        return 0;
    }
    return DefWindowProcA(window, message, first, second);
}

static HWND open_window(void) {
    WNDCLASSA kind = {.lpfnWndProc = handle, .hInstance = GetModuleHandleA(NULL), .hCursor = LoadCursorA(NULL, (LPCSTR)IDC_ARROW), .lpszClassName = "mmx3"};
    RECT area = {0, 0, WIDTH * SCALE, HEIGHT * SCALE};
    RegisterClassA(&kind);
    AdjustWindowRect(&area, WS_OVERLAPPEDWINDOW, FALSE);
    return CreateWindowExA(0, "mmx3", "Mega Man X3 in C", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, area.right - area.left, area.bottom - area.top, NULL, NULL, kind.hInstance, NULL);
}

static void take_messages(void) {
    MSG message;
    while (PeekMessageA(&message, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
}

static uint32_t held_buttons(HWND window) {
    uint32_t buttons = 0u;
    if (GetForegroundWindow() != window) {
        return 0u;
    }
    for (uint32_t i = 0u; i < sizeof(keys) / sizeof(keys[0]); i++) {
        if (GetAsyncKeyState(keys[i].key) < 0) {
            buttons |= keys[i].button;
        }
    }
    return buttons;
}

static void show(HWND window, Play *play) {
    HDC target = GetDC(window);
    play_picture(play, raw);
    for (uint32_t y = 0u; y < HEIGHT; y++) {
        for (uint32_t x = 0u; x < WIDTH; x++) {
            uint32_t colour;
            memcpy(&colour, &raw[((y + TOP) * 2u * RAW_WIDTH + x * 2u) * 4u], sizeof(colour));
            picture[y * WIDTH + x] = colour >> 8;
        }
    }
    paint(window, target);
    ReleaseDC(window, target);
}

static bool open_speaker(Speaker *speaker) {
    WAVEFORMATEX format = {.wFormatTag = WAVE_FORMAT_PCM, .nChannels = CHANNELS, .nSamplesPerSec = SAMPLE_RATE, .wBitsPerSample = 16};
    format.nBlockAlign = (WORD)(CHANNELS * sizeof(int16_t));
    format.nAvgBytesPerSec = SAMPLE_RATE * format.nBlockAlign;
    speaker->ready = CreateEventA(NULL, FALSE, FALSE, NULL);
    if (waveOutOpen(&speaker->device, WAVE_MAPPER, &format, (DWORD_PTR)speaker->ready, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
        speaker->device = NULL;
        return false;
    }
    for (uint32_t i = 0u; i < BUFFERS; i++) {
        speaker->headers[i] = (WAVEHDR){.lpData = (LPSTR)speaker->samples[i], .dwBufferLength = sizeof(speaker->samples[i])};
        waveOutPrepareHeader(speaker->device, &speaker->headers[i], sizeof(WAVEHDR));
        speaker->headers[i].dwFlags |= WHDR_DONE;
    }
    return true;
}

static void sound_frame(Speaker *speaker, const Play *play) {
    WAVEHDR *header = &speaker->headers[speaker->next];
    while ((header->dwFlags & WHDR_DONE) == 0u) {
        WaitForSingleObject(speaker->ready, 1000u / FRAMES_A_SECOND);
    }
    play_sound(play, speaker->samples[speaker->next], SAMPLES);
    header->dwFlags &= ~(DWORD)WHDR_DONE;
    waveOutWrite(speaker->device, header, sizeof(WAVEHDR));
    speaker->next = (speaker->next + 1u) % BUFFERS;
}

static void close_speaker(Speaker *speaker) {
    if (speaker->device) {
        waveOutReset(speaker->device);
        for (uint32_t i = 0u; i < BUFFERS; i++) {
            waveOutUnprepareHeader(speaker->device, &speaker->headers[i], sizeof(WAVEHDR));
        }
        waveOutClose(speaker->device);
    }
}

static void wait_for_frame(LARGE_INTEGER *due) {
    LARGE_INTEGER now;
    LARGE_INTEGER second;
    QueryPerformanceFrequency(&second);
    QueryPerformanceCounter(&now);
    if (now.QuadPart < due->QuadPart) {
        Sleep((DWORD)((due->QuadPart - now.QuadPart) * 1000 / second.QuadPart));
    } else {
        *due = now;
    }
    due->QuadPart += second.QuadPart / FRAMES_A_SECOND;
}

static uint8_t *read_rom(const char *path) {
    uint8_t *rom = malloc(ROM_BYTES + 1u);
    FILE *file = fopen(path, "rb");
    size_t size = file ? fread(rom, 1u, ROM_BYTES + 1u, file) : 0u;
    if (file) {
        fclose(file);
    }
    if (size == ROM_BYTES && memcmp(&rom[ROM_TITLE], "MEGAMAN X3", 10u) == 0) {
        return rom;
    }
    free(rom);
    return NULL;
}

static bool read_options(int count, char **words, Options *options) {
    for (int i = 1; i < count; i++) {
        if (strcmp(words[i], "--verify") == 0) {
            options->verify = true;
        } else if (strcmp(words[i], "--hidden") == 0) {
            options->hidden = true;
        } else if (strcmp(words[i], "--frames") == 0 && i + 1 < count) {
            options->frames = (uint32_t)strtoul(words[++i], NULL, 10);
        } else if (options->rom == NULL && words[i][0] != '-') {
            options->rom = words[i];
        } else {
            return false;
        }
    }
    return options->rom != NULL;
}

static uint32_t run(Play *play, const Options *options) {
    static Speaker speaker;
    LARGE_INTEGER due = {0};
    HWND window = options->hidden ? NULL : open_window();
    bool has_sound = window != NULL && open_speaker(&speaker);
    uint32_t frames = 0u;
    while (is_open && (options->frames == 0u || frames < options->frames)) {
        take_messages();
        if (!play_frame(play, window ? held_buttons(window) : 0u, window != NULL)) {
            break;
        }
        frames++;
        if (window) {
            show(window, play);
            if (has_sound) {
                sound_frame(&speaker, play);
            } else {
                wait_for_frame(&due);
            }
        }
    }
    close_speaker(&speaker);
    return frames;
}

int main(int count, char **words) {
    Options options = {0};
    if (!read_options(count, words, &options)) {
        fprintf(stderr, "usage: mmx3 ROM [--verify] [--hidden] [--frames N]\n");
        return 1;
    }
    uint8_t *rom = read_rom(options.rom);
    if (rom == NULL) {
        fprintf(stderr, "%s is not the Mega Man X3 (USA) ROM\n", options.rom);
        return 1;
    }
    Play *play = play_new(rom, ROM_BYTES, options.verify);
    uint32_t frames = run(play, &options);
    printf("%u frames %s\n", frames, options.verify ? "match" : "played");
    if (play_message(play)[0] != '\0') {
        fprintf(stderr, "%s\n", play_message(play));
        return 1;
    }
    return 0;
}
