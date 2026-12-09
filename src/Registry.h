// ContextForge - thin registry helpers (64-bit view).
// Copyright (c) You. All rights reserved.
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlwapi.h>
#include <string>
#include <vector>

namespace reg {
using std::wstring;
constexpr REGSAM V = KEY_WOW64_64KEY;

inline bool KeyExists(HKEY root, const wstring& sub) {
    HKEY k;
    if (RegOpenKeyExW(root, sub.c_str(), 0, KEY_READ | V, &k) != ERROR_SUCCESS) return false;
    RegCloseKey(k);
    return true;
}

inline bool HasValue(HKEY root, const wstring& sub, const wchar_t* name) {
    HKEY k;
    if (RegOpenKeyExW(root, sub.c_str(), 0, KEY_READ | V, &k) != ERROR_SUCCESS) return false;
    LSTATUS r = RegQueryValueExW(k, name, nullptr, nullptr, nullptr, nullptr);
    RegCloseKey(k);
    return r == ERROR_SUCCESS;
}

// name == nullptr reads the (Default) value.
inline bool GetStr(HKEY root, const wstring& sub, const wchar_t* name, wstring& out) {
    HKEY k;
    if (RegOpenKeyExW(root, sub.c_str(), 0, KEY_READ | V, &k) != ERROR_SUCCESS) return false;
    DWORD type = 0, sz = 0;
    LSTATUS r = RegQueryValueExW(k, name, nullptr, &type, nullptr, &sz);
    if (r != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ)) { RegCloseKey(k); return false; }
    wstring buf(sz / sizeof(wchar_t) + 2, L'\0');
    DWORD sz2 = (DWORD)(buf.size() * sizeof(wchar_t));
    r = RegQueryValueExW(k, name, nullptr, &type, (LPBYTE)buf.data(), &sz2);
    RegCloseKey(k);
    if (r != ERROR_SUCCESS) return false;
    out.assign(buf.c_str());
    return true;
}

inline bool GetDword(HKEY root, const wstring& sub, const wchar_t* name, DWORD& out) {
    HKEY k;
    if (RegOpenKeyExW(root, sub.c_str(), 0, KEY_READ | V, &k) != ERROR_SUCCESS) return false;
    DWORD type = 0, sz = sizeof(DWORD), v = 0;
    LSTATUS r = RegQueryValueExW(k, name, nullptr, &type, (LPBYTE)&v, &sz);
    RegCloseKey(k);
    if (r != ERROR_SUCCESS || type != REG_DWORD) return false;
    out = v;
    return true;
}

inline LSTATUS SetStr(HKEY root, const wstring& sub, const wchar_t* name, const wstring& v) {
    HKEY k;
    LSTATUS r = RegCreateKeyExW(root, sub.c_str(), 0, nullptr, 0, KEY_SET_VALUE | V, nullptr, &k, nullptr);
    if (r != ERROR_SUCCESS) return r;
    r = RegSetValueExW(k, name, 0, REG_SZ, (const BYTE*)v.c_str(), (DWORD)((v.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(k);
    return r;
}

inline LSTATUS SetDword(HKEY root, const wstring& sub, const wchar_t* name, DWORD v) {
    HKEY k;
    LSTATUS r = RegCreateKeyExW(root, sub.c_str(), 0, nullptr, 0, KEY_SET_VALUE | V, nullptr, &k, nullptr);
    if (r != ERROR_SUCCESS) return r;
    r = RegSetValueExW(k, name, 0, REG_DWORD, (const BYTE*)&v, sizeof(v));
    RegCloseKey(k);
    return r;
}

// Missing key/value counts as success.
inline LSTATUS DelValue(HKEY root, const wstring& sub, const wchar_t* name) {
    HKEY k;
    LSTATUS r = RegOpenKeyExW(root, sub.c_str(), 0, KEY_SET_VALUE | V, &k);
    if (r == ERROR_FILE_NOT_FOUND) return ERROR_SUCCESS;
    if (r != ERROR_SUCCESS) return r;
    r = RegDeleteValueW(k, name);
    RegCloseKey(k);
    return r == ERROR_FILE_NOT_FOUND ? ERROR_SUCCESS : r;
}

inline std::vector<wstring> SubKeys(HKEY root, const wstring& sub) {
    std::vector<wstring> out;
    HKEY k;
    if (RegOpenKeyExW(root, sub.c_str(), 0, KEY_READ | V, &k) != ERROR_SUCCESS) return out;
    wchar_t name[256];
    for (DWORD i = 0;; i++) {
        DWORD n = 256;
        if (RegEnumKeyExW(k, i, name, &n, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;
        out.emplace_back(name, n);
    }
    RegCloseKey(k);
    return out;
}

inline bool KeyIsEmpty(HKEY root, const wstring& sub) {
    HKEY k;
    if (RegOpenKeyExW(root, sub.c_str(), 0, KEY_READ | V, &k) != ERROR_SUCCESS) return false;
    DWORD subs = 0, vals = 0;
    LSTATUS r = RegQueryInfoKeyW(k, nullptr, nullptr, nullptr, &subs, nullptr, nullptr, &vals, nullptr, nullptr, nullptr, nullptr);
    RegCloseKey(k);
    return r == ERROR_SUCCESS && subs == 0 && vals == 0;
}

inline LSTATUS DeleteTree(HKEY root, const wstring& sub) {
    LSTATUS r = SHDeleteKeyW(root, sub.c_str());
    return r == ERROR_FILE_NOT_FOUND ? ERROR_SUCCESS : r;
}

// Rename = create new key, copy contents, delete old. If ensureDefault is set and the
// old key has no (Default) value, that value is written first (needed for handler keys
// that are named by their CLSID).
inline bool RenameKey(HKEY root, const wstring& parent, const wstring& oldN, const wstring& newN, const wstring& ensureDefault) {
    wstring oldP = parent + L"\\" + oldN, newP = parent + L"\\" + newN;
    if (!ensureDefault.empty()) {
        wstring d;
        if (!GetStr(root, oldP, nullptr, d) || d.empty())
            if (SetStr(root, oldP, nullptr, ensureDefault) != ERROR_SUCCESS) return false;
    }
    HKEY nk;
    if (RegCreateKeyExW(root, newP.c_str(), 0, nullptr, 0, KEY_ALL_ACCESS | V, nullptr, &nk, nullptr) != ERROR_SUCCESS) return false;
    LSTATUS r = SHCopyKeyW(root, oldP.c_str(), nk, 0);
    RegCloseKey(nk);
    if (r != ERROR_SUCCESS) { SHDeleteKeyW(root, newP.c_str()); return false; }
    SHDeleteKeyW(root, oldP.c_str());
    return true;
}
} // namespace reg
