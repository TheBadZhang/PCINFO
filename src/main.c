#define _CRT_SECURE_NO_WARNINGS

// PC Info - a dense hardware information viewer built with CUI + hwinfo.
//
// The UI is plain C11 so it can use CUI's C99 component macros; hardware data
// comes through the small C ABI in pc_info.h (implemented in hw_bridge.cpp over
// the C++ hwinfo collector).
#include <cui/cui.h>
#include <cui/cui_app.h>
#include <cui/cui_render.h>

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "pc_info.h"
#include "win_live.h"

// ---------------------------------------------------------------------------
// Localization
// ---------------------------------------------------------------------------

typedef struct UiText {
    const char *refresh;
    const char *auto_refresh;
    const char *theme;
    const char *language;
    const char *about;
    const char *theme_light;
    const char *theme_dark;
    const char *theme_system;
    const char *about_tip;
    const char *shot_tip;
    const char *shot_saved;
    const char *shot_failed;

    const char *page_title;
    const char *page_subtitle;
    const char *updated;

    const char *kpi_cpu;
    const char *kpi_mem;
    const char *kpi_disk;
    const char *kpi_uptime;
    const char *cores_fmt;
    const char *available_fmt;
    const char *live_title;
    const char *live_note;

    const char *components;
    const char *components_fmt;
    const char *label_os;
    const char *label_board;
    const char *label_cpu;
    const char *label_ram_fmt;
    const char *label_gpu_fmt;
    const char *label_disk_fmt;
    const char *label_nic_fmt;

    const char *build_fmt;
    const char *cache_fmt;
    const char *not_detected;
    const char *igpu;
    const char *dgpu;
    const char *ethernet;

    const char *about_title;
    const char *about_desc;
    const char *about_build;
    const char *about_shortcuts;
    const char *about_close;
    const char *version;
    const char *refreshed;
} UiText;

static const UiText TEXTS[2] = {
    // English
    {
        .refresh = "Refresh",
        .auto_refresh = "Auto refresh",
        .theme = "Theme",
        .language = "Language",
        .about = "About",
        .theme_light = "Light",
        .theme_dark = "Dark",
        .theme_system = "System",
        .about_tip = "About PC Info (F1)",
        .shot_tip = "Save a screenshot",
        .shot_saved = "Screenshot saved",
        .shot_failed = "Could not save the screenshot",
        .page_title = "Hardware overview",
        .page_subtitle = "%s - %s",
        .updated = "Updated",
        .kpi_cpu = "CPU",
        .kpi_mem = "Memory",
        .kpi_disk = "Storage",
        .kpi_uptime = "Uptime",
        .cores_fmt = "%dC/%dT",
        .available_fmt = "%s free",
        .live_title = "Live status",
        .live_note = "Sampled every 0.5 s",
        .components = "Components",
        .components_fmt = "%d rows",
        .label_os = "Operating system",
        .label_board = "Mainboard",
        .label_cpu = "CPU",
        .label_ram_fmt = "RAM %d",
        .label_gpu_fmt = "GPU %d",
        .label_disk_fmt = "Disk %d",
        .label_nic_fmt = "NIC %d",
        .build_fmt = "Build %s",
        .cache_fmt = "Cache %s",
        .not_detected = "Not detected",
        .igpu = "iGPU",
        .dgpu = "dGPU",
        .ethernet = "Ethernet",
        .about_title = "About PC Info",
        .about_desc = "Hardware information viewer built with CUI and hwinfo.",
        .about_build = "Build information",
        .about_shortcuts = "Shortcuts",
        .about_close = "Close",
        .version = "Version",
        .refreshed = "Refreshed",
    },
    // Simplified Chinese
    {
        .refresh = "\xe5\x88\xb7\xe6\x96\xb0",                              // 刷新
        .auto_refresh = "\xe8\x87\xaa\xe5\x8a\xa8\xe5\x88\xb7\xe6\x96\xb0",  // 自动刷新
        .theme = "\xe4\xb8\xbb\xe9\xa2\x98",                                   // 主题
        .language = "\xe8\xaf\xad\xe8\xa8\x80",                                // 语言
        .about = "\xe5\x85\xb3\xe4\xba\x8e",                                   // 关于
        .theme_light = "\xe6\xb5\x85\xe8\x89\xb2",    // 浅色
        .theme_dark = "\xe6\xb7\xb1\xe8\x89\xb2",     // 深色
        .theme_system = "\xe8\xb7\x9f\xe9\x9a\x8f",   // 跟随
        .about_tip = "\xe5\x85\xb3\xe4\xba\x8e PC Info (F1)",                  // 关于 PC Info
        .shot_tip = "\xe4\xbf\x9d\xe5\xad\x98\xe6\x88\xaa\xe5\x9b\xbe",        // 保存截图
        .shot_saved = "\xe6\x88\xaa\xe5\x9b\xbe\xe5\xb7\xb2\xe4\xbf\x9d\xe5\xad\x98",      // 截图已保存
        .shot_failed = "\xe6\x88\xaa\xe5\x9b\xbe\xe4\xbf\x9d\xe5\xad\x98\xe5\xa4\xb1\xe8\xb4\xa5",  // 截图保存失败
        .page_title = "\xe7\xa1\xac\xe4\xbb\xb6\xe6\xa6\x82\xe8\xa7\x88",     // 硬件概览
        .page_subtitle = "%s - %s",
        .updated = "\xe6\x9b\xb4\xe6\x96\xb0\xe4\xba\x8e",                     // 更新于
        .kpi_cpu = "CPU",
        .kpi_mem = "\xe5\x86\x85\xe5\xad\x98",                                 // 内存
        .kpi_disk = "\xe5\xad\x98\xe5\x82\xa8",                                // 存储
        .kpi_uptime = "\xe8\xbf\x90\xe8\xa1\x8c\xe6\x97\xb6\xe9\x97\xb4",     // 运行时间
        .cores_fmt = "%d \xe6\xa0\xb8 / %d \xe7\xba\xbf\xe7\xa8\x8b",          // %d 核 / %d 线程
        .available_fmt = "%s \xe5\x8f\xaf\xe7\x94\xa8",                        // %s 可用
        .live_title = "\xe8\xbf\x90\xe8\xa1\x8c\xe7\x8a\xb6\xe6\x80\x81",      // 运行状态
        .live_note = "\xe6\xaf\x8f 0.5 \xe7\xa7\x92\xe9\x87\x87\xe6\xa0\xb7",  // 每 0.5 秒采样
        .components = "\xe7\xa1\xac\xe4\xbb\xb6\xe7\xbb\x84\xe4\xbb\xb6",      // 硬件组件
        .components_fmt = "%d \xe9\xa1\xb9",                                    // %d 项
        .label_os = "\xe6\x93\x8d\xe4\xbd\x9c\xe7\xb3\xbb\xe7\xbb\x9f",        // 操作系统
        .label_board = "\xe4\xb8\xbb\xe6\x9d\xbf",                              // 主板
        .label_cpu = "\xe5\xa4\x84\xe7\x90\x86\xe5\x99\xa8",                    // 处理器
        .label_ram_fmt = "\xe5\x86\x85\xe5\xad\x98 %d",                         // 内存 %d
        .label_gpu_fmt = "\xe6\x98\xbe\xe5\x8d\xa1 %d",                         // 显卡 %d
        .label_disk_fmt = "\xe7\xa3\x81\xe7\x9b\x98 %d",                        // 磁盘 %d
        .label_nic_fmt = "\xe7\xbd\x91\xe5\x8d\xa1 %d",                         // 网卡 %d
        .build_fmt = "\xe7\x89\x88\xe6\x9c\xac %s",                             // 版本 %s
        .cache_fmt = "\xe7\xbc\x93\xe5\xad\x98 %s",                             // 缓存 %s
        .not_detected = "\xe6\x9c\xaa\xe6\xa3\x80\xe6\xb5\x8b\xe5\x88\xb0",     // 未检测到
        .igpu = "iGPU",
        .dgpu = "dGPU",
        .ethernet = "Ethernet",
        .about_title = "\xe5\x85\xb3\xe4\xba\x8e PC Info",                       // 关于 PC Info
        .about_desc = "\xe5\x9f\xba\xe4\xba\x8e CUI \xe4\xb8\x8e hwinfo \xe6\x9e\x84\xe5\xbb\xba\xe7\x9a\x84\xe7\xa1\xac\xe4\xbb\xb6\xe4\xbf\xa1\xe6\x81\xaf\xe6\x9f\xa5\xe7\x9c\x8b\xe5\x99\xa8\xe3\x80\x82",  // 基于 CUI 与 hwinfo 构建的硬件信息查看器。
        .about_build = "\xe6\x9e\x84\xe5\xbb\xba\xe4\xbf\xa1\xe6\x81\xaf",        // 构建信息
        .about_shortcuts = "\xe5\xbf\xab\xe6\x8d\xb7\xe9\x94\xae",                // 快捷键
        .about_close = "\xe5\x85\xb3\xe9\x97\xad",                                // 关闭
        .version = "\xe7\x89\x88\xe6\x9c\xac",                                    // 版本
        .refreshed = "\xe5\xb7\xb2\xe5\x88\xb7\xe6\x96\xb0",                      // 已刷新
    },
};

