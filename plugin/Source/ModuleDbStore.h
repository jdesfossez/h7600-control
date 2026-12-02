#pragma once
// The unit's module database (0E -> 0C) and the data folder it lives in. The database is
// Eventide's data, so it is not shipped with the app: the user chooses a folder (remembered in
// the app's settings), then fetches the database from their own H7600 (about 2 minutes) or
// imports a saved copy; or they choose a folder that already holds one.
//
//   <data folder>/sigdbase.txt   the database (any sigdbase*.txt, or a 0C capture sigdbase*.syx,
//                                is read too)
//   <data folder>/sent/          a copy of every sigfile sent with "Run on unit"
//
// The H7600_DATA_DIR environment variable, when set, names the folder instead of the setting
// (for the snapshot tool and for sharing one folder with the tests and tools/rack).

#include <juce_data_structures/juce_data_structures.h>

#include "h7600/ModuleDb.h"

class ModuleDbStore
{
public:
    explicit ModuleDbStore(juce::PropertiesFile& settings);

    /// The database, or nullptr when the data folder has none yet (or no folder is chosen).
    const h7600::ModuleDb* get() const { return db ? &*db : nullptr; }
    juce::String describe() const;

    /// The data folder, or juce::File() when the user has not chosen one yet.
    juce::File folder() const;
    bool hasFolder() const { return folder() != juce::File(); }
    /// Remembers the folder (created if missing) and loads the database in it, if there is one.
    bool setFolder(const juce::File&, juce::String* error = nullptr);

    /// Takes the 0C payload text and saves it as sigdbase.txt in the data folder if it parses.
    bool setFromText(const std::string& text, juce::String* error = nullptr);
    /// Same from a file: plain text, or a raw 0C capture (.syx).
    bool importFile(const juce::File& f, juce::String* error = nullptr);

private:
    void load();
    static std::string databaseText(const juce::File&);

    juce::PropertiesFile& settings;
    std::optional<h7600::ModuleDb> db;
};
