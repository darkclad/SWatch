// PluginManager.cpp - Plugin discovery and loading implementation

#include "stdafx.h"
#include "PluginManager.h"

CPluginManager::CPluginManager()
{
}

CPluginManager::~CPluginManager()
{
    // Unload all plugins
    for (auto& entry : m_plugins)
    {
        if (entry.hModule)
        {
            FreeLibrary(entry.hModule);
            entry.hModule = nullptr;
        }
    }
    m_plugins.clear();
}

void CPluginManager::ScanPluginFolder(LPCTSTR szFolder)
{
    m_strPluginFolder = szFolder;
    m_plugins.clear();

    // Check if folder exists
    if (GetFileAttributes(szFolder) == INVALID_FILE_ATTRIBUTES)
    {
        // Create the folder
        CreateDirectory(szFolder, nullptr);
        return;
    }

    // Find all DLL files in the folder
    CString strPattern = m_strPluginFolder + _T("\\*.dll");

    WIN32_FIND_DATA fd;
    HANDLE hFind = FindFirstFile(strPattern, &fd);

    if (hFind == INVALID_HANDLE_VALUE)
        return;

    do
    {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        {
            CString strPath = m_strPluginFolder + _T("\\") + fd.cFileName;

            PluginEntry entry;
            if (ProbePlugin(strPath, entry))
            {
                m_plugins.push_back(entry);
            }
        }
    } while (FindNextFile(hFind, &fd));

    FindClose(hFind);
}

bool CPluginManager::ProbePlugin(LPCTSTR szPath, PluginEntry& entry)
{
    // Load the DLL
    HMODULE hModule = LoadLibraryEx(szPath, nullptr, LOAD_LIBRARY_AS_DATAFILE);
    if (!hModule)
    {
        // Try loading normally (might need to execute DllMain)
        hModule = LoadLibrary(szPath);
        if (!hModule)
            return false;
    }
    else
    {
        // Reload properly for function access
        FreeLibrary(hModule);
        hModule = LoadLibrary(szPath);
        if (!hModule)
            return false;
    }

    // Get required exports
    PFN_GetFaceApiVersion pfnGetVersion =
        (PFN_GetFaceApiVersion)GetProcAddress(hModule, "GetFaceApiVersion");
    PFN_CreateWatchFace pfnCreate =
        (PFN_CreateWatchFace)GetProcAddress(hModule, "CreateWatchFace");
    PFN_DestroyWatchFace pfnDestroy =
        (PFN_DestroyWatchFace)GetProcAddress(hModule, "DestroyWatchFace");

    if (!pfnGetVersion || !pfnCreate || !pfnDestroy)
    {
        FreeLibrary(hModule);
        return false;
    }

    // Check API version
    int nVersion = pfnGetVersion();
    if (nVersion != FACE_PLUGIN_API_VERSION)
    {
        FreeLibrary(hModule);
        return false;
    }

    // Create a temporary instance to get info
    IWatchFace* pFace = pfnCreate();
    if (!pFace)
    {
        FreeLibrary(hModule);
        return false;
    }

    // Get face information
    FaceInfo info;
    ZeroMemory(&info, sizeof(info));
    pFace->GetFaceInfo(&info);

    // Destroy the temporary instance
    pfnDestroy(pFace);

    // Verify info
    if (info.nApiVersion != FACE_PLUGIN_API_VERSION)
    {
        FreeLibrary(hModule);
        return false;
    }

    // Fill in the entry
    entry.strPath = szPath;
    entry.strName = info.szName;
    entry.info = info;
    entry.pfnCreate = pfnCreate;
    entry.pfnDestroy = pfnDestroy;

    // Keep the module loaded
    entry.hModule = hModule;

    return true;
}

const PluginEntry& CPluginManager::GetPlugin(int nIndex) const
{
    static PluginEntry emptyEntry;
    if (nIndex < 0 || nIndex >= (int)m_plugins.size())
        return emptyEntry;
    return m_plugins[nIndex];
}

IWatchFace* CPluginManager::LoadFace(int nIndex)
{
    if (nIndex < 0 || nIndex >= (int)m_plugins.size())
        return nullptr;

    PluginEntry& entry = m_plugins[nIndex];

    // Make sure the module is loaded
    if (!entry.hModule)
    {
        entry.hModule = LoadLibrary(entry.strPath);
        if (!entry.hModule)
            return nullptr;

        // Re-acquire function pointers
        entry.pfnCreate = (PFN_CreateWatchFace)GetProcAddress(entry.hModule, "CreateWatchFace");
        entry.pfnDestroy = (PFN_DestroyWatchFace)GetProcAddress(entry.hModule, "DestroyWatchFace");
    }

    if (!entry.pfnCreate)
        return nullptr;

    return entry.pfnCreate();
}

void CPluginManager::UnloadFace(IWatchFace* pFace, int nIndex)
{
    if (!pFace)
        return;

    if (nIndex < 0 || nIndex >= (int)m_plugins.size())
    {
        // Can't find the plugin, just delete the face
        delete pFace;
        return;
    }

    PluginEntry& entry = m_plugins[nIndex];

    if (entry.pfnDestroy)
    {
        entry.pfnDestroy(pFace);
    }
    else
    {
        delete pFace;
    }

    // Note: We keep the module loaded for potential reuse
    // It will be freed in the destructor
}