static const char *const LANG_LABELS[2] = { "EN", "\xe4\xb8\xad\xe6\x96\x87" };  // EN / 中文

// ---------------------------------------------------------------------------
// App state
// ---------------------------------------------------------------------------

#define HIST_LEN 48

typedef struct AppState {
    cui_app *app;
    PcSnapshot hw;
    PcLiveStats live;
    char updated[16];
    int lang;              // 0 = English, 1 = Chinese
    int theme_choice;      // 0 = light, 1 = dark, 2 = system
    bool auto_refresh;
    bool show_about;
    bool fonts_loaded;
    bool ready;
    int force_software;
    cui_font cjk_font;
    double next_auto;
    float cpu_hist[HIST_LEN];
    float mem_hist[HIST_LEN];
    float disk_hist[HIST_LEN];
    int hist_count;
    int win_width;
    int win_height;
} AppState;

static const UiText *text_of(const AppState *state) { return &TEXTS[state->lang]; }

// ---------------------------------------------------------------------------
// Formatting helpers
// ---------------------------------------------------------------------------

static void fmt_bytes(uint64_t bytes, char *out, size_t cap) {
    const double kib = 1024.0;
    const double mib = kib * 1024.0;
    const double gib = mib * 1024.0;
    const double value = (double)bytes;
    if (value >= gib) {
        const double g = value / gib;
        if (g >= 100.0)
            snprintf(out, cap, "%.0f GB", g);
        else
            snprintf(out, cap, "%.1f GB", g);
    } else if (value >= mib) {
        snprintf(out, cap, "%.0f MB", value / mib);
    } else if (value >= kib) {
        snprintf(out, cap, "%.0f KB", value / kib);
    } else {
        snprintf(out, cap, "%llu B", (unsigned long long)bytes);
    }
}

static void fmt_gib(uint64_t bytes, char *out, size_t cap) {
    const double gib = (double)bytes / (1024.0 * 1024.0 * 1024.0);
    if (fabs(gib - (double)(long long)(gib + 0.5)) < 0.05)
        snprintf(out, cap, "%.0f GB", gib);
    else
        snprintf(out, cap, "%.1f GB", gib);
}

static void fmt_ram_size(uint64_t bytes, char *out, size_t cap) {
    const double gib = (double)bytes / (1024.0 * 1024.0 * 1024.0);
    if (fabs(gib - (double)(long long)(gib + 0.5)) < 0.05)
        snprintf(out, cap, "%.0fGB", gib);
    else
        snprintf(out, cap, "%.1fGB", gib);
}

// 2.10 -> "2.1", 2.00 -> "2"
static void fmt_trimmed(double value, int decimals, char *out, size_t cap) {
    snprintf(out, cap, "%.*f", decimals, value);
    char *dot = strchr(out, '.');
    if (!dot) return;
    char *end = out + strlen(out) - 1;
    while (end > dot && *end == '0') *end-- = '\0';
    if (end == dot) *end = '\0';
}

static void fmt_clock(double ghz, char *out, size_t cap) {
    if (ghz <= 0.0) {
        out[0] = '\0';
        return;
    }
    char number[32];
    fmt_trimmed(ghz, 2, number, sizeof number);
    snprintf(out, cap, "%sGHz", number);
}

static void fmt_line_speed(uint64_t bits_per_second, char *out, size_t cap) {
    if (bits_per_second == 0) {
        out[0] = '\0';
        return;
    }
    const double value = (double)bits_per_second;
    const char *unit = "Kbps";
    double scaled = value / 1e3;
    if (value >= 1e9) {
        scaled = value / 1e9;
        unit = "Gbps";
    } else if (value >= 1e6) {
        scaled = value / 1e6;
        unit = "Mbps";
    }
    char num[24];
    snprintf(num, sizeof num, scaled >= 10.0 ? "%.0f" : "%.1f", scaled);
    size_t len = strlen(num);
    if (len > 2 && num[len - 1] == '0') {
        num[--len] = '\0';
        if (len > 1 && num[len - 1] == '.') num[--len] = '\0';
    }
    snprintf(out, cap, "%s%s", num, unit);
}

