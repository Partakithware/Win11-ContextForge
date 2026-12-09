// ContextForge - context menu model (scan / edit / reorder / create).
// Copyright (c) You. All rights reserved.
#pragma once
#include "Registry.h"
#include <shlobj.h>
#include <algorithm>
#include <cstdio>
#include <cwctype>
#include <map>

namespace cf {
using std::wstring;

inline const wchar_t* kClassicKey = L"Software\\Classes\\CLSID\\{86ca1aa0-34aa-4e8b-a509-50c905bae2a2}";
inline const wchar_t* kBlocked    = L"Software\\Microsoft\\Windows\\CurrentVersion\\Shell Extensions\\Blocked";

enum class Kind { Verb = 0, Handler = 1 };

struct Scope { wstring label, path; };

struct Item {
    Kind kind = Kind::Verb;
    bool hklm = false;                 // lives in HKLM (else HKCU)
    int scopeIdx = 0;
    wstring keyName, parent;           // parent is relative to Software\Classes
    wstring display, command, icon, clsid, dll;
    bool hasMui = false, submenu = false, managed = false;
    bool enabled = true;
    bool extended = false, sepBefore = false, sepAfter = false, single = false;
    int position = 0;                  // 0 default, 1 top, 2 bottom

    wstring Path() const { return parent + L"\\" + keyName; }
    wstring Full() const { return L"Software\\Classes\\" + Path(); }
    HKEY Root() const { return hklm ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER; }
};

// ---- small utilities ---------------------------------------------------------
inline wstring Lower(wstring s) { for (auto& c : s) c = (wchar_t)towlower(c); return s; }
inline wstring Trim(const wstring& s) {
    size_t a = s.find_first_not_of(L" \t\r\n"), b = s.find_last_not_of(L" \t\r\n");
    return a == wstring::npos ? L"" : s.substr(a, b - a + 1);
}
inline wstring ReplaceAll(wstring s, const wstring& from, const wstring& to) {
    size_t p = 0;
    while ((p = s.find(from, p)) != wstring::npos) { s.replace(p, from.size(), to); p += to.size(); }
    return s;
}
inline bool IsClsid(const wstring& s) { return s.size() == 38 && s.front() == L'{' && s.back() == L'}'; }
inline wstring Base(const wstring& n) {
    if (n.size() > 4 && iswdigit(n[0]) && iswdigit(n[1]) && iswdigit(n[2]) && n[3] == L'_') return n.substr(4);
    return n;
}
inline wstring ErrText(LSTATUS r) {
    if (r == ERROR_ACCESS_DENIED) return L"Access denied - this needs administrator rights.";
    return L"Registry error " + std::to_wstring((long)r) + L".";
}
inline bool IsElevated() {
    HANDLE t;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &t)) return false;
    TOKEN_ELEVATION e{}; DWORD sz = 0;
    bool r = GetTokenInformation(t, TokenElevation, &e, sizeof(e), &sz) && e.TokenIsElevated;
    CloseHandle(t);
    return r;
}
inline bool IsWin11() {
    typedef LONG(WINAPI * Fn)(PRTL_OSVERSIONINFOW);
    HMODULE m = GetModuleHandleW(L"ntdll.dll");
    Fn f = m ? (Fn)(void*)GetProcAddress(m, "RtlGetVersion") : nullptr;
    if (!f) return true;
    RTL_OSVERSIONINFOW v{}; v.dwOSVersionInfoSize = sizeof(v);
    f(&v);
    return v.dwBuildNumber >= 22000;
}
inline bool IsCanonical(const wstring& n) {
    static const wchar_t* k[] = { L"open", L"edit", L"print", L"printto", L"play", L"explore", L"find", L"runas", L"runasuser",
        L"opennewwindow", L"opennewprocess", L"opennewtab", L"properties", L"cmd", L"powershell", L"preview", L"openas" };
    for (auto* c : k) if (_wcsicmp(n.c_str(), c) == 0) return true;
    return false;
}
// Resolve "@shell32.dll,-1234" style strings. Returns "" on failure.
inline wstring Resolve(const wstring& s) {
    if (s.empty() || s[0] != L'@') return s;
    wchar_t buf[512] = {};
    if (SUCCEEDED(SHLoadIndirectString(s.c_str(), buf, 512, nullptr))) return buf;
    return L"";
}
inline wstring Sanitize(const wstring& s) {
    wstring o;
    for (wchar_t c : s) if (iswalnum(c)) o += c;
    return o.empty() ? L"Item" : o;
}

