#pragma once
// Eventide's data (the module database, factory sigfiles) is not in the repository. Tests that
// need it read it from the folder named by the H7600_DATA_DIR environment variable (the same
// folder the app and tools/rack use, see the README) and SKIP when it is not there.
//
//   <H7600_DATA_DIR>/sigdbase.txt   module database (or any sigdbase*.txt, or a 0C capture
//                                   sigdbase*.syx)
//   <H7600_DATA_DIR>/sigfiles/      sigfiles read from the unit: .sig text or 0A captures (.syx);
//                                   files directly in the folder are read too
#include "h7600/Protocol.h"
#include "h7600/Sigfile.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

inline std::filesystem::path dataDir()
{
    if (auto* d = std::getenv("H7600_DATA_DIR"); d && *d) return d;
    return {};
}

inline std::optional<std::string> readText(const std::filesystem::path& p)
{
    std::ifstream f(p, std::ios::binary);
    if (! f) return std::nullopt;
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

/// Text of a .sig or .txt file, or the payload text of a .syx frame (stops at the NUL).
inline std::optional<std::string> sigfileText(const std::filesystem::path& p)
{
    auto raw = readText(p);
    if (! raw) return std::nullopt;
    if (p.extension() == ".syx")
    {
        auto f = h7600::parseFrame(h7600::Bytes(raw->begin(), raw->end()));
        if (! f) return std::nullopt;
        return h7600::payloadText(*f);
    }
    auto nul = raw->find('\0');
    return nul == std::string::npos ? *raw : raw->substr(0, nul);
}

/// The full module database text from the data folder, if it is there.
inline std::optional<std::string> fullDatabaseText()
{
    auto dir = dataDir();
    if (dir.empty()) return std::nullopt;
    if (std::filesystem::exists(dir / "sigdbase.txt")) return sigfileText(dir / "sigdbase.txt");
    std::vector<std::filesystem::path> found;
    std::error_code ec;
    for (auto& e : std::filesystem::directory_iterator(dir, ec))
    {
        auto ext = e.path().extension();
        if (e.path().filename().string().rfind("sigdbase", 0) == 0 && (ext == ".txt" || ext == ".syx"))
            found.push_back(e.path());
    }
    std::sort(found.begin(), found.end());
    return found.empty() ? std::nullopt : sigfileText(found.front());
}

/// Every sigfile in the data folder and its sigfiles/ subfolder.
inline std::vector<std::filesystem::path> externalSigfiles()
{
    std::vector<std::filesystem::path> out;
    auto dir = dataDir();
    if (dir.empty()) return out;
    std::error_code ec;
    for (auto& d : { dir, dir / "sigfiles" })
        for (auto& e : std::filesystem::directory_iterator(d, ec))
        {
            auto ext = e.path().extension();
            bool ok = ext == ".sig";
            if (ext == ".syx" && e.file_size(ec) < 100000) // a 0A capture, not some other message
                if (auto raw = readText(e.path()))
                    if (auto f = h7600::parseFrame(h7600::Bytes(raw->begin(), raw->end())))
                        ok = f->code == static_cast<std::uint8_t>(h7600::Code::SigfileDumpRemote);
            if (ok) out.push_back(e.path());
        }
    std::sort(out.begin(), out.end());
    return out;
}

/// The sigfile in the data folder whose program name (HEAD title) is `programName`.
inline std::optional<std::string> factorySigfileText(const std::string& programName)
{
    for (auto& p : externalSigfiles())
        if (auto t = sigfileText(p))
            if (auto sf = h7600::parseSigfile(*t); sf && sf->programName == programName)
                return t;
    return std::nullopt;
}
