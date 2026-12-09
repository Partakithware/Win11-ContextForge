// ContextForge - Windows 11 context menu editor.
// Copyright (c) You. All rights reserved.
#include "Model.h"

#include <d3d11.h>
#include <dwmapi.h>
#include <commdlg.h>
#include <wrl/client.h>

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

#include <cfloat>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <shellapi.h>

using Microsoft::WRL::ComPtr;
using namespace cf;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

// ---------------------------------------------------------------------------------
// helpers
// ---------------------------------------------------------------------------------
static std::string U8(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), s.data(), n, nullptr, nullptr);
    return s;
}
static std::wstring W(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
    return w;
}
static void CopyBuf(char* dst, size_t cap, const std::wstring& w) {
    std::string s = U8(w);
    snprintf(dst, cap, "%s", s.c_str());
}
static ImVec4 Hex(unsigned c, float a = 1.f) {
    return ImVec4(((c >> 16) & 255) / 255.f, ((c >> 8) & 255) / 255.f, (c & 255) / 255.f, a);
}
static std::wstring Browse(HWND owner, const wchar_t* filter) {
    wchar_t buf[MAX_PATH * 2] = {};
    OPENFILENAMEW o{};
    o.lStructSize = sizeof(o); o.hwndOwner = owner; o.lpstrFilter = filter;
    o.lpstrFile = buf; o.nMaxFile = MAX_PATH * 2;
    o.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    return GetOpenFileNameW(&o) ? std::wstring(buf) : std::wstring();
}
static void RestartExplorer() {
    wchar_t cmd[] = L"cmd.exe /c taskkill /f /im explorer.exe & start explorer.exe";
    STARTUPINFOW si{}; si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (CreateProcessW(nullptr, cmd, nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    }
}
static void LogLine(const std::wstring& msg) {
    const wchar_t* base = _wgetenv(L"LOCALAPPDATA");
    if (!base) return;
    std::wstring dir = std::wstring(base) + L"\\ContextForge";
    CreateDirectoryW(dir.c_str(), nullptr);
    FILE* f = nullptr;
    if (_wfopen_s(&f, (dir + L"\\changes.log").c_str(), L"ab") != 0 || !f) return;
    SYSTEMTIME st; GetLocalTime(&st);
    char head[64];
    snprintf(head, sizeof head, "%04d-%02d-%02d %02d:%02d:%02d  ", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    std::string line = std::string(head) + U8(msg) + "\r\n";
    fwrite(line.data(), 1, line.size(), f);
    fclose(f);
}

// libadwaita-dark inspired (same look as before).
static void ApplyStyle() {
    ImGui::StyleColorsDark();
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 12; s.FrameRounding = 8; s.PopupRounding = 10; s.GrabRounding = 8;
    s.ScrollbarRounding = 10; s.ChildRounding = 10; s.TabRounding = 8;
    s.WindowBorderSize = 0; s.FrameBorderSize = 0; s.PopupBorderSize = 0; s.ChildBorderSize = 0;
    s.WindowPadding = ImVec2(14, 12); s.FramePadding = ImVec2(10, 6); s.ItemSpacing = ImVec2(8, 8);
    ImVec4* c = s.Colors;
    const ImVec4 accent = Hex(0x3584e4), accentHi = Hex(0x4a93ea), accentLo = Hex(0x2a6bc1);
    c[ImGuiCol_Text]             = Hex(0xffffff);
    c[ImGuiCol_TextDisabled]     = Hex(0x9a9996);
    c[ImGuiCol_WindowBg]         = Hex(0x242424);
    c[ImGuiCol_ChildBg]          = Hex(0x2b2b2b);
    c[ImGuiCol_PopupBg]          = Hex(0x303030);
    c[ImGuiCol_Border]           = Hex(0x3d3d3d);
    c[ImGuiCol_FrameBg]          = Hex(0x383838);
    c[ImGuiCol_FrameBgHovered]   = Hex(0x424242);
    c[ImGuiCol_FrameBgActive]    = Hex(0x4d4d4d);
    c[ImGuiCol_TitleBg]          = Hex(0x303030);
    c[ImGuiCol_TitleBgActive]    = Hex(0x303030);
    c[ImGuiCol_ScrollbarGrab]    = Hex(0x5e5c64);
    c[ImGuiCol_CheckMark]        = Hex(0xffffff);
    c[ImGuiCol_SliderGrab]       = accent;
    c[ImGuiCol_SliderGrabActive] = accentHi;
    c[ImGuiCol_Button]           = Hex(0x383838);
    c[ImGuiCol_ButtonHovered]    = Hex(0x444444);
    c[ImGuiCol_ButtonActive]     = accentLo;
    c[ImGuiCol_Header]           = Hex(0x3584e4, 0.30f);
    c[ImGuiCol_HeaderHovered]    = Hex(0x3584e4, 0.45f);
    c[ImGuiCol_HeaderActive]     = Hex(0x3584e4, 0.60f);
    c[ImGuiCol_Separator]        = Hex(0x3d3d3d);
    c[ImGuiCol_TableHeaderBg]    = Hex(0x303030);
    c[ImGuiCol_TableRowBgAlt]    = Hex(0xffffff, 0.03f);
    c[ImGuiCol_TextSelectedBg]   = Hex(0x3584e4, 0.45f);
}

// ---------------------------------------------------------------------------------
// minimal D3D11 (only ImGui renders)
// ---------------------------------------------------------------------------------
struct Gfx {
    ComPtr<ID3D11Device> dev; ComPtr<ID3D11DeviceContext> ctx; ComPtr<IDXGISwapChain> sc;
    ComPtr<ID3D11RenderTargetView> rtv;
    bool Init(HWND hwnd) {
        DXGI_SWAP_CHAIN_DESC sd{};
        sd.BufferCount = 2; sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; sd.OutputWindow = hwnd;
        sd.SampleDesc.Count = 1; sd.Windowed = TRUE; sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        const D3D_FEATURE_LEVEL lv[] = { D3D_FEATURE_LEVEL_11_0 };
        D3D_FEATURE_LEVEL got;
        if (FAILED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, lv, 1,
            D3D11_SDK_VERSION, &sd, &sc, &dev, &got, &ctx))) return false;
        CreateTarget();
        return true;
    }
    void CreateTarget() {
        ComPtr<ID3D11Texture2D> bb;
        sc->GetBuffer(0, IID_PPV_ARGS(&bb));
        dev->CreateRenderTargetView(bb.Get(), nullptr, &rtv);
    }
    void Resize(UINT w, UINT h) {
        if (!sc || !w || !h) return;
        ctx->OMSetRenderTargets(0, nullptr, nullptr);
        rtv.Reset();
        sc->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, 0);
        CreateTarget();
    }
};