// ---- command building -----------------------------------------------------------
inline wstring Unquote(wstring s) {
    s = Trim(s);
    if (s.size() >= 2 && s.front() == L'"' && s.back() == L'"') s = s.substr(1, s.size() - 2);
    return s;
}
inline void ParseExe(const wstring& cmd, wstring& exe, wstring& args) {
    wstring c = Trim(cmd);
    if (!c.empty() && c[0] == L'"') {
        size_t e = c.find(L'"', 1);
        if (e == wstring::npos) { exe = c.substr(1); args.clear(); return; }
        exe = c.substr(1, e - 1); args = Trim(c.substr(e + 1));
    } else {
        size_t e = c.find(L' ');
        if (e == wstring::npos) { exe = c; args.clear(); }
        else { exe = c.substr(0, e); args = Trim(c.substr(e + 1)); }
    }
}
// type: 0 program/command line, 1 PowerShell script, 2 batch/cmd script
// argMode: 0 = selected item (%1), 1 = current folder (%V), 2 = none
inline wstring BuildCommand(int type, const wstring& targetRaw, int argMode, bool hide, bool keepOpen, bool elevate) {
    wstring t = type == 0 ? Trim(targetRaw) : Unquote(targetRaw);
    if (t.empty()) return L"";
    wstring arg = argMode == 0 ? L" \"%1\"" : argMode == 1 ? L" \"%V\"" : L"";
    wstring cmd;
    if (type == 0) { cmd = t; if (t.find(L'%') == wstring::npos) cmd += arg; }
    else if (type == 1) {
        cmd = L"powershell.exe -NoProfile -ExecutionPolicy Bypass";
        if (hide) cmd += L" -WindowStyle Hidden";
        cmd += L" -File \"" + t + L"\"" + arg;
    } else {
        cmd = wstring(L"cmd.exe ") + (keepOpen ? L"/k" : L"/c") + L" \"\"" + t + L"\"" + arg + L"\"";
    }
    if (elevate) {
        wstring exe, args;
        ParseExe(cmd, exe, args);
        wstring e1 = ReplaceAll(exe, L"'", L"''");
        wstring a1 = ReplaceAll(ReplaceAll(args, L"'", L"''"), L"\"", L"\\\"");
        cmd = L"powershell.exe -NoProfile -WindowStyle Hidden -Command \"Start-Process -Verb RunAs -FilePath '" + e1 + L"'";
        if (!args.empty()) cmd += L" -ArgumentList '" + a1 + L"'";
        cmd += L"\"";
    }
    return cmd;
}

// ---- built-in Windows 11 entries that can be hidden via the Blocked list ------------------
struct Builtin { const wchar_t* name; const wchar_t* clsid; };
inline const Builtin kBuiltins[] = {
    { L"Share",                     L"{E2BF9676-5F8F-435C-97EB-11607A5BEDF7}" },
    { L"Give access to",            L"{F81E9010-6EA4-11CE-A7FF-00AA003CA9F6}" },
    { L"Restore previous versions", L"{596AB062-B4D2-4215-9F74-E9109B0A8153}" },
    { L"Cast to Device",            L"{7AD84985-87B4-4A16-BE58-8B72A5B390F7}" },
    { L"Pin to Start",              L"{470C0EBD-5D73-4D58-9CED-E91E22E23282}" },
    { L"Include in library",        L"{3DAD6C5D-2167-4CAE-9914-F99E41C12CFA}" },
    { L"Send to",                   L"{7BA4C740-9E81-11CF-99D3-00AA004AE837}" },
};