static void fmt_uptime(double seconds, char *out, size_t cap) {
    if (seconds < 60.0) {
        snprintf(out, cap, "<1m");
        return;
    }
    const long long minutes = (long long)seconds / 60;
    if (minutes < 60) {
        snprintf(out, cap, "%lldm", minutes);
        return;
    }
    const long long hours = minutes / 60;
    if (hours < 24) {
        snprintf(out, cap, "%lldh %lldm", hours, minutes % 60);
        return;
    }
    snprintf(out, cap, "%lldd %lldh", hours / 24, hours % 24);
}

static void fmt_cache(const PcCpuInfo *cpu, const UiText *text, char *out, size_t cap) {
    char parts[64] = "";
    const uint64_t sizes[3] = { cpu->cache_l1, cpu->cache_l2, cpu->cache_l3 };
    for (int i = 0; i < 3; ++i) {
        if (sizes[i] == 0) continue;
        const uint64_t mb = (sizes[i] + 1048575u) / 1048576u;
        char part[24];
        snprintf(part, sizeof part, "%lluMB", (unsigned long long)mb);
        if (parts[0] != '\0') strncat(parts, "/", sizeof(parts) - strlen(parts) - 1);
        strncat(parts, part, sizeof(parts) - strlen(parts) - 1);
    }
    if (parts[0] == '\0') {
        out[0] = '\0';
        return;
    }
    snprintf(out, cap, text->cache_fmt, parts);
}

static void fmt_now(char *out, size_t cap) {
    const time_t now = time(NULL);
    struct tm local;
    localtime_s(&local, &now);
    strftime(out, cap, "%H:%M:%S", &local);
}

static double clamp01(double value) {
    if (value < 0.0) return 0.0;
    if (value > 1.0) return 1.0;
    return value;
}

// ---------------------------------------------------------------------------
// Small drawing helpers
// ---------------------------------------------------------------------------

static void chip(cui_ctx *ui, const char *text, cui_tone tone) {
    if (!text || text[0] == '\0') return;
    cui_badge(ui, text, .tone = tone, .size = CUI_SIZE_SM);
}

static void muted_text(cui_ctx *ui, const char *text) {
    if (!text || text[0] == '\0') return;
    cui_text(ui, text, .size = 11, .color = CUI_COLOR_TEXT_MUTED);
}

static void footer_hint(cui_ctx *ui, const char *key, const char *label) {
    cui_row(ui, .gap = 5, .align = CUI_ALIGN_CENTER) {
        cui_kbd(ui, key);
        cui_text(ui, label, .size = 11, .color = CUI_COLOR_TEXT_MUTED);
    }
}

// ---------------------------------------------------------------------------
// Hardware collection
// ---------------------------------------------------------------------------

static void push_history(AppState *state);

static void refresh_all(cui_ctx *ui, AppState *state, bool notify) {
    pc_collect(&state->hw);
    pc_collect_live(&state->live, 1);
    push_history(state);
    fmt_now(state->updated, sizeof state->updated);
    if (notify) {
        cui_toast(ui, text_of(state)->refreshed, .description = state->updated,
                  .tone = CUI_TONE_SUCCESS, .duration = 2.0f);
    }
}

static void apply_theme(AppState *state, cui_ctx *ui) {
    if (state->theme_choice == 0) {
        cui_app_follow_system_theme(state->app, false);
        cui_set_theme(ui, CUI_THEME_LIGHT);
    } else if (state->theme_choice == 1) {
        cui_app_follow_system_theme(state->app, false);
        cui_set_theme(ui, CUI_THEME_DARK);
    } else {
        cui_app_follow_system_theme(state->app, true);
    }
}

static void cycle_theme(AppState *state, cui_ctx *ui) {
    state->theme_choice = (state->theme_choice + 1) % 3;
    apply_theme(state, ui);
}

static cui_font load_cjk_font(cui_ctx *ui) {
    static const char *candidates[] = {
        "C:\\Windows\\Fonts\\msyh.ttc",
        "C:\\Windows\\Fonts\\msyh.ttf",
        "C:\\Windows\\Fonts\\msyhbd.ttc",
        "C:\\Windows\\Fonts\\simsun.ttc",
        "C:\\Windows\\Fonts\\simhei.ttf",
        "C:\\Windows\\Fonts\\Deng.ttf",
        "C:\\Windows\\Fonts\\msjh.ttc",
    };
    for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); ++i) {
        cui_font font = cui_font_load_file(ui, candidates[i]);
        if (font >= 0) {
            fprintf(stderr, "pc-info: CJK fallback font: %s\n", candidates[i]);
            return font;
        }
    }
    fprintf(stderr, "pc-info: no CJK fallback font found\n");
    return -1;
}

static void setup_fonts(cui_ctx *ui, AppState *state) {
    if (state->fonts_loaded) return;
    state->fonts_loaded = true;
    state->cjk_font = load_cjk_font(ui);
    if (state->cjk_font < 0) return;
    cui_font_add_fallback(ui, CUI_FONT_BODY, state->cjk_font);
    cui_font_add_fallback(ui, CUI_FONT_MEDIUM, state->cjk_font);
    cui_font_add_fallback(ui, CUI_FONT_DISPLAY, state->cjk_font);
    cui_font_add_fallback(ui, CUI_FONT_MONO, state->cjk_font);
}

static void take_screenshot(cui_ctx *ui, AppState *state) {
    const cui_draw_data *draw = cui_get_draw_data(ui);
    if (!draw || draw->width_px <= 0 || draw->height_px <= 0) return;
    const int width = draw->width_px;
    const int height = draw->height_px;
    unsigned char *pixels = (unsigned char *)malloc((size_t)width * (size_t)height * 4);
    if (!pixels) return;

    if (cui_app_screenshot(state->app, pixels, width, height)) {
        const time_t now = time(NULL);
        struct tm local;
        localtime_s(&local, &now);
        char stamp[32];
        strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &local);
        char name[64];
        snprintf(name, sizeof name, "pc-info-%s.png", stamp);
        if (cui_write_png(name, pixels, width, height, width * 4))
            cui_toast(ui, text_of(state)->shot_saved, .description = name,
                      .tone = CUI_TONE_SUCCESS, .duration = 3.0f);
        else
            cui_toast(ui, text_of(state)->shot_failed, .tone = CUI_TONE_DANGER, .duration = 3.0f);
    }
    free(pixels);
}

// ---------------------------------------------------------------------------
// Header
// ---------------------------------------------------------------------------

static int g_compact = 0;

