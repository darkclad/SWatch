// PluginManager.h - Plugin discovery and loading header

#pragma once

#include "stdafx.h"

// Information about a loaded plugin
struct PluginEntry
{
    CString strPath;                // Full path to DLL
    CString strName;                // Display name
    HMODULE hModule;                // Loaded module handle (NULL if not loaded)
    FaceInfo info;                  // Face information
    PFN_CreateWatchFace pfnCreate;  // Create function pointer
    PFN_DestroyWatchFace pfnDestroy; // Destroy function pointer

    PluginEntry()
        : hModule(nullptr)
        , pfnCreate(nullptr)
        , pfnDestroy(nullptr)
    {
        ZeroMemory(&info, sizeof(info));
    }
};

class CPluginManager
{
public:
    CPluginManager();
    ~CPluginManager();

    // Scan a folder for plugin DLLs
    void ScanPluginFolder(LPCTSTR szFolder);

    // Get the number of discovered plugins
    int GetPluginCount() const {
        return (int)m_plugins.size();
    }

    // Get plugin information by index
    const PluginEntry& GetPlugin(int nIndex) const;

    // Load a face from a plugin
    // Returns the face interface, or NULL on failure
    IWatchFace* LoadFace(int nIndex);

    // Unload a face (the face must have been created by LoadFace)
    void UnloadFace(IWatchFace* pFace, int nIndex);

    // Get plugin folder path
    const CString& GetPluginFolder() const {
        return m_strPluginFolder;
    }

private:
    // Try to load a DLL and get its information
    bool ProbePlugin(LPCTSTR szPath, PluginEntry& entry);

    std::vector<PluginEntry> m_plugins;
    CString m_strPluginFolder;
};