struct NewSpec {
    wstring label, command, icon;
    std::vector<wstring> targets;      // registry paths relative to Software\Classes
    bool extended = false, sepBefore = false, sepAfter = false, single = false, shield = false;
    int position = 0;
};

// ---- the model -------------------------------------------------------------------
class Model {
public:
    std::vector<Scope> scopes;
    std::vector<Item> items;
    bool admin = false;

    Model() {
        admin = IsElevated();
        scopes = {
            { L"All files",               L"*" },
            { L"All file system objects", L"AllFilesystemObjects" },
            { L"Folders",                 L"Directory" },
            { L"Folder background",       L"Directory\\Background" },
            { L"Folder (class)",          L"Folder" },
            { L"Drives",                  L"Drive" },
            { L"Desktop background",      L"DesktopBackground" },
        };
    }

    void AddExtension(wstring ext) {
        ext = Trim(ext);
        if (ext.empty()) return;
        if (ext[0] != L'.') ext = L"." + ext;
        AddScope(ext, L"SystemFileAssociations\\" + ext);
        wstring prog;
        if (reg::GetStr(HKEY_CLASSES_ROOT, ext, nullptr, prog) && !prog.empty())
            AddScope(ext + L" (" + prog + L")", prog);
    }

    // ---- scan ----
    void Scan() {
        items.clear();
        std::map<wstring, Item> found;
        const HKEY roots[2] = { HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER };
        for (int si = 0; si < (int)scopes.size(); si++) {
            for (int h = 0; h < 2; h++) {
                bool hklm = (h == 0);
                wstring vp = scopes[si].path + L"\\shell";
                for (auto& n : reg::SubKeys(roots[h], L"Software\\Classes\\" + vp)) {
                    wstring key = Lower(vp + L"\\" + n) + L"|v";
                    if (found.count(key)) continue;
                    Item it;
                    if (LoadVerb(roots[h], hklm, si, vp, n, it)) found[key] = std::move(it);
                }
                wstring hp = scopes[si].path + L"\\shellex\\ContextMenuHandlers";
                for (auto& n : reg::SubKeys(roots[h], L"Software\\Classes\\" + hp)) {
                    wstring key = Lower(hp + L"\\" + n) + L"|h";
                    if (found.count(key)) continue;
                    found[key] = LoadHandler(roots[h], hklm, si, hp, n);
                }
            }
        }
        for (auto& kv : found) items.push_back(std::move(kv.second));
        std::sort(items.begin(), items.end(), [](const Item& a, const Item& b) {
            if (a.scopeIdx != b.scopeIdx) return a.scopeIdx < b.scopeIdx;
            if (a.kind != b.kind) return a.kind < b.kind;
            int pa = Rank(a), pb = Rank(b);
            if (pa != pb) return pa < pb;
            return Lower(a.keyName) < Lower(b.keyName);
        });
    }

    // ---- classic menu ----
    bool ClassicEnabled() const { return reg::KeyExists(HKEY_CURRENT_USER, wstring(kClassicKey) + L"\\InprocServer32"); }
    wstring SetClassic(bool on) {
        LSTATUS r = on ? reg::SetStr(HKEY_CURRENT_USER, wstring(kClassicKey) + L"\\InprocServer32", nullptr, L"")
                       : reg::DeleteTree(HKEY_CURRENT_USER, kClassicKey);
        Notify();
        return r == ERROR_SUCCESS ? L"" : ErrText(r);
    }