static void draw_header(cui_ctx *ui, AppState *state) {
    const UiText *text = text_of(state);
    const bool narrow = cui_viewport_size(ui).x < 1000.0f;

    cui_row(ui, .width = CUI_FILL, .pad_x = 18, .pad_y = 10, .gap = 10,
            .align = CUI_ALIGN_CENTER, .bg = CUI_COLOR_SURFACE) {
        cui_box(ui, .width = CUI_PX(30), .height = CUI_PX(30), .radius = 9,
                .bg = CUI_COLOR_ACCENT, .align = CUI_ALIGN_CENTER, .justify = CUI_JUSTIFY_CENTER) {
            cui_icon(ui, CUI_ICON_CPU, 17, CUI_COLOR_ACCENT_FOREGROUND);
        }
        cui_text(ui, "PC Info", .font = CUI_FONT_MEDIUM, .size = 15, .nowrap = true);
        if (!narrow) {
            chip(ui, "CUI 1.5.0", CUI_TONE_ACCENT);
            chip(ui, state->lang ? "xmake \xe5\x8c\x85" : "xmake package", CUI_TONE_NEUTRAL);
        }
        cui_spacer(ui);

        if (cui_button(ui, narrow ? "" : text->refresh, .icon = CUI_ICON_REFRESH_CW,
                       .variant = CUI_BUTTON_OUTLINE, .size = CUI_SIZE_SM,
                       .tooltip = text->refresh)) {
            refresh_all(ui, state, true);
        }

        cui_switch(ui, narrow ? NULL : text->auto_refresh, &state->auto_refresh);

        cui_segmented(ui, "language", LANG_LABELS, 2, &state->lang, .size = CUI_SIZE_SM);

        const char *const theme_labels[3] = { text->theme_light, text->theme_dark, text->theme_system };
        if (cui_segmented(ui, "theme", theme_labels, 3, &state->theme_choice, .size = CUI_SIZE_SM)) {
            if (state->theme_choice < 0 || state->theme_choice > 2) state->theme_choice = 0;
            apply_theme(state, ui);
        }
    }
    cui_separator(ui);
}

// ---------------------------------------------------------------------------
// Body
// ---------------------------------------------------------------------------

static void draw_kpi(cui_ctx *ui, const char *icon, const char *label, const char *value,
                     const char *sub, double ratio, bool bar, cui_tone tone) {
    cui_column(ui, .width = CUI_GROW(1), .min_width = 150.0f,
               .pad_x = 18.0f, .pad_y = g_compact ? 8.0f : 13.0f, .gap = g_compact ? 3.0f : 5.0f) {
        cui_row(ui, .gap = 6, .align = CUI_ALIGN_CENTER) {
            cui_icon(ui, icon, 13, CUI_COLOR_TEXT_MUTED);
            cui_text(ui, label, .size = 12, .color = CUI_COLOR_TEXT_SECONDARY, .nowrap = true);
        }
        cui_text(ui, value, .font = CUI_FONT_MEDIUM, .size = g_compact ? 17.0f : 19.0f, .tabular = true, .nowrap = true);
        if (bar) cui_progress(ui, (float)clamp01(ratio), .tone = tone, .height = 4, .width = CUI_FILL);
        if (sub && sub[0] != '\0')
            cui_text(ui, sub, .size = 11, .color = CUI_COLOR_TEXT_MUTED, .nowrap = true);
    }
}

static const char *os_display_name(const AppState *state, const UiText *text);

static void draw_page_header(cui_ctx *ui, AppState *state) {
    const UiText *text = text_of(state);
    char subtitle[320];
    snprintf(subtitle, sizeof subtitle, text->page_subtitle, os_display_name(state, text),
             state->hw.host_name[0] ? state->hw.host_name : "");

    cui_row(ui, .width = CUI_FILL, .align = CUI_ALIGN_END, .justify = CUI_JUSTIFY_BETWEEN, .gap = 12) {
        cui_column(ui, .gap = 1) {
            cui_text(ui, text->page_title, .font = CUI_FONT_MEDIUM, .size = g_compact ? 19.0f : 21.0f);
            cui_text(ui, subtitle, .size = 12, .color = CUI_COLOR_TEXT_SECONDARY);
        }
        cui_row(ui, .gap = 6, .align = CUI_ALIGN_CENTER) {
            cui_icon(ui, CUI_ICON_HISTORY, 12, CUI_COLOR_TEXT_MUTED);
            char updated[64];
            snprintf(updated, sizeof updated, "%s %s", text->updated, state->updated);
            cui_text(ui, updated, .size = 11, .color = CUI_COLOR_TEXT_MUTED, .nowrap = true);
        }
    }
}

static void draw_kpis(cui_ctx *ui, AppState *state) {
    const UiText *text = text_of(state);

    uint64_t mem_total = state->live.mem_total ? state->live.mem_total : state->hw.mem_total;
    uint64_t mem_available = state->live.mem_total ? state->live.mem_available : state->hw.mem_available;
    if (mem_available > mem_total) mem_available = mem_total;
    const uint64_t mem_used = mem_total - mem_available;

    uint64_t disk_total = state->live.sys_disk_total ? state->live.sys_disk_total : state->hw.sys_disk_total;
    uint64_t disk_free = state->live.sys_disk_total ? state->live.sys_disk_free : state->hw.sys_disk_free;
    if (disk_free > disk_total) disk_free = disk_total;

    char cpu_value[32];
    snprintf(cpu_value, sizeof cpu_value, "%.0f%%", state->live.cpu_percent);

    char clock[32];
    fmt_clock(state->hw.cpu.base_ghz > 0.0 ? state->hw.cpu.base_ghz : state->hw.cpu.max_ghz,
              clock, sizeof clock);
    char cpu_sub[96];
    snprintf(cpu_sub, sizeof cpu_sub, text->cores_fmt, state->hw.cpu.physical_cores,
             state->hw.cpu.logical_cores);
    if (clock[0] != '\0') {
        char combined[96];
        snprintf(combined, sizeof combined, "%s \xc2\xb7 %s", cpu_sub, clock);
        memcpy(cpu_sub, combined, sizeof cpu_sub);
        cpu_sub[sizeof cpu_sub - 1] = '\0';
    }

    char mem_value[48];
    char mem_total_text[48];
    fmt_gib(mem_used, mem_value, sizeof mem_value);
    fmt_gib(mem_total, mem_total_text, sizeof mem_total_text);
    char mem_sub[96];
    snprintf(mem_sub, sizeof mem_sub, "/ %s", mem_total_text);

    char disk_value[48];
    char disk_total_text[48];
    fmt_bytes(disk_total, disk_value, sizeof disk_value);
    fmt_bytes(disk_free, disk_total_text, sizeof disk_total_text);
    char disk_sub[96];
    snprintf(disk_sub, sizeof disk_sub, text->available_fmt, disk_total_text);

    char uptime[64];
    fmt_uptime(state->live.uptime_seconds, uptime, sizeof uptime);

    const double mem_ratio = mem_total ? (double)mem_used / (double)mem_total : 0.0;
    const double disk_ratio = disk_total ? (double)(disk_total - disk_free) / (double)disk_total : 0.0;

    cui_box(ui, .width = CUI_FILL, .dir = CUI_ROW, .align = CUI_ALIGN_STRETCH,
            .bg = CUI_COLOR_SURFACE, .border = 1, .border_color = CUI_COLOR_BORDER,
            .radius = 11, .pad = 0, .gap = 0) {
        draw_kpi(ui, CUI_ICON_CPU, text->kpi_cpu, cpu_value, cpu_sub,
                 state->live.cpu_percent / 100.0, true, CUI_TONE_ACCENT);
        cui_separator(ui);
        draw_kpi(ui, CUI_ICON_LAYERS, text->kpi_mem, mem_value, mem_sub, mem_ratio, true, CUI_TONE_TEAL);
        cui_separator(ui);
        draw_kpi(ui, CUI_ICON_DATABASE, text->kpi_disk, disk_value, disk_sub, disk_ratio, true, CUI_TONE_VIOLET);
        cui_separator(ui);
        draw_kpi(ui, CUI_ICON_CLOCK, text->kpi_uptime, uptime,
                 state->hw.host_name[0] ? state->hw.host_name : NULL, 0.0, false, CUI_TONE_NEUTRAL);
    }
}

