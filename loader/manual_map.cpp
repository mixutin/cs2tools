#include "manual_map.hpp"
#include "process.hpp"
#include <vector>
#include <cstring>

namespace cs2tools::loader {

namespace {

bool apply_relocations(uint8_t* image, const IMAGE_NT_HEADERS64& nt, uintptr_t delta) {
    if (!delta) return true;
    const auto& dir = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
    if (!dir.Size) return true;
    auto* reloc = reinterpret_cast<IMAGE_BASE_RELOCATION*>(image + dir.VirtualAddress);
    const auto* end = reinterpret_cast<const IMAGE_BASE_RELOCATION*>(
        image + dir.VirtualAddress + dir.Size);
    while (reloc < end && reloc->SizeOfBlock) {
        const DWORD count = (reloc->SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION)) / sizeof(WORD);
        auto* entries = reinterpret_cast<WORD*>(reloc + 1);
        for (DWORD i = 0; i < count; ++i) {
            const WORD type = entries[i] >> 12;
            const WORD off  = entries[i] & 0x0FFF;
            if (type == IMAGE_REL_BASED_DIR64) {
                auto* p = reinterpret_cast<uint64_t*>(image + reloc->VirtualAddress + off);
                *p += delta;
            }
        }
        reloc = reinterpret_cast<IMAGE_BASE_RELOCATION*>(
            reinterpret_cast<uint8_t*>(reloc) + reloc->SizeOfBlock);
    }
    return true;
}

bool resolve_imports(HANDLE process, uint8_t* image, const IMAGE_NT_HEADERS64& nt) {
    const auto& dir = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.Size) return true;
    auto* desc = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(image + dir.VirtualAddress);
    for (; desc->Name; ++desc) {
        const char* mod_name = reinterpret_cast<const char*>(image + desc->Name);
        wchar_t wname[MAX_PATH]{};
        MultiByteToWideChar(CP_ACP, 0, mod_name, -1, wname, MAX_PATH);

        HMODULE remote_mod = remote_module(process, wname);
        if (!remote_mod) {
            HMODULE local = LoadLibraryW(wname);
            if (!local) return false;
            remote_mod = remote_module(process, wname);
            FreeLibrary(local);
            if (!remote_mod) return false;
        }
        HMODULE local_mod = GetModuleHandleW(wname);
        bool free_local = false;
        if (!local_mod) {
            local_mod = LoadLibraryW(wname);
            free_local = (local_mod != nullptr);
        }
        if (!local_mod) return false;

        auto* orig = reinterpret_cast<ULONGLONG*>(image +
            (desc->OriginalFirstThunk ? desc->OriginalFirstThunk : desc->FirstThunk));
        auto* iat = reinterpret_cast<ULONGLONG*>(image + desc->FirstThunk);
        for (; *orig; ++orig, ++iat) {
            FARPROC proc = nullptr;
            if (*orig & IMAGE_ORDINAL_FLAG64) {
                proc = GetProcAddress(local_mod,
                    reinterpret_cast<LPCSTR>(static_cast<uintptr_t>(*orig & 0xFFFF)));
            } else {
                auto* by_name = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(image + *orig);
                proc = GetProcAddress(local_mod, by_name->Name);
            }
            if (!proc) { if (free_local) FreeLibrary(local_mod); return false; }
            const uintptr_t off =
                reinterpret_cast<uintptr_t>(proc) - reinterpret_cast<uintptr_t>(local_mod);
            *iat = reinterpret_cast<uintptr_t>(remote_mod) + off;
        }
        if (free_local) FreeLibrary(local_mod);
    }
    return true;
}

bool resolve_tls(uint8_t* image, uintptr_t remote_base, const IMAGE_NT_HEADERS64& nt,
                 std::vector<uintptr_t>& tls_callbacks) {
    const auto& dir = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS];
    if (!dir.Size) return true;
    auto* tls = reinterpret_cast<IMAGE_TLS_DIRECTORY64*>(image + dir.VirtualAddress);
    if (!tls->AddressOfCallBacks) return true;
    auto* cb = reinterpret_cast<uintptr_t*>(
        image + (tls->AddressOfCallBacks - nt.OptionalHeader.ImageBase));
    for (; *cb; ++cb) {
        const uintptr_t rva = *cb - nt.OptionalHeader.ImageBase;
        tls_callbacks.push_back(remote_base + rva);
    }
    return true;
}

DWORD section_protect(DWORD characteristics) {
    const bool x = characteristics & IMAGE_SCN_MEM_EXECUTE;
    const bool w = characteristics & IMAGE_SCN_MEM_WRITE;
    const bool r = characteristics & IMAGE_SCN_MEM_READ;
    if (x && w) return PAGE_EXECUTE_READWRITE;
    if (x && r) return PAGE_EXECUTE_READ;
    if (x)      return PAGE_EXECUTE;
    if (w)      return PAGE_READWRITE;
    if (r)      return PAGE_READONLY;
    return PAGE_NOACCESS;
}

}

MapResult manual_map(HANDLE process, std::span<const uint8_t> file) {
    MapResult r{};
    if (file.size() < sizeof(IMAGE_DOS_HEADER)) { r.err = "file too small"; return r; }
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(file.data());
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) { r.err = "bad mz"; return r; }
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(file.data() + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) { r.err = "bad pe"; return r; }
    if (nt->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64) { r.err = "not x64"; return r; }

    const DWORD image_size = nt->OptionalHeader.SizeOfImage;
    void* remote = VirtualAllocEx(process, nullptr, image_size,
                                  MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote) { r.err = "alloc failed"; return r; }
    r.remote_base = reinterpret_cast<uintptr_t>(remote);

    std::vector<uint8_t> local(image_size, 0);
    std::memcpy(local.data(), file.data(), nt->OptionalHeader.SizeOfHeaders);

    const auto* sec = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        if (sec[i].SizeOfRawData) {
            std::memcpy(local.data() + sec[i].VirtualAddress,
                        file.data() + sec[i].PointerToRawData,
                        sec[i].SizeOfRawData);
        }
    }

    IMAGE_NT_HEADERS64 nt_local = *nt;
    const uintptr_t delta = r.remote_base - nt->OptionalHeader.ImageBase;
    apply_relocations(local.data(), nt_local, delta);

    if (!resolve_imports(process, local.data(), nt_local)) {
        VirtualFreeEx(process, remote, 0, MEM_RELEASE);
        r.err = "imports failed";
        return r;
    }

    std::vector<uintptr_t> tls_cb;
    resolve_tls(local.data(), r.remote_base, nt_local, tls_cb);

    std::memset(local.data(), 0, nt->OptionalHeader.SizeOfHeaders);

    SIZE_T written = 0;
    if (!WriteProcessMemory(process, remote, local.data(), image_size, &written) ||
        written != image_size) {
        VirtualFreeEx(process, remote, 0, MEM_RELEASE);
        r.err = "write failed";
        return r;
    }

    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        if (!sec[i].Misc.VirtualSize) continue;
        void* addr = reinterpret_cast<void*>(r.remote_base + sec[i].VirtualAddress);
        const DWORD prot = section_protect(sec[i].Characteristics);
        DWORD old = 0;
        VirtualProtectEx(process, addr, sec[i].Misc.VirtualSize, prot, &old);
    }

    r.remote_entry = r.remote_base + nt->OptionalHeader.AddressOfEntryPoint;
    r.ok = true;
    return r;
}

}