    // ---- built-in blocked list ----
    bool IsBlocked(const wstring& clsid) const {
        return reg::HasValue(HKEY_CURRENT_USER, kBlocked, clsid.c_str()) || reg::HasValue(HKEY_LOCAL_MACHINE, kBlocked, clsid.c_str());
    }
    wstring SetBlocked(const wstring& clsid, bool block) {
        LSTATUS r;
        if (block) r = reg::SetStr(HKEY_CURRENT_USER, kBlocked, clsid.c_str(), L"Blocked by ContextForge");
        else {
            r = reg::DelValue(HKEY_CURRENT_USER, kBlocked, clsid.c_str());
            if (r == ERROR_SUCCESS && reg::HasValue(HKEY_LOCAL_MACHINE, kBlocked, clsid.c_str())) {
                if (!admin) return L"This entry is blocked machine-wide; run as administrator to unblock it.";
                r = reg::DelValue(HKEY_LOCAL_MACHINE, kBlocked, clsid.c_str());
            }
        }
        Notify();
        return r == ERROR_SUCCESS ? L"" : ErrText(r);
    }

    // ---- per-item operations ----
    wstring LockReason(const Item& it) const {
        if (it.hklm && !admin) return L"System-wide entry: administrator rights are needed to edit, rename or reorder it. (You can still enable/disable it.)";
        if (it.kind == Kind::Verb && IsCanonical(it.keyName)) return L"Core Explorer verb: its position is fixed (you can still disable it).";
        return L"";
    }

    wstring SetEnabled(const Item& it, bool on) {
        LSTATUS r = ERROR_SUCCESS;
        if (it.kind == Kind::Verb) {
            wstring full = it.Full();
            if (on) {
                r = reg::DelValue(HKEY_CURRENT_USER, full, L"LegacyDisable");
                if (r == ERROR_SUCCESS && it.hklm && reg::KeyIsEmpty(HKEY_CURRENT_USER, full)) reg::DeleteTree(HKEY_CURRENT_USER, full);
                if (r == ERROR_SUCCESS && it.hklm && reg::HasValue(HKEY_LOCAL_MACHINE, full, L"LegacyDisable")) {
                    if (!admin) return L"Disabled in the system registry; run as administrator to enable it.";
                    r = reg::DelValue(HKEY_LOCAL_MACHINE, full, L"LegacyDisable");
                }
            } else {
                r = reg::SetStr(HKEY_CURRENT_USER, full, L"LegacyDisable", L"");   // per-user override, no admin needed
            }
        } else {
            if (it.clsid.empty()) return L"This handler has no CLSID, so it cannot be blocked.";
            return SetBlocked(it.clsid, !on);
        }
        Notify();
        return r == ERROR_SUCCESS ? L"" : ErrText(r);
    }

    wstring SaveVerb(const Item& o, const Item& e) {
        if (o.hklm && !admin) return L"Run as administrator to edit system-wide entries.";
        HKEY root = o.Root();
        wstring full = o.Full();
        LSTATUS r = ERROR_SUCCESS;
        if (e.display != o.display) r = o.hasMui ? reg::SetStr(root, full, L"MUIVerb", e.display) : reg::SetStr(root, full, nullptr, e.display);
        if (r == ERROR_SUCCESS && !o.submenu && e.command != o.command) r = reg::SetStr(root, full + L"\\command", nullptr, e.command);
        if (r == ERROR_SUCCESS) r = e.icon.empty() ? reg::DelValue(root, full, L"Icon") : reg::SetStr(root, full, L"Icon", e.icon);
        if (r == ERROR_SUCCESS) r = e.extended ? reg::SetStr(root, full, L"Extended", L"") : reg::DelValue(root, full, L"Extended");
        if (r == ERROR_SUCCESS) r = e.position == 1 ? reg::SetStr(root, full, L"Position", L"Top")
                                  : e.position == 2 ? reg::SetStr(root, full, L"Position", L"Bottom")
                                                    : reg::DelValue(root, full, L"Position");
        if (r == ERROR_SUCCESS) r = e.single ? reg::SetStr(root, full, L"MultiSelectModel", L"Single") : reg::DelValue(root, full, L"MultiSelectModel");
        if (r == ERROR_SUCCESS) {
            DWORD f = 0; reg::GetDword(root, full, L"CommandFlags", f);
            f &= ~(DWORD)0x60;
            if (e.sepBefore) f |= 0x20;
            if (e.sepAfter) f |= 0x40;
            r = f ? reg::SetDword(root, full, L"CommandFlags", f) : reg::DelValue(root, full, L"CommandFlags");
        }
        Notify();
        return r == ERROR_SUCCESS ? L"" : ErrText(r);
    }