// ---- spec rows -------------------------------------------------------------

typedef void (*ValueDrawer)(cui_ctx *ui, AppState *state, int index);

static void draw_spec_label(cui_ctx *ui, const char *icon, const char *label) {
    cui_row(ui, .width = CUI_PX(138), .gap = 8, .align = CUI_ALIGN_CENTER) {
        cui_icon(ui, icon, 13, CUI_COLOR_TEXT_MUTED);
        cui_text(ui, label, .size = 12, .color = CUI_COLOR_TEXT_SECONDARY, .nowrap = true);
    }
}

static void draw_spec_row(cui_ctx *ui, AppState *state, const char *icon, const char *label,
                          ValueDrawer drawer, int index, bool last) {
    cui_row(ui, .width = CUI_FILL, .pad_x = 16, .pad_y = g_compact ? 6.0f : 9.0f, .gap = 12, .align = CUI_ALIGN_CENTER) {
        draw_spec_label(ui, icon, label);
        cui_row(ui, .width = CUI_FILL, .gap = 8, .align = CUI_ALIGN_CENTER, .wrap = true) {
            drawer(ui, state, index);
        }
    }
    if (!last) cui_separator(ui);
}

static const char *os_display_name(const AppState *state, const UiText *text) {
    if (state->lang == 0 && state->hw.os.name_english[0]) return state->hw.os.name_english;
    return state->hw.os.name[0] ? state->hw.os.name : text->not_detected;
}

static void draw_os_values(cui_ctx *ui, AppState *state, int index) {
    (void)index;
    const UiText *text = text_of(state);
    cui_text(ui, os_display_name(state, text), .size = 13, .font = CUI_FONT_MEDIUM, .nowrap = true);
    if (state->hw.os.version[0]) {
        char build[64];
        snprintf(build, sizeof build, text->build_fmt, state->hw.os.version);
        chip(ui, build, CUI_TONE_NEUTRAL);
    }
    if (state->hw.os.is64) chip(ui, "x64", CUI_TONE_INFO);
}

static void draw_board_values(cui_ctx *ui, AppState *state, int index) {
    (void)index;
    const UiText *text = text_of(state);
    char combined[400];
    if (state->hw.board.vendor[0] || state->hw.board.name[0])
        snprintf(combined, sizeof combined, "%s %s", state->hw.board.vendor, state->hw.board.name);
    else
        snprintf(combined, sizeof combined, "%s", text->not_detected);
    cui_text(ui, combined, .size = 13, .font = CUI_FONT_MEDIUM, .nowrap = true);
}

static void draw_cpu_values(cui_ctx *ui, AppState *state, int index) {
    (void)index;
    const UiText *text = text_of(state);
    const PcCpuInfo *cpu = &state->hw.cpu;
    cui_text(ui, cpu->model[0] ? cpu->model : text->not_detected,
             .size = 13, .font = CUI_FONT_MEDIUM, .nowrap = true);

    char clock[32];
    fmt_clock(cpu->base_ghz > 0.0 ? cpu->base_ghz : cpu->max_ghz, clock, sizeof clock);
    chip(ui, clock, CUI_TONE_NEUTRAL);

    char cores[64];
    snprintf(cores, sizeof cores, text->cores_fmt, cpu->physical_cores, cpu->logical_cores);
    chip(ui, cores, CUI_TONE_NEUTRAL);

    char cache[96];
    fmt_cache(cpu, text, cache, sizeof cache);
    chip(ui, cache, CUI_TONE_NEUTRAL);
}

static void draw_ram_values(cui_ctx *ui, AppState *state, int index) {
    const PcRamModule *ram = &state->hw.ram[index];
    const UiText *text = text_of(state);
    chip(ui, ram->type[0] ? ram->type : NULL,
         strstr(ram->type, "DDR4") || strstr(ram->type, "DDR5") ? CUI_TONE_SUCCESS : CUI_TONE_INFO);

    char size[32];
    char speed[32];
    fmt_ram_size(ram->size_bytes, size, sizeof size);
    if (ram->speed_mhz > 0)
        snprintf(speed, sizeof speed, "%uMHz", ram->speed_mhz);
    else
        speed[0] = '\0';

    char value[256];
    if (ram->vendor[0] && speed[0])
        snprintf(value, sizeof value, "%s %s %s", ram->vendor, size, speed);
    else if (speed[0])
        snprintf(value, sizeof value, "%s %s", size, speed);
    else
        snprintf(value, sizeof value, "%s", size);
    cui_text(ui, value[0] ? value : text->not_detected, .size = 13, .nowrap = true);
}

static void draw_gpu_values(cui_ctx *ui, AppState *state, int index) {
    const PcGpuInfo *gpu = &state->hw.gpus[index];
    const UiText *text = text_of(state);
    chip(ui, gpu->integrated ? text->igpu : text->dgpu,
         gpu->integrated ? CUI_TONE_TEAL : CUI_TONE_INFO);
    cui_text(ui, gpu->name[0] ? gpu->name : text->not_detected,
             .size = 13, .font = CUI_FONT_MEDIUM, .nowrap = true);
    if (gpu->memory_bytes > 0) {
        char memory[48];
        fmt_bytes(gpu->memory_bytes, memory, sizeof memory);
        chip(ui, memory, CUI_TONE_NEUTRAL);
    }
}

