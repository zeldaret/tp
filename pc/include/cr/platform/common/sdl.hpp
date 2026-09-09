#pragma once

namespace cr::platform::common {
    namespace sdl {
        void InitializeSDLMeta();
    }

    namespace dialogs {
        struct FileFilter {
            const char* mName;
            const char* mPattern;
        };

        using Callback = void (*)(void* userdata, const char* const* filelist, int filter);

        void ShowOpenFileDialog(Callback callback, void* userdata, void* window, const FileFilter* filters, int nfilters, const char* default_location, bool allow_many);
        void ShowOpenFolderDialog(Callback callback, void* userdata, void* window, const char* default_location, bool allow_many);
    }
}