    wstring Delete(const Item& it) {
        if (it.hklm && !admin) return L"Run as administrator to delete system-wide entries. (Disabling does not need admin.)";
        LSTATUS r = reg::DeleteTree(it.Root(), it.Full());
        if (r == ERROR_SUCCESS && it.kind == Kind::Verb && it.hklm) reg::DeleteTree(HKEY_CURRENT_USER, it.Full());
        Notify();
        return r == ERROR_SUCCESS ? L"" : ErrText(r);
    }

    // Moves an item one place in its (location, kind) group by renumbering key names (010_, 020_ ...).
    // Explorer lists entries in registry key order, so this changes the real menu order.
    wstring Move(int idx, int dir) {
        const Item cur = items[idx];
        std::vector<int> g;
        for (int i = 0; i < (int)items.size(); i++)
            if (items[i].scopeIdx == cur.scopeIdx && items[i].kind == cur.kind) g.push_back(i);
        int pos = (int)(std::find(g.begin(), g.end(), idx) - g.begin());
        int t = pos + dir;
        if (t < 0 || t >= (int)g.size()) return L"Already at the edge.";
        std::swap(g[pos], g[t]);
        bool changed = false;
        for (int k = 0; k < (int)g.size(); k++) {
            const Item& it = items[g[k]];
            if (!LockReason(it).empty()) continue;
            wchar_t pre[16];
            swprintf(pre, 16, L"%03d_", (k + 1) * 10);
            wstring nn = wstring(pre) + Base(it.keyName);
            if (nn == it.keyName) continue;
            wstring ens = (it.kind == Kind::Handler && IsClsid(it.keyName)) ? it.keyName : L"";
            bool stub = it.kind == Kind::Verb && it.hklm && reg::HasValue(HKEY_CURRENT_USER, it.Full(), L"LegacyDisable");
            if (!reg::RenameKey(it.Root(), L"Software\\Classes\\" + it.parent, it.keyName, nn, ens))
                return L"Could not rename '" + it.keyName + L"' (permissions?).";
            if (stub) {
                reg::DeleteTree(HKEY_CURRENT_USER, it.Full());
                reg::SetStr(HKEY_CURRENT_USER, L"Software\\Classes\\" + it.parent + L"\\" + nn, L"LegacyDisable", L"");
            }
            changed = true;
        }
        Notify();
        return changed ? L"" : L"No change: neighbouring entries are locked (core verbs or need admin).";
    }

    wstring CreateItem(const NewSpec& s, int& created) {
        created = 0;
        for (auto& tgt : s.targets) {
            wstring parent = L"Software\\Classes\\" + tgt + L"\\shell";
            wstring base = L"RCE_" + Sanitize(s.label), name = base;
            int n = 2;
            while (reg::KeyExists(HKEY_CURRENT_USER, parent + L"\\" + name)) name = base + L"_" + std::to_wstring(n++);
            wstring full = parent + L"\\" + name;
            LSTATUS r = reg::SetStr(HKEY_CURRENT_USER, full, nullptr, s.label);
            if (r != ERROR_SUCCESS) return ErrText(r);
            reg::SetStr(HKEY_CURRENT_USER, full, L"RCE_Managed", L"1");
            if (!s.icon.empty()) reg::SetStr(HKEY_CURRENT_USER, full, L"Icon", s.icon);
            if (s.extended) reg::SetStr(HKEY_CURRENT_USER, full, L"Extended", L"");
            if (s.position == 1) reg::SetStr(HKEY_CURRENT_USER, full, L"Position", L"Top");
            if (s.position == 2) reg::SetStr(HKEY_CURRENT_USER, full, L"Position", L"Bottom");
            if (s.single) reg::SetStr(HKEY_CURRENT_USER, full, L"MultiSelectModel", L"Single");
            if (s.shield) reg::SetStr(HKEY_CURRENT_USER, full, L"HasLUAShield", L"");
            DWORD f = (s.sepBefore ? 0x20 : 0) | (s.sepAfter ? 0x40 : 0);
            if (f) reg::SetDword(HKEY_CURRENT_USER, full, L"CommandFlags", f);
            r = reg::SetStr(HKEY_CURRENT_USER, full + L"\\command", nullptr, s.command);
            if (r != ERROR_SUCCESS) return ErrText(r);
            created++;
        }
        Notify();
        return L"";
    }