// ---------------------------------------------------------------------------------
// app
// ---------------------------------------------------------------------------------
struct Preset { const char* name; const char* label; const wchar_t* cmd; bool tgt[5]; };
static const Preset kPresets[] = {
    { "Open Windows Terminal here", "Open Terminal here",     L"wt.exe -d \"%V\"",                                              { false, true, true, true, false } },
    { "Open PowerShell here",       "Open PowerShell here",   L"powershell.exe -NoExit -Command \"Set-Location -LiteralPath '%V'\"", { false, true, true, true, false } },
    { "Copy path to clipboard",     "Copy path",              L"powershell.exe -NoProfile -WindowStyle Hidden -Command \"Set-Clipboard -Value '%1'\"", { true, true, false, false, false } },
    { "Open with Notepad",          "Open with Notepad",      L"notepad.exe \"%1\"",                                            { true, false, false, false, false } },
};
static const wchar_t* kTargetPaths[5] = { L"*", L"Directory", L"Directory\\Background", L"Drive", L"DesktopBackground" };
static const char* kTargetLabels[5] = { "All files", "Folders", "Folder background (empty space)", "Drives", "Desktop background" };

struct App {
    HWND hwnd = nullptr;
    Gfx gfx;
    Model model;
    int page = 0;
    std::string status = "Ready.";
    bool pendingRescan = false;
    bool classicOn = false;

