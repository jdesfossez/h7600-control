#include "ModuleDbStore.h"

#include "h7600/Protocol.h"

namespace
{
constexpr const char* folderKey = "dataFolder";
constexpr const char* fileName = "sigdbase.txt";
}

ModuleDbStore::ModuleDbStore(juce::PropertiesFile& s) : settings(s) { load(); }

juce::File ModuleDbStore::folder() const
{
    auto path = juce::SystemStats::getEnvironmentVariable("H7600_DATA_DIR", {});
    if (path.isEmpty()) path = settings.getValue(folderKey);
    return juce::File::isAbsolutePath(path) ? juce::File(path) : juce::File();
}

bool ModuleDbStore::setFolder(const juce::File& f, juce::String* error)
{
    if (f == juce::File() || ! (f.isDirectory() || f.createDirectory().wasOk()))
    {
        if (error) *error = "Cannot use " + f.getFullPathName() + " as the data folder";
        return false;
    }
    settings.setValue(folderKey, f.getFullPathName());
    settings.saveIfNeeded();
    load();
    return true;
}

std::string ModuleDbStore::databaseText(const juce::File& f)
{
    juce::MemoryBlock mb;
    if (! f.loadFileAsData(mb)) return {};
    std::string text(static_cast<const char*>(mb.getData()), mb.getSize());
    // A raw 0C capture (.syx): take the payload text.
    if (auto frame = h7600::parseFrame(h7600::Bytes(text.begin(), text.end())))
        if (frame->code == static_cast<std::uint8_t>(h7600::Code::SigdbaseDump))
            text = h7600::payloadText(*frame);
    if (auto nul = text.find('\0'); nul != std::string::npos) text.resize(nul);
    return text;
}

void ModuleDbStore::load()
{
    db.reset();
    auto dir = folder();
    if (! dir.isDirectory()) return;
    juce::Array<juce::File> candidates { dir.getChildFile(fileName) };
    auto others = dir.findChildFiles(juce::File::findFiles, false, "sigdbase*.txt;sigdbase*.syx");
    others.sort();
    candidates.addArray(others);
    for (auto& f : candidates)
        if (f.existsAsFile())
            if (auto parsed = h7600::ModuleDb::parse(databaseText(f)))
            {
                db = std::move(*parsed);
                return;
            }
}

juce::String ModuleDbStore::describe() const
{
    if (! hasFolder()) return "No module database yet (no data folder chosen)";
    if (! db) return "No module database in the data folder yet";
    return "Module database: " + juce::String((int) db->modules().size()) + " modules";
}

bool ModuleDbStore::setFromText(const std::string& text, juce::String* error)
{
    auto fail = [error](const juce::String& m) { if (error) *error = m; return false; };
    std::string err;
    auto parsed = h7600::ModuleDb::parse(text, &err);
    if (! parsed) return fail("Not a module database: " + juce::String(err));
    auto dir = folder();
    if (dir == juce::File()) return fail("Choose a data folder first (Module database menu)");
    auto f = dir.getChildFile(fileName);
    if (! dir.createDirectory().wasOk() || ! f.replaceWithData(text.data(), text.size()))
        return fail("Cannot write " + f.getFullPathName());
    db = std::move(*parsed);
    return true;
}

bool ModuleDbStore::importFile(const juce::File& f, juce::String* error)
{
    if (! f.existsAsFile())
    {
        if (error) *error = "Cannot read " + f.getFullPathName();
        return false;
    }
    return setFromText(databaseText(f), error);
}