    static void Notify() { SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr); }

private:
    static int Rank(const Item& a) {
        if (a.kind == Kind::Handler) return 1;
        return a.position == 1 ? 0 : a.position == 2 ? 2 : 1;
    }
    void AddScope(const wstring& label, const wstring& path) {
        for (auto& s : scopes) if (_wcsicmp(s.path.c_str(), path.c_str()) == 0) return;
        scopes.push_back({ label, path });
    }

    bool LoadVerb(HKEY root, bool hklm, int si, const wstring& parent, const wstring& name, Item& it) {
        it.kind = Kind::Verb; it.hklm = hklm; it.scopeIdx = si; it.parent = parent; it.keyName = name;
        wstring full = L"Software\\Classes\\" + parent + L"\\" + name, s;
        it.submenu = reg::HasValue(root, full, L"SubCommands") || reg::HasValue(root, full, L"ExtendedSubCommandsKey");
        if (!hklm && !it.submenu && !reg::KeyExists(root, full + L"\\command")) return false;   // leftover disable-stub
        if (reg::GetStr(root, full, L"MUIVerb", s) && !s.empty()) { it.hasMui = true; it.display = Resolve(s); }
        else if (reg::GetStr(root, full, nullptr, s) && !s.empty()) it.display = Resolve(s);
        if (it.display.empty()) it.display = name;
        it.display = ReplaceAll(it.display, L"&", L"");
        reg::GetStr(root, full + L"\\command", nullptr, it.command);
        reg::GetStr(root, full, L"Icon", it.icon);
        it.extended = reg::HasValue(root, full, L"Extended");
        DWORD f = 0;
        if (reg::GetDword(root, full, L"CommandFlags", f)) { it.sepBefore = (f & 0x20) != 0; it.sepAfter = (f & 0x40) != 0; }
        if (reg::GetStr(root, full, L"Position", s)) it.position = _wcsicmp(s.c_str(), L"Top") == 0 ? 1 : _wcsicmp(s.c_str(), L"Bottom") == 0 ? 2 : 0;
        if (reg::GetStr(root, full, L"MultiSelectModel", s)) it.single = _wcsicmp(s.c_str(), L"Single") == 0;
        it.managed = reg::HasValue(root, full, L"RCE_Managed");
        bool dis = reg::HasValue(HKEY_CURRENT_USER, full, L"LegacyDisable") || reg::HasValue(root, full, L"LegacyDisable");
        it.enabled = !dis;
        return true;
    }

    Item LoadHandler(HKEY root, bool hklm, int si, const wstring& parent, const wstring& name) {
        Item it; it.kind = Kind::Handler; it.hklm = hklm; it.scopeIdx = si; it.parent = parent; it.keyName = name;
        wstring full = L"Software\\Classes\\" + parent + L"\\" + name, def;
        reg::GetStr(root, full, nullptr, def);
        it.clsid = IsClsid(def) ? def : IsClsid(name) ? name : L"";
        if (!it.clsid.empty()) {
            wstring cl = L"CLSID\\" + it.clsid;
            reg::GetStr(HKEY_CLASSES_ROOT, cl, nullptr, it.display);
            reg::GetStr(HKEY_CLASSES_ROOT, cl + L"\\InprocServer32", nullptr, it.dll);
        }
        if (it.display.empty()) it.display = name;
        it.enabled = it.clsid.empty() || !IsBlocked(it.clsid);
        return it;
    }
};
} // namespace cf