    // items page
    int scopeFilter = -1;
    char search[64] = {}, extBuf[32] = {};
    bool showVerbs = true, showHandlers = true;
    int sel = -1;
    char eName[256] = {}, eIcon[300] = {}, eCmd[1200] = {};
    bool eExt = false, eSepB = false, eSepA = false, eSingle = false;
    int ePos = 0;
    bool askDelete = false;

    // new item page
    char nLabel[128] = "My custom action";
    int nType = 0, nArg = 0, nPos = 0;
    char nTarget[600] = {}, nIcon[300] = {}, nExts[160] = {};
    bool nHide = false, nKeep = false, nElev = false, nExt = false, nSepB = false, nSepA = false, nSingle = false;
    bool nTgt[5] = { true, false, false, false, false };

    void Init() {
        classicOn = model.ClassicEnabled();
        Rescan(-1);
    }
    void SetStatus(const std::wstring& w) { status = U8(w); LogLine(w); }

    // ---- selection ----
    void Select(int i) {
        sel = i;
        if (i < 0 || i >= (int)model.items.size()) { sel = -1; return; }
        const Item& it = model.items[i];
        CopyBuf(eName, sizeof eName, it.display);
        CopyBuf(eIcon, sizeof eIcon, it.icon);
        CopyBuf(eCmd, sizeof eCmd, it.command);
        eExt = it.extended; eSepB = it.sepBefore; eSepA = it.sepAfter; eSingle = it.single; ePos = it.position;
    }
    void Rescan(int keepIdx) {
        int sIdx = -1; Kind sKind = Kind::Verb; std::wstring sBase;
        if (keepIdx >= 0 && keepIdx < (int)model.items.size()) {
            sIdx = model.items[keepIdx].scopeIdx; sKind = model.items[keepIdx].kind;
            sBase = Lower(Base(model.items[keepIdx].keyName));
        }
        model.Scan();
        int found = -1;
        if (sIdx >= 0)
            for (int i = 0; i < (int)model.items.size(); i++) {
                const Item& it = model.items[i];
                if (it.scopeIdx == sIdx && it.kind == sKind && Lower(Base(it.keyName)) == sBase) { found = i; break; }
            }
        Select(found);
    }
    bool Visible(const Item& it) const {
        if (scopeFilter >= 0 && it.scopeIdx != scopeFilter) return false;
        if (it.kind == Kind::Verb && !showVerbs) return false;
        if (it.kind == Kind::Handler && !showHandlers) return false;
        if (search[0]) {
            std::wstring q = Lower(W(search));
            if (Lower(it.display).find(q) == std::wstring::npos && Lower(it.keyName).find(q) == std::wstring::npos &&
                Lower(it.clsid).find(q) == std::wstring::npos) return false;
        }
        return true;
    }

    // ---- UI ----
    void DrawUI() {
        ImGuiViewport* vp = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(vp->Pos);
        ImGui::SetNextWindowSize(vp->Size);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.f);
        ImGui::Begin("##root", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
        ImGui::PopStyleVar();

        // header
        ImGui::TextUnformatted("Context Forge");
        ImGui::SameLine();
        ImGui::TextDisabled("   %s", model.admin ? "Administrator" : "Standard user");
        float bw = model.admin ? 150.f : 340.f;
        ImGui::SameLine(ImGui::GetWindowWidth() - bw - 14);
        if (ImGui::Button("Restart Explorer")) { RestartExplorer(); SetStatus(L"Explorer restarted."); }
        if (!model.admin) {
            ImGui::SameLine();
            if (ImGui::Button("Relaunch as administrator")) {
                wchar_t exe[MAX_PATH];
                GetModuleFileNameW(nullptr, exe, MAX_PATH);
                if ((INT_PTR)ShellExecuteW(hwnd, L"runas", exe, nullptr, nullptr, SW_SHOW) > 32) PostQuitMessage(0);
            }
        }
        ImGui::Separator();

        const float footer = 38.f;
        ImGui::BeginChild("sidebar", ImVec2(190, -footer), false);
        const char* pages[] = { "  Menu style", "  Items", "  New item", "  About" };
        for (int i = 0; i < 4; i++)
            if (ImGui::Selectable(pages[i], page == i, 0, ImVec2(0, 34))) page = i;
        ImGui::EndChild();
        ImGui::SameLine();
        ImGui::BeginChild("content", ImVec2(0, -footer), false);
        if (page == 0) PageStyle();
        else if (page == 1) PageItems();
        else if (page == 2) PageNew();
        else PageAbout();
        ImGui::EndChild();

        ImGui::Separator();
        ImGui::TextDisabled("%s", status.c_str());
        ImGui::End();

        if (pendingRescan) { pendingRescan = false; Rescan(sel); }
    }