static void draw_disk_values(cui_ctx *ui, AppState *state, int index) {
    const PcDiskInfo *disk = &state->hw.disks[index];
    const UiText *text = text_of(state);
    chip(ui, disk->bus, CUI_TONE_INFO);
    chip(ui, disk->media, CUI_TONE_SUCCESS);
    cui_text(ui, disk->model[0] ? disk->model : text->not_detected,
             .size = 13, .font = CUI_FONT_MEDIUM, .nowrap = true);
    if (disk->size_bytes > 0) {
        char size[48];
        fmt_bytes(disk->size_bytes, size, sizeof size);
        chip(ui, size, CUI_TONE_NEUTRAL);
    }
}

static void draw_nic_values(cui_ctx *ui, AppState *state, int index) {
    const PcNicInfo *nic = &state->hw.nics[index];
    const UiText *text = text_of(state);
    chip(ui, text->ethernet, CUI_TONE_INFO);
    cui_text(ui, nic->description[0] ? nic->description : text->not_detected,
             .size = 13, .font = CUI_FONT_MEDIUM, .nowrap = true);
    char speed[32];
    fmt_line_speed(nic->speed_bps, speed, sizeof speed);
    chip(ui, speed, CUI_TONE_NEUTRAL);
    if (nic->ip4[0])
        cui_text(ui, nic->ip4, .font = CUI_FONT_MONO, .size = 11,
                 .color = CUI_COLOR_TEXT_SECONDARY, .nowrap = true);
}

static void draw_specs(cui_ctx *ui, AppState *state) {
    const UiText *text = text_of(state);

    int rows = 3;
    rows += state->hw.ram_count + state->hw.gpu_count + state->hw.disk_count + state->hw.nic_count;
    char header_count[32];
    snprintf(header_count, sizeof header_count, text->components_fmt, rows);

    cui_box(ui, .width = CUI_FILL, .bg = CUI_COLOR_SURFACE, .border = 1,
            .border_color = CUI_COLOR_BORDER, .radius = 11, .pad = 0, .gap = 0) {
        cui_row(ui, .width = CUI_FILL, .pad_x = 16, .pad_y = g_compact ? 8.0f : 11.0f, .gap = 8, .align = CUI_ALIGN_CENTER) {
            cui_text(ui, text->components, .font = CUI_FONT_MEDIUM, .size = 13);
            cui_spacer(ui);
            cui_text(ui, header_count, .size = 11, .color = CUI_COLOR_TEXT_MUTED);
        }
        cui_separator(ui);

        int row = 0;
        draw_spec_row(ui, state, CUI_ICON_MONITOR, text->label_os, draw_os_values, 0, ++row == rows);
        draw_spec_row(ui, state, CUI_ICON_GRID_3X3, text->label_board, draw_board_values, 0, ++row == rows);
        draw_spec_row(ui, state, CUI_ICON_CPU, text->label_cpu, draw_cpu_values, 0, ++row == rows);

        char label[48];
        for (int i = 0; i < state->hw.ram_count; ++i) {
            snprintf(label, sizeof label, text->label_ram_fmt, i + 1);
            draw_spec_row(ui, state, CUI_ICON_LAYERS, label, draw_ram_values, i, ++row == rows);
        }
        for (int i = 0; i < state->hw.gpu_count; ++i) {
            snprintf(label, sizeof label, text->label_gpu_fmt, i + 1);
            draw_spec_row(ui, state, CUI_ICON_ACTIVITY, label, draw_gpu_values, i, ++row == rows);
        }
        for (int i = 0; i < state->hw.disk_count; ++i) {
            snprintf(label, sizeof label, text->label_disk_fmt, i + 1);
            draw_spec_row(ui, state, CUI_ICON_DATABASE, label, draw_disk_values, i, ++row == rows);
        }
        for (int i = 0; i < state->hw.nic_count; ++i) {
            snprintf(label, sizeof label, text->label_nic_fmt, i + 1);
            draw_spec_row(ui, state, CUI_ICON_WIFI, label, draw_nic_values, i, ++row == rows);
        }
    }
}

// ---- live status -----------------------------------------------------------

static void draw_live_metric(cui_ctx *ui, const char *label, const char *value,
                             const char *sub, const float *hist, int count, cui_color color) {
    cui_column(ui, .width = CUI_GROW(1), .gap = 6) {
        cui_text(ui, label, .size = 12, .color = CUI_COLOR_TEXT_SECONDARY, .nowrap = true);
        cui_text(ui, value, .font = CUI_FONT_MEDIUM, .size = 18, .tabular = true, .nowrap = true);
        if (count > 1) {
            cui_sparkline(ui, hist, count, CUI_FILL, 30, color);
        } else {
            cui_box(ui, .width = CUI_FILL, .height = CUI_PX(30));
        }
        cui_text(ui, sub, .size = 11, .color = CUI_COLOR_TEXT_MUTED, .nowrap = true);
    }
}

static void draw_live(cui_ctx *ui, AppState *state) {
    const UiText *text = text_of(state);
    const PcLiveStats *live = &state->live;

    const uint64_t mem_total = live->mem_total ? live->mem_total : state->hw.mem_total;
    const uint64_t mem_available = live->mem_total ? live->mem_available : state->hw.mem_available;
    const uint64_t mem_used = mem_total > mem_available ? mem_total - mem_available : 0;
    const uint64_t disk_total = live->sys_disk_total ? live->sys_disk_total : state->hw.sys_disk_total;
    const uint64_t disk_free = live->sys_disk_total ? live->sys_disk_free : state->hw.sys_disk_free;

    char cpu_value[16];
    snprintf(cpu_value, sizeof cpu_value, "%.0f%%", live->cpu_percent);

    char mem_value[48];
    char mem_total_text[48];
    fmt_gib(mem_used, mem_value, sizeof mem_value);
    fmt_gib(mem_total, mem_total_text, sizeof mem_total_text);

    char disk_value[16];
    snprintf(disk_value, sizeof disk_value, "%.0f%%",
             disk_total ? 100.0 * (double)(disk_total - disk_free) / (double)disk_total : 0.0);

    char cpu_sub[96];
    snprintf(cpu_sub, sizeof cpu_sub, text->cores_fmt, state->hw.cpu.physical_cores,
             state->hw.cpu.logical_cores);
    char mem_sub[64];
    snprintf(mem_sub, sizeof mem_sub, "/ %s", mem_total_text);
    char disk_sub[96];
    char disk_free_text[48];
    fmt_bytes(disk_free, disk_free_text, sizeof disk_free_text);
    snprintf(disk_sub, sizeof disk_sub, text->available_fmt, disk_free_text);

    cui_box(ui, .width = CUI_FILL, .bg = CUI_COLOR_SURFACE, .border = 1,
            .border_color = CUI_COLOR_BORDER, .radius = 11, .pad = 0, .gap = 0) {
        cui_row(ui, .width = CUI_FILL, .pad_x = 16, .pad_y = 8, .gap = 8, .align = CUI_ALIGN_CENTER) {
            cui_text(ui, text->live_title, .font = CUI_FONT_MEDIUM, .size = 13);
            cui_spacer(ui);
            cui_text(ui, text->live_note, .size = 11, .color = CUI_COLOR_TEXT_MUTED);
        }
        cui_separator(ui);
        cui_row(ui, .width = CUI_FILL, .pad_x = 16, .pad_y = g_compact ? 10.0f : 12.0f, .gap = 20,
                .align = CUI_ALIGN_STRETCH) {
            draw_live_metric(ui, text->kpi_cpu, cpu_value, cpu_sub,
                             state->cpu_hist, state->hist_count, CUI_COLOR_ACCENT);
            cui_separator(ui);
            draw_live_metric(ui, text->kpi_mem, mem_value, mem_sub,
                             state->mem_hist, state->hist_count, CUI_COLOR_SUCCESS);
            cui_separator(ui);
            draw_live_metric(ui, text->kpi_disk, disk_value, disk_sub,
                             state->disk_hist, state->hist_count, CUI_COLOR_INFO);
        }
    }
}

