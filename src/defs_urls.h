#pragma once
#include "version.h"

// Two-level macro to stringize the numeric version definitions to a version
// string. See https://gcc.gnu.org/onlinedocs/cpp/Stringizing.html for details.
#define TO_STR(x) #x
#define TO_VERSION_STR(major, minor) \
    TO_STR(major)                    \
    "." TO_STR(minor)

// Icons used for the main window and dialogs
#define MIXXX_ICON_PATH ":/images/icons/scalable/apps/mixxx.svg"
#define MIXXX_LOGO_PATH ":/images/mixxx_logo.svg"

#define CANDILIX_VERSION        "1.1.1"
#define CANDILIX_CONTACT_URL    "mailto:DJ_Candilix@outlook.com"
#define MIXXX_WEBSITE_URL       "https://www.mixxx.org"
#define MIXXX_WEBSITE_SHORT_URL "www.mixxx.org"
#define MIXXX_SUPPORT_URL       "https://www.mixxx.org/support/"
#define MIXXX_TRANSLATION_URL "https://explore.transifex.com/mixxx-dj-software/"
#define CANDILIX_DONATE_URL     "https://candilix.co.uk/donate"
#define CANDILIX_MANUAL_URL     "https://candilix.co.uk/manual"
#define MIXXX_TRADEMARK_URL "https://mixxx.org/trademark/"

#define MIXXX_CONTROLLER_FORUMS_URL \
    "https://mixxx.discourse.group/c/controller-mappings/10"

#define MIXXX_WIKI_URL "https://github.com/mixxxdj/mixxx/wiki"
#define MIXXX_WIKI_TROUBLESHOOTING_SOUND_URL \
    CANDILIX_MANUAL_URL "#problems"
#define MIXXX_WIKI_HARDWARE_COMPATIBILITY_URL \
    CANDILIX_MANUAL_URL "#controllers"
#define MIXXX_WIKI_AUDIO_LATENCY_URL \
    CANDILIX_MANUAL_URL "#problems"
#define MIXXX_WIKI_CONTROLLER_MAPPING_FORMAT_URL \
    MIXXX_WIKI_URL "/Midi-Controller-Mapping-File-Format"
#define MIXXX_WIKI_MIDI_SCRIPTING_URL \
    MIXXX_WIKI_URL "/Midi-Scripting"

// Only for the pages of single controllers and for developers
#define MIXXX_MANUAL_URL                        \
    "https://manual.mixxx.org/" TO_VERSION_STR( \
            MIXXX_VERSION_MAJOR, MIXXX_VERSION_MINOR)
#define MIXXX_MANUAL_SHORTCUTS_URL \
    CANDILIX_MANUAL_URL "#shortcuts"
#define MIXXX_MANUAL_COMMANDLINEOPTIONS_URL \
    MIXXX_MANUAL_URL "/chapters/appendix/commandline_dev_tools.html"
#define MIXXX_MANUAL_CONTROLLERS_URL \
    CANDILIX_MANUAL_URL "#controllers"
#define MIXXX_MANUAL_CONTROLLERMANUAL_PREFIX \
    MIXXX_MANUAL_URL "/hardware/controllers/"
#define MIXXX_MANUAL_CONTROLLERMANUAL_SUFFIX ".html"
#define MIXXX_MANUAL_CONTROLS_URL \
    MIXXX_MANUAL_URL "/chapters/advanced_topics.html#mixxx-controls"
#define MIXXX_MANUAL_SOUND_URL \
    CANDILIX_MANUAL_URL "#sound"
#define MIXXX_MANUAL_SOUND_API_URL \
    CANDILIX_MANUAL_URL "#sound"
#define MIXXX_MANUAL_LIBRARY_URL \
    CANDILIX_MANUAL_URL "#library"
#define MIXXX_MANUAL_CUE_MODES_URL \
    CANDILIX_MANUAL_URL "#cues"
#define MIXXX_MANUAL_SYNC_MODES_URL \
    CANDILIX_MANUAL_URL "#sync"
#define MIXXX_MANUAL_TRACK_SEARCH_URL \
    CANDILIX_MANUAL_URL "#search"
#define MIXXX_MANUAL_MIC_MONITOR_MODES_URL \
    CANDILIX_MANUAL_URL "#problems"
#define MIXXX_MANUAL_MIC_LATENCY_URL \
    CANDILIX_MANUAL_URL "#problems"
#define MIXXX_MANUAL_BEATS_URL \
    CANDILIX_MANUAL_URL "#next"
#define MIXXX_MANUAL_KEY_URL \
    CANDILIX_MANUAL_URL "#next"
#define MIXXX_MANUAL_EQ_URL \
    CANDILIX_MANUAL_URL "#eq"
#define MIXXX_MANUAL_BROADCAST_URL \
    CANDILIX_MANUAL_URL "#broadcast"
#define MIXXX_MANUAL_VINYL_URL \
    CANDILIX_MANUAL_URL "#vinyl"
#define MIXXX_MANUAL_VINYL_TROUBLESHOOTING_URL \
    CANDILIX_MANUAL_URL "#vinyl"
#define MIXXX_MANUAL_SETTINGS_DIRECTORY_URL \
    CANDILIX_MANUAL_URL "#settings-folder"
#define MIXXX_MANUAL_OUTPUT_AND_INPUT_DEVICES \
    CANDILIX_MANUAL_URL "#sound"
#define MIXXX_MANUAL_FILENAME   "Candilix-DJ-Manual.pdf"
#define MIXXX_KBD_SHORTCUTS_FILENAME "Candilix-DJ-Keyboard-Shortcuts.pdf"