    void Card(const char* id, float h, bool border = false) {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Hex(0x2e2e2e));
        ImGui::BeginChild(id, ImVec2(0, h), border);
    }
    void EndCard() { ImGui::EndChild(); ImGui::PopStyleColor(); }

    // ---- page: menu style ----
    void PageStyle() {
        ImGui::SeparatorText("Context menu style");
        Card("classic", 150);
        if (!IsWin11()) ImGui::TextColored(Hex(0xf5c211), "This PC is not running Windows 11; the switch below has no visible effect.");
        if (ImGui::Checkbox("Use the classic (Windows 10 style) right-click menu", &classicOn)) {
            std::wstring e = model.SetClassic(classicOn);
            if (e.empty()) SetStatus(classicOn ? L"Classic menu enabled. Restart Explorer to apply." : L"Windows 11 menu restored. Restart Explorer to apply.");
            else { classicOn = model.ClassicEnabled(); SetStatus(e); }
        }
        ImGui::TextWrapped("Classic mode shows every entry at the top level, including everything you add here. "
            "With the modern Windows 11 menu, entries made from the registry live under \"Show more options\" (Shift+F10).");
        if (ImGui::Button("Restart Explorer to apply")) { RestartExplorer(); SetStatus(L"Explorer restarted."); }
        EndCard();

        ImGui::SeparatorText("Built-in entries (hide / show)");
        ImGui::TextDisabled("Applies per user, no administrator needed. Restart Explorer afterwards.");
        Card("builtins", 60.f + 34.f * ((sizeof(kBuiltins) / sizeof(kBuiltins[0]) + 1) / 2));
        int n = 0;
        for (auto& b : kBuiltins) {
            bool shown = !model.IsBlocked(b.clsid);
            if (n % 2) ImGui::SameLine(340);
            if (ImGui::Checkbox((std::string(U8(b.name)) + "##b" + std::to_string(n)).c_str(), &shown)) {
                std::wstring e = model.SetBlocked(b.clsid, !shown);
                SetStatus(e.empty() ? std::wstring(b.name) + (shown ? L" shown." : L" hidden.") : e);
            }
            n++;
        }
        EndCard();
    }

    // ---- page: items ----
    void PageItems() {
        ImGui::SetNextItemWidth(210);
        std::string cur = scopeFilter < 0 ? "All locations" : U8(model.scopes[scopeFilter].label);
        if (ImGui::BeginCombo("##scope", cur.c_str())) {
            if (ImGui::Selectable("All locations", scopeFilter < 0)) scopeFilter = -1;
            for (int i = 0; i < (int)model.scopes.size(); i++)
                if (ImGui::Selectable((U8(model.scopes[i].label) + "##s" + std::to_string(i)).c_str(), scopeFilter == i)) scopeFilter = i;
            ImGui::EndCombo();
        }
        ImGui::SameLine(); ImGui::SetNextItemWidth(180);
        ImGui::InputTextWithHint("##search", "search...", search, sizeof search);
        ImGui::SameLine(); ImGui::Checkbox("Entries", &showVerbs);
        ImGui::SameLine(); ImGui::Checkbox("Extensions", &showHandlers);
        ImGui::SameLine(); if (ImGui::Button("Rescan")) { pendingRescan = true; SetStatus(L"Rescanned."); }
        ImGui::SetNextItemWidth(110);
        ImGui::InputTextWithHint("##ext", ".ext", extBuf, sizeof extBuf);
        ImGui::SameLine();
        if (ImGui::Button("Add file type")) { model.AddExtension(W(extBuf)); extBuf[0] = 0; pendingRescan = true; }
        ImGui::SameLine(); ImGui::TextDisabled("Scan entries for a specific file type, e.g. .txt");

        const float detailsW = 410.f;
        ImGui::BeginChild("list", ImVec2(-detailsW - 8, 0), false);
        if (ImGui::BeginTable("items", 4, ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("On", ImGuiTableColumnFlags_WidthFixed, 40);
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 3.f);
            ImGui::TableSetupColumn("Where", ImGuiTableColumnFlags_WidthStretch, 1.6f);
            ImGui::TableSetupColumn("Source", ImGuiTableColumnFlags_WidthFixed, 70);
            ImGui::TableHeadersRow();
            for (int i = 0; i < (int)model.items.size(); i++) {
                Item& it = model.items[i];
                if (!Visible(it)) continue;
                ImGui::PushID(i);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                bool en = it.enabled;
                if (ImGui::Checkbox("##en", &en)) {
                    std::wstring e = model.SetEnabled(it, en);
                    SetStatus(e.empty() ? (en ? L"Enabled: " : L"Disabled: ") + it.display + L" (restart Explorer to apply)" : e);
                    pendingRescan = true; sel = i;
                }
                ImGui::TableNextColumn();
                if (!it.enabled) ImGui::PushStyleColor(ImGuiCol_Text, Hex(0x9a9996));
                std::string lbl = U8(it.display) + (it.kind == Kind::Handler ? "  [ext]" : "");
                if (ImGui::Selectable(lbl.c_str(), i == sel)) Select(i);
                if (!it.enabled) ImGui::PopStyleColor();
                ImGui::TableNextColumn(); ImGui::TextUnformatted(U8(model.scopes[it.scopeIdx].label).c_str());
                ImGui::TableNextColumn(); ImGui::TextUnformatted(it.managed ? "Mine" : it.hklm ? "System" : "User");
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        ImGui::EndChild();
        ImGui::SameLine();
        ImGui::BeginChild("details", ImVec2(0, 0), false);
        PageDetails();
        ImGui::EndChild();
    }

    void PageDetails() {
        if (sel < 0 || sel >= (int)model.items.size()) {
            ImGui::TextDisabled("Select an entry to edit, reorder or delete it.");
            return;
        }
        Item& it = model.items[sel];
        std::wstring lock = model.LockReason(it);
        bool canEdit = !(it.hklm && !model.admin);

        ImGui::TextUnformatted(U8(it.display).c_str());
        ImGui::TextDisabled("%s in %s", it.kind == Kind::Verb ? "Menu entry" : "Shell extension", U8(model.scopes[it.scopeIdx].label).c_str());
        if (!lock.empty()) ImGui::TextColored(Hex(0xf5c211), "%s", U8(lock).c_str());
        ImGui::Separator();

        if (it.kind == Kind::Verb && !it.submenu) {
            ImGui::BeginDisabled(!canEdit);
            ImGui::SetNextItemWidth(-FLT_MIN); ImGui::InputTextWithHint("##n", "Name", eName, sizeof eName);
            ImGui::SetNextItemWidth(-FLT_MIN); ImGui::InputTextWithHint("##c", "Command", eCmd, sizeof eCmd);
            ImGui::SetNextItemWidth(-FLT_MIN); ImGui::InputTextWithHint("##i", "Icon (file.exe,0 or .ico)", eIcon, sizeof eIcon);
            ImGui::Checkbox("Only with Shift held", &eExt);
            ImGui::Checkbox("Separator above", &eSepB); ImGui::SameLine(200); ImGui::Checkbox("Separator below", &eSepA);
            ImGui::Checkbox("Hide when several files are selected", &eSingle);
            ImGui::SetNextItemWidth(160);
            ImGui::Combo("Position", &ePos, "Default\0Top\0Bottom\0");
            if (ImGui::Button("Save changes")) {
                Item e = it;
                e.display = W(eName); e.command = W(eCmd); e.icon = W(eIcon);
                e.extended = eExt; e.sepBefore = eSepB; e.sepAfter = eSepA; e.single = eSingle; e.position = ePos;
                std::wstring err = model.SaveVerb(it, e);
                SetStatus(err.empty() ? L"Saved: " + e.display : err);
                pendingRescan = true;
            }
            ImGui::EndDisabled();
        } else if (it.kind == Kind::Verb) {
            ImGui::TextWrapped("This entry is a cascading submenu. You can enable, disable or reorder it here.");
        } else {
            ImGui::TextDisabled("Key: %s", U8(it.keyName).c_str());
            ImGui::TextDisabled("CLSID: %s", it.clsid.empty() ? "(none)" : U8(it.clsid).c_str());
            if (!it.dll.empty()) ImGui::TextDisabled("DLL: %s", U8(it.dll).c_str());
            ImGui::TextWrapped("Disabling an extension hides it for your user only and is fully reversible.");
        }

        ImGui::Separator();
        if (ImGui::Button("Move up")) { std::wstring e = model.Move(sel, -1); SetStatus(e.empty() ? L"Moved up." : e); pendingRescan = true; }
        ImGui::SameLine();
        if (ImGui::Button("Move down")) { std::wstring e = model.Move(sel, +1); SetStatus(e.empty() ? L"Moved down." : e); pendingRescan = true; }
        ImGui::SameLine();
        if (ImGui::Button("Delete...")) askDelete = true;
        ImGui::TextDisabled("Registry: %s\\%s", it.hklm ? "HKLM" : "HKCU", U8(it.Full()).c_str());

        if (askDelete) { ImGui::OpenPopup("Delete entry?"); askDelete = false; }
        if (ImGui::BeginPopupModal("Delete entry?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextWrapped("Permanently delete \"%s\" from the registry?", U8(it.display).c_str());
            if (it.kind == Kind::Handler || it.hklm)
                ImGui::TextColored(Hex(0xf5c211), "This belongs to installed software. Disabling it (checkbox) is safer and reversible.");
            if (ImGui::Button("Delete")) {
                std::wstring err = model.Delete(it);
                SetStatus(err.empty() ? L"Deleted: " + it.display : err);
                sel = -1; pendingRescan = true;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }

        // approximate preview of the menu order for this location
        ImGui::SeparatorText("Preview (order in this location)");
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Hex(0x303030));
        ImGui::BeginChild("preview", ImVec2(0, 0), false);
        for (int pass = 0; pass < 2; pass++) {
            Kind k = pass == 0 ? Kind::Verb : Kind::Handler;
            bool any = false;
            for (int i = 0; i < (int)model.items.size(); i++) {
                const Item& o = model.items[i];
                if (o.scopeIdx != it.scopeIdx || o.kind != k || !o.enabled) continue;
                if (pass == 1 && !any) ImGui::Separator();
                any = true;
                if (i == sel) ImGui::TextColored(Hex(0x78aeed), "%s", U8(o.display).c_str());
                else ImGui::TextUnformatted(U8(o.display).c_str());
            }
        }
        ImGui::EndChild();
        ImGui::PopStyleColor();
    }

    // ---- page: new item ----
    std::wstring CurrentCommand() const {
        return BuildCommand(nType, W(nTarget), nArg, nHide, nKeep, nElev);
    }
    void PageNew() {
        ImGui::SeparatorText("Add a menu entry or script");
        ImGui::SetNextItemWidth(260);
        if (ImGui::BeginCombo("Start from a preset", "Choose...")) {
            for (auto& p : kPresets)
                if (ImGui::Selectable(p.name)) {
                    snprintf(nLabel, sizeof nLabel, "%s", p.label);
                    CopyBuf(nTarget, sizeof nTarget, p.cmd);
                    nType = 0; nArg = 2;
                    for (int i = 0; i < 5; i++) nTgt[i] = p.tgt[i];
                }
            ImGui::EndCombo();
        }
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputTextWithHint("##label", "Menu text", nLabel, sizeof nLabel);
        ImGui::SetNextItemWidth(260);
        ImGui::Combo("Runs", &nType, "Program / command line\0PowerShell script (.ps1)\0Batch script (.bat / .cmd)\0");
        ImGui::SetNextItemWidth(-90);
        ImGui::InputTextWithHint("##target", nType == 0 ? "program or full command line" : "path to script", nTarget, sizeof nTarget);
        ImGui::SameLine();
        if (ImGui::Button("Browse##t")) {
            std::wstring f = nType == 1 ? Browse(hwnd, L"PowerShell scripts\0*.ps1\0All files\0*.*\0")
                           : nType == 2 ? Browse(hwnd, L"Batch scripts\0*.bat;*.cmd\0All files\0*.*\0")
                                        : Browse(hwnd, L"Programs\0*.exe;*.bat;*.cmd;*.com\0All files\0*.*\0");
            if (!f.empty()) CopyBuf(nTarget, sizeof nTarget, nType == 0 ? L"\"" + f + L"\"" : f);
        }
        ImGui::SetNextItemWidth(260);
        ImGui::Combo("Pass to it", &nArg, "Selected item (%1)\0Current folder (%V)\0Nothing\0");
        if (nType == 1) ImGui::Checkbox("Hide the PowerShell window", &nHide);
        if (nType == 2) ImGui::Checkbox("Keep the console open afterwards", &nKeep);
        ImGui::Checkbox("Run as administrator (UAC prompt)", &nElev);
        ImGui::SetNextItemWidth(-90);
        ImGui::InputTextWithHint("##icon", "Icon (optional): file.exe,0 or file.ico", nIcon, sizeof nIcon);
        ImGui::SameLine();
        if (ImGui::Button("Browse##i")) { std::wstring f = Browse(hwnd, L"Icons / programs\0*.ico;*.exe;*.dll\0All files\0*.*\0"); if (!f.empty()) CopyBuf(nIcon, sizeof nIcon, f); }

        ImGui::SeparatorText("Where should it appear?");
        for (int i = 0; i < 5; i++) ImGui::Checkbox(kTargetLabels[i], &nTgt[i]);
        ImGui::SetNextItemWidth(260);
        ImGui::InputTextWithHint("##exts", "file types, e.g. .png;.jpg (optional)", nExts, sizeof nExts);

        ImGui::SeparatorText("Options");
        ImGui::Checkbox("Only with Shift held", &nExt); ImGui::SameLine(240); ImGui::Checkbox("Only for a single selection", &nSingle);
        ImGui::Checkbox("Separator above", &nSepB); ImGui::SameLine(240); ImGui::Checkbox("Separator below", &nSepA);
        ImGui::SetNextItemWidth(160);
        ImGui::Combo("Position", &nPos, "Default\0Top\0Bottom\0");

        std::wstring cmd = CurrentCommand();
        ImGui::SeparatorText("Command that will be registered");
        ImGui::PushStyleColor(ImGuiCol_Text, Hex(0x78aeed));
        ImGui::TextWrapped("%s", cmd.empty() ? "(enter a program or script above)" : U8(cmd).c_str());
        ImGui::PopStyleColor();

        ImGui::Spacing();
        bool ok = !cmd.empty() && nLabel[0];
        ImGui::BeginDisabled(!ok);
        if (ImGui::Button("Create entry", ImVec2(160, 0))) {
            NewSpec s;
            s.label = W(nLabel); s.command = cmd; s.icon = W(nIcon);
            s.extended = nExt; s.sepBefore = nSepB; s.sepAfter = nSepA; s.single = nSingle; s.shield = nElev; s.position = nPos;
            for (int i = 0; i < 5; i++) if (nTgt[i]) s.targets.push_back(kTargetPaths[i]);
            std::wstring ex = W(nExts), tok;
            for (size_t i = 0; i <= ex.size(); i++) {
                if (i == ex.size() || ex[i] == L';' || ex[i] == L',' || ex[i] == L' ') {
                    tok = Trim(tok);
                    if (!tok.empty()) { if (tok[0] != L'.') tok = L"." + tok; s.targets.push_back(L"SystemFileAssociations\\" + tok); }
                    tok.clear();
                } else tok += ex[i];
            }
            if (s.targets.empty()) SetStatus(L"Pick at least one location.");
            else {
                int made = 0;
                std::wstring err = model.CreateItem(s, made);
                SetStatus(err.empty() ? L"Created \"" + s.label + L"\" in " + std::to_wstring(made) + L" location(s). " +
                    (classicOn ? L"Restart Explorer to see it." : L"Find it under \"Show more options\" (or enable the classic menu).") : err);
                if (err.empty()) pendingRescan = true;
            }
        }
        ImGui::EndDisabled();
    }

    void PageAbout() {
        ImGui::SeparatorText("About");
        ImGui::TextWrapped("Context Forge edits the Explorer right-click menu through the registry. Changes to your own entries and the per-user "
            "enable/disable switches never need administrator rights; editing, reordering or deleting system-wide entries does.");
        ImGui::Spacing();
        ImGui::TextWrapped("How ordering works: Explorer lists entries in registry key order, so Move up/down renumbers key names (010_, 020_ ...). "
            "Entries and shell extensions are ordered separately. Core Explorer verbs keep their fixed names.");
        ImGui::Spacing();
        ImGui::TextWrapped("Windows 11's modern top-level menu only accepts packaged COM extensions. Registry entries show in the classic menu / "
            "\"Show more options\". Hiding built-in modern entries works through the Blocked list on the Menu style page.");
        ImGui::Spacing();
        ImGui::TextDisabled("Change log: %%LOCALAPPDATA%%\\ContextForge\\changes.log");
        ImGui::TextDisabled("by Partakith. MIT.");
    }
};

static App* g_app = nullptr;

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (ImGui_ImplWin32_WndProcHandler(h, m, w, l)) return true;
    switch (m) {
    case WM_SIZE:
        if (g_app && g_app->gfx.dev && w != SIZE_MINIMIZED) g_app->gfx.Resize(LOWORD(l), HIWORD(l));
        return 0;
    case WM_SYSCOMMAND:
        if ((w & 0xfff0) == SC_KEYMENU) return 0;
        break;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int) {
    ImGui_ImplWin32_EnableDpiAwareness();
    WNDCLASSEXW wc{ sizeof(wc), CS_CLASSDC, WndProc, 0, 0, hi, nullptr, LoadCursor(nullptr, IDC_ARROW), nullptr, nullptr, L"ContextForgeWnd", nullptr };
    RegisterClassExW(&wc);
    App app; g_app = &app;
    app.hwnd = CreateWindowW(wc.lpszClassName, L"Context Forge", WS_OVERLAPPEDWINDOW, 120, 80, 1280, 800, nullptr, nullptr, hi, nullptr);
    BOOL dark = TRUE;
    DwmSetWindowAttribute(app.hwnd, 20 /*DWMWA_USE_IMMERSIVE_DARK_MODE*/, &dark, sizeof(dark));
    if (!app.gfx.Init(app.hwnd)) { MessageBoxW(nullptr, L"D3D11 init failed", L"Context Forge", MB_OK); return 1; }
    ShowWindow(app.hwnd, SW_SHOWDEFAULT); UpdateWindow(app.hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 18.0f);   // falls back to the default font if missing
    ApplyStyle();
    ImGui_ImplWin32_Init(app.hwnd);
    ImGui_ImplDX11_Init(app.gfx.dev.Get(), app.gfx.ctx.Get());
    app.Init();

    MSG msg{};
    while (msg.message != WM_QUIT) {
        if (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); continue; }
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        app.DrawUI();
        ImGui::Render();
        const float clear[4] = { 0.141f, 0.141f, 0.141f, 1.f };
        app.gfx.ctx->OMSetRenderTargets(1, app.gfx.rtv.GetAddressOf(), nullptr);
        app.gfx.ctx->ClearRenderTargetView(app.gfx.rtv.Get(), clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        app.gfx.sc->Present(1, 0);
    }

    ImGui_ImplDX11_Shutdown(); ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext();
    DestroyWindow(app.hwnd); UnregisterClassW(wc.lpszClassName, hi);
    return 0;
}
