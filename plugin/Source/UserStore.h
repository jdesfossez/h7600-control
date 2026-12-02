#pragma once
// Favorites, user tags and recents, persisted in the app's settings file: "H7600 Control/
// user.settings" in the system's per-user application data folder (~/Library/Application Support
// on macOS, %APPDATA% on Windows, ~/.config on Linux). Never sent to the unit.

#include <juce_data_structures/juce_data_structures.h>

#include "h7600/PresetCatalog.h"

class UserStore
{
public:
    UserStore();
    h7600::UserData& data() { return user; }
    void save();
    /// The settings file itself, for other settings (the data folder).
    juce::PropertiesFile& settings() { return *file; }

private:
    std::unique_ptr<juce::PropertiesFile> file;
    h7600::UserData user;
};