static void draw_body(cui_ctx *ui, AppState *state) {
    const bool narrow = cui_viewport_size(ui).x < 1000.0f;

    cui_scroll(ui, .id = "body", .width = CUI_FILL, .height = CUI_FILL, .fade_edges = true) {
        cui_row(ui, .width = CUI_FILL, .justify = CUI_JUSTIFY_CENTER) {
            cui_column(ui, .width = CUI_FILL, .max_width = 1080.0f,
                       .pad_x = narrow ? 14.0f : 24.0f, .pad_y = g_compact ? 12.0f : 20.0f,
                       .gap = g_compact ? 10.0f : 16.0f) {
                draw_page_header(ui, state);
                draw_kpis(ui, state);
                draw_specs(ui, state);
                draw_live(ui, state);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Footer
// ---------------------------------------------------------------------------

static void draw_footer(cui_ctx *ui, AppState *state) {
    const UiText *text = text_of(state);

    cui_separator(ui);
    cui_row(ui, .width = CUI_FILL, .pad_x = 16, .pad_y = 6, .gap = 14,
            .align = CUI_ALIGN_CENTER, .bg = CUI_COLOR_SURFACE) {
        footer_hint(ui, "R", text->refresh);
        footer_hint(ui, "T", text->theme);
        footer_hint(ui, "L", text->language);
        footer_hint(ui, "F1", text->about);
        cui_spacer(ui);
        muted_text(ui, "CUI 1.5.0");
        muted_text(ui, "\xc2\xb7");
        muted_text(ui, "hwinfo");
        muted_text(ui, "\xc2\xb7");
        muted_text(ui, "xmake");
        if (cui_icon_button(ui, CUI_ICON_IMAGE, .tooltip = text->shot_tip,
                            .size = CUI_SIZE_SM, .variant = CUI_BUTTON_GHOST)) {
            take_screenshot(ui, state);
        }
        if (cui_icon_button(ui, CUI_ICON_CIRCLE_HELP, .tooltip = text->about_tip,
                            .size = CUI_SIZE_SM, .variant = CUI_BUTTON_GHOST)) {
            state->show_about = true;
        }
    }
}

// ---------------------------------------------------------------------------
// About dialog
// ---------------------------------------------------------------------------

static void about_value_row(cui_ctx *ui, const char *label, const char *value, cui_tone tone) {
    cui_row(ui, .width = CUI_FILL, .gap = 8, .align = CUI_ALIGN_CENTER) {
        cui_text(ui, label, .size = 12, .color = CUI_COLOR_TEXT_SECONDARY);
        cui_spacer(ui);
        chip(ui, value, tone);
    }
}

static void about_shortcut_row(cui_ctx *ui, const char *key, const char *label) {
    cui_row(ui, .width = CUI_FILL, .gap = 8, .align = CUI_ALIGN_CENTER) {
        cui_text(ui, label, .size = 12, .color = CUI_COLOR_TEXT_SECONDARY);
        cui_spacer(ui);
        cui_kbd(ui, key);
    }
}

static void draw_about(cui_ctx *ui, AppState *state) {
    const UiText *text = text_of(state);
    if (!state->show_about) return;

    cui_dialog(ui, text->about_title, &state->show_about, .width = 460) {
        cui_column(ui, .gap = 12) {
            cui_row(ui, .gap = 12, .align = CUI_ALIGN_CENTER) {
                cui_box(ui, .width = CUI_PX(36), .height = CUI_PX(36), .radius = 11,
                        .bg = CUI_COLOR_ACCENT, .align = CUI_ALIGN_CENTER, .justify = CUI_JUSTIFY_CENTER) {
                    cui_icon(ui, CUI_ICON_CPU, 20, CUI_COLOR_ACCENT_FOREGROUND);
                }
                cui_column(ui, .gap = 2) {
                    cui_text(ui, "PC Info", .font = CUI_FONT_MEDIUM, .size = 16);
                    cui_text(ui, text->about_desc, .size = 12, .color = CUI_COLOR_TEXT_SECONDARY);
                }
            }
            cui_separator(ui);
            about_value_row(ui, "CUI", "1.5.0", CUI_TONE_ACCENT);
            about_value_row(ui, "hwinfo", "2025.05.09", CUI_TONE_ACCENT);
            about_value_row(ui, text->about_build, __DATE__, CUI_TONE_NEUTRAL);
            about_value_row(ui, "Renderer", cui_app_backend(state->app),
                            cui_app_is_software(state->app) ? CUI_TONE_WARNING : CUI_TONE_SUCCESS);
            cui_separator(ui);
            cui_text(ui, text->about_shortcuts, .font = CUI_FONT_MEDIUM, .size = 12);
            about_shortcut_row(ui, "R", text->refresh);
            about_shortcut_row(ui, "T", text->theme);
            about_shortcut_row(ui, "L", text->language);
            about_shortcut_row(ui, "F1", text->about);
        }
        cui_dialog_footer(ui) {
            if (cui_button(ui, text->shot_tip, .icon = CUI_ICON_IMAGE, .variant = CUI_BUTTON_OUTLINE,
                           .size = CUI_SIZE_SM)) {
                take_screenshot(ui, state);
            }
            if (cui_button(ui, text->about_close, .variant = CUI_BUTTON_PRIMARY, .size = CUI_SIZE_SM)) {
                state->show_about = false;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Frame
// ---------------------------------------------------------------------------

static void handle_shortcuts(cui_ctx *ui, AppState *state) {
    if (cui_key_pressed(ui, CUI_KEY_R)) refresh_all(ui, state, true);
    if (cui_key_pressed(ui, CUI_KEY_T)) cycle_theme(state, ui);
    if (cui_key_pressed(ui, CUI_KEY_L)) state->lang = 1 - state->lang;
    if (cui_key_pressed(ui, CUI_KEY_F1)) state->show_about = !state->show_about;
}

static void push_history(AppState *state) {
    if (state->hist_count >= HIST_LEN) {
        memmove(state->cpu_hist, state->cpu_hist + 1, sizeof state->cpu_hist - sizeof state->cpu_hist[0]);
        memmove(state->mem_hist, state->mem_hist + 1, sizeof state->mem_hist - sizeof state->mem_hist[0]);
        memmove(state->disk_hist, state->disk_hist + 1, sizeof state->disk_hist - sizeof state->disk_hist[0]);
        state->hist_count = HIST_LEN - 1;
    }
    const double mem_ratio = state->live.mem_total
        ? 1.0 - (double)state->live.mem_available / (double)state->live.mem_total : 0.0;
    const double disk_ratio = state->live.sys_disk_total
        ? 1.0 - (double)state->live.sys_disk_free / (double)state->live.sys_disk_total : 0.0;
    state->cpu_hist[state->hist_count] = (float)clamp01(state->live.cpu_percent / 100.0);
    state->mem_hist[state->hist_count] = (float)clamp01(mem_ratio);
    state->disk_hist[state->hist_count] = (float)clamp01(disk_ratio);
    state->hist_count++;
}

static void update_live(AppState *state) {
    pc_collect_live(&state->live, 0);
    push_history(state);
    fmt_now(state->updated, sizeof state->updated);
}

static void frame(cui_ctx *ui, void *user) {
    AppState *state = (AppState *)user;
    const double now = cui_time(ui);
    g_compact = cui_viewport_size(ui).y < 900.0f;

    /* cui_app_run() owns the window, so the callback has to recover the app
     * pointer from the HWND (the screenshot API needs a real one). */
    if (!state->app) state->app = win_live_running_app();
    win_live_attach();

    setup_fonts(ui, state);

    if (!state->ready) {
        state->ready = true;
        fmt_now(state->updated, sizeof state->updated);
        state->next_auto = now + 0.2;
        fprintf(stderr, "pc-info: renderer=%s%s\n", cui_app_backend(state->app),
                cui_app_is_software(state->app) ? " (software)" : "");
    }

    if (state->auto_refresh && now >= state->next_auto) {
        update_live(state);
        state->next_auto = now + (state->hist_count < 12 ? 0.05 : 0.5);
        if (getenv("PCINFO_DEBUG_TICK"))
            fprintf(stderr, "pc-info: tick t=%.2f cpu=%.0f%%\n", now, state->live.cpu_percent);
    }

    handle_shortcuts(ui, state);

    cui_column(ui, .width = CUI_FILL, .height = CUI_FILL, .bg = CUI_COLOR_BACKGROUND, .gap = 0) {
        draw_header(ui, state);
        draw_body(ui, state);
        draw_footer(ui, state);
    }

    draw_about(ui, state);

    /* Event driven: sleep until the next sample is due instead of waking only
     * on input. This is what makes the data refresh without mouse movement. */
    if (state->auto_refresh && !win_live_window_minimized()) {
        double left = state->next_auto - now;
        if (left < 0.0) left = 0.0;
        cui_request_wakeup(ui, (float)left);
    }
}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------

static void set_env_pair(const char *name, const char *value) {
    char pair[700];
    snprintf(pair, sizeof pair, "%s=%s", name, value);
    _putenv(pair);
}

static void parse_args(AppState *state, int argc, char **argv) {
    for (int i = 1; i < argc; ++i) {
        const char *arg = argv[i];
        if (strcmp(arg, "--lang") == 0 && i + 1 < argc) {
            state->lang = strcmp(argv[++i], "en") == 0 ? 0 : 1;
        } else if (strcmp(arg, "--theme") == 0 && i + 1 < argc) {
            const char *value = argv[++i];
            if (strcmp(value, "light") == 0) state->theme_choice = 0;
            else if (strcmp(value, "dark") == 0) state->theme_choice = 1;
            else state->theme_choice = 2;
        } else if (strcmp(arg, "--soft") == 0) {
            state->force_software = 1;
        } else if (strcmp(arg, "--width") == 0 && i + 1 < argc) {
            state->win_width = atoi(argv[++i]);
        } else if (strcmp(arg, "--height") == 0 && i + 1 < argc) {
            state->win_height = atoi(argv[++i]);
        } else if (strcmp(arg, "--about") == 0) {
            state->show_about = true;
        } else if (strcmp(arg, "--shot") == 0 && i + 1 < argc) {
            /* forwarded to CUI's offscreen screenshot mode */
            set_env_pair("CUI_SCREENSHOT", argv[++i]);
        } else if (strcmp(arg, "--frames") == 0 && i + 1 < argc) {
            set_env_pair("CUI_SCREENSHOT_FRAMES", argv[++i]);
        }
    }
}

static AppState g_state;

int main(int argc, char **argv) {
    AppState *state = &g_state;
    memset(state, 0, sizeof *state);
    state->lang = 1;          // Chinese by default
    state->theme_choice = 2;  // follow the system theme
    state->auto_refresh = true;
    state->show_about = false;
    state->win_width = 1120;
    state->win_height = 780;
    parse_args(state, argc, argv);

    pc_collect(&state->hw);
    pc_collect_live(&state->live, 1);
    push_history(state);

    cui_app_desc desc = {
        .title = "PC Info",
        .width = state->win_width,
        .height = state->win_height,
        .min_width = 900,
        .min_height = 560,
        .renderer = state->force_software ? CUI_RENDERER_SOFTWARE : CUI_RENDERER_AUTO,
        .theme = state->theme_choice == 1 ? CUI_THEME_DARK : CUI_THEME_LIGHT,
        .accent = CUI_ACCENT_BLUE,
        .follow_system_theme = state->theme_choice == 2,
    };

    /* cui_app_run() sets the frame callback CUI needs for live window
     * moving/resizing and owns the window for the whole session. */
    if (cui_app_run(&desc, frame, state) != 0) {
        fprintf(stderr, "pc-info: could not create the CUI app\n");
        return 1;
    }
    return 0;
}
