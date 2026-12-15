-- PC Info: a native Windows hardware inspector built with CUI + hwinfo.
--
--   xmake f -m release
--   xmake build pcinfo
--   xmake run pcinfo
--
-- Screenshot mode (used for visual checks, also handy for docs):
--   xmake run pcinfo --shot out.png --lang zh --theme light
-- It is forwarded to CUI_SCREENSHOT / CUI_SCREENSHOT_FRAMES inside main().

add_rules("mode.debug", "mode.release")
set_languages("c11", "c++17")

add_requires("cui v1.5.0", "hwinfo 2025.05.09")

target("pcinfo")
    set_kind("binary")
    add_packages("cui", "hwinfo")
    add_includedirs("src")
    -- UI in C so CUI's C99 component macros are available; collectors in C++.
    add_files("src/main.c", "src/win_live.c", "src/hw_bridge.cpp", "src/hw_info.cpp")
    add_cflags("/utf-8")
    add_cxflags("/utf-8", "/W3")
    add_syslinks("user32", "gdi32", "opengl32", "imm32", "dwmapi", "shell32",
                 "comdlg32", "ole32", "oleaut32", "wbemuuid", "advapi32",
                 "iphlpapi", "dxgi")

    if is_plat("windows") then
        -- windowed app; it still enters through int main()
        add_rules("platform.windows.subsystem")
        set_values("windows.subsystem", "windows")
        add_ldflags("/ENTRY:mainCRTStartup", { force = true })
        add_ldflags("/OPT:REF", "/OPT:ICF", { force = true })
    end

-- Kept from the first exploratory step: prints everything hwinfo reports.
target("probe")
    set_kind("binary")
    add_packages("cui", "hwinfo")
    add_files("src/probe.cpp")
    add_cxflags("/utf-8")
