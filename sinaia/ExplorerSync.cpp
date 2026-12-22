#include "ExplorerSync.h"

#include <wx/arrstr.h>
#include <wx/dir.h>
#include <wx/dirctrl.h>
#include <wx/filename.h>
#include <wx/log.h>
#include <wx/time.h>
#include <wx/treectrl.h>
#include <wx/wupdlock.h>

#ifdef __WXMSW__
#include <wx/msw/wrapwin.h>
#endif

#include <algorithm>
#include <iterator>
#include <utility>
#include <vector>

namespace {

// Une copie émet des dizaines d'événements : on attend une accalmie, sans
// dépasser un délai maximal pour qu'une longue écriture ne fige pas l'affichage.
constexpr int kQuietMs   = 300;
constexpr int kMaxWaitMs = 2000;

wxString WithSeparator(const wxString& path)
{
    return wxEndsWithPathSeparator(path) ? path : path + wxFILE_SEP_PATH;
}

// Forme comparable d'un chemin : sans séparateur final, casse neutralisée là où
// le système de fichiers l'ignore.
wxString PathKey(wxString path)
{
    while (path.length() > 1 && wxEndsWithPathSeparator(path))
        path.RemoveLast();
    return wxFileName::IsCaseSensitive() ? path : path.Lower();
}

wxString ParentKey(const wxString& key)
{
    const size_t sep = key.find_last_of(wxFileName::GetPathSeparators());
    return sep == wxString::npos ? wxString() : PathKey(key.Left(sep + 1));
}

bool IsRemovable(const wxString& path)
{
#ifdef __WXMSW__
    const wxString volume = wxFileName(WithSeparator(path)).GetVolume();
    if (volume.length() != 1)
        return false;   // chemin réseau \\serveur\partage
    const UINT type = ::GetDriveTypeW((volume + wxT(":\\")).wc_str());
    return type == DRIVE_REMOVABLE || type == DRIVE_CDROM;
#else
    wxUnusedVar(path);
    return false;
#endif
}

wxDirItemData* DataOf(wxTreeCtrl* tree, const wxTreeItemId& item)
{
    return static_cast<wxDirItemData*>(tree->GetItemData(item));
}

} // namespace

ExplorerSync::ExplorerSync(wxGenericDirCtrl* dirCtrl, std::function<void()> refreshFiles)
    : m_dirCtrl(dirCtrl),
      m_tree(dirCtrl->GetTreeCtrl()),
      m_refreshFiles(std::move(refreshFiles)),
      m_timer(this)
{
    Bind(wxEVT_FSWATCHER, &ExplorerSync::OnFileSystemEvent, this);
    Bind(wxEVT_TIMER, &ExplorerSync::OnTimer, this);

    // L'ensemble des dossiers visibles a changé. Lié sur l'arbre lui-même :
    // wxGenericDirCtrl consomme ces événements sans les propager.
    const auto onTree = [this](wxTreeEvent& evt) { evt.Skip(); Schedule(); };
    m_tree->Bind(wxEVT_TREE_ITEM_EXPANDED, onTree, wxID_ANY, wxID_ANY);
    m_tree->Bind(wxEVT_TREE_ITEM_COLLAPSED, onTree, wxID_ANY, wxID_ANY);
    m_tree->Bind(wxEVT_TREE_SEL_CHANGED, onTree, wxID_ANY, wxID_ANY);

    Schedule();   // premières surveillances, une fois la boucle d'événements lancée
}

void ExplorerSync::RefreshAll()
{
    m_allDirty = true;
    Flush();
}

void ExplorerSync::OnAppActivated()
{
    for (const auto& folder : VisibleFolders())
        if (m_watchers.count(folder.first) == 0 && IsRemovable(folder.second))
            m_dirty.insert(folder.first);
    if (!m_dirty.empty())
        Schedule();
}

void ExplorerSync::OnFileSystemEvent(wxFileSystemWatcherEvent& evt)
{
    const wxString key = PathKey(evt.GetPath().GetFullPath());
    switch (evt.GetChangeType())
    {
    case wxFSW_EVENT_ERROR:
        m_stale.insert(key);
        m_allDirty = true;
        break;
    case wxFSW_EVENT_WARNING:
        // Tampon plein, événements perdus : tout le dossier surveillé est à relire.
        m_dirty.insert(key);
        break;
    case wxFSW_EVENT_CREATE:
    case wxFSW_EVENT_DELETE:
    case wxFSW_EVENT_RENAME:
        m_dirty.insert(ParentKey(key));
        // Un dossier recréé sous le même nom demande une nouvelle surveillance. Le
        // watcher n'est pas détruit ici : cet événement vient de lui.
        m_stale.insert(key);
        break;
    case wxFSW_EVENT_MODIFY:
        // Fichier réécrit (sa vignette est à revoir) ou contenu d'un sous-dossier.
        m_touched.insert(key);
        break;
    default:
        return;
    }
    Schedule();
}

void ExplorerSync::Schedule()
{
    const wxLongLong now = wxGetUTCTimeMillis();
    if (m_firstPending == 0)
        m_firstPending = now;
    const long remaining = (m_firstPending + kMaxWaitMs - now).ToLong();
    m_timer.StartOnce(std::clamp<long>(remaining, 1, kQuietMs));
}

void ExplorerSync::OnTimer(wxTimerEvent& WXUNUSED(evt))
{
    if (m_paused > 0)
        m_timer.StartOnce(kQuietMs);
    else
        Flush();
}

void ExplorerSync::Flush()
{
    m_timer.Stop();
    m_firstPending = 0;

    // Un dossier peut disparaître ou être refusé entre deux appels : c'est un cas
    // normal ici, pas une erreur à afficher.
    wxLogNull noLog;

    const wxString shown = m_dirCtrl->GetPath();
    const wxString shownKey = PathKey(shown);
    const bool filesDirty = m_allDirty || m_dirty.count(shownKey) > 0
        || std::any_of(m_touched.begin(), m_touched.end(),
                       [&shownKey](const wxString& key) { return ParentKey(key) == shownKey; });

    if (m_allDirty || !m_dirty.empty() || !m_touched.empty())
    {
        VisitChildren(m_dirCtrl->GetRootId(), true);
        m_dirty.clear();
        m_touched.clear();
        m_allDirty = false;
    }

    // Si le dossier affiché a disparu, la sélection est passée à son parent, ce
    // qui a déjà rempli la liste.
    if (filesDirty && m_dirCtrl->GetPath() == shown && !shown.empty())
        m_refreshFiles();

    SyncWatches();
}

void ExplorerSync::VisitChildren(const wxTreeItemId& item, bool isRoot)
{
    wxTreeItemIdValue cookie;
    for (wxTreeItemId child = m_tree->GetFirstChild(item, cookie); child.IsOk();
         child = m_tree->GetNextChild(item, cookie))
    {
        const wxDirItemData* data = DataOf(m_tree, child);
        if (!data || !data->m_isDir)
            continue;
        const wxString key = PathKey(data->m_path);
        const bool dirty = m_allDirty || m_dirty.count(key) > 0;

        if (m_tree->IsExpanded(child))
        {
            if (dirty)
                SyncSubfolders(child);
            VisitChildren(child, false);
        }
        // Un lecteur replié n'est pas interrogé : il peut être vide ou lent.
        else if (!isRoot && (dirty || m_touched.count(key) > 0))
            UpdateExpander(child);
    }
}

void ExplorerSync::SyncSubfolders(const wxTreeItemId& item)
{
    const wxString path = DataOf(m_tree, item)->m_path;
    if (!wxDirExists(path))
        return;   // retiré par la relecture de son parent, ou lecteur absent
    wxDir dir(path);
    if (!dir.IsOpened())
        return;

    std::set<wxString> onDisk;
    wxString name;
    const int flags = wxDIR_DIRS | (m_dirCtrl->GetShowHidden() ? wxDIR_HIDDEN : 0);
    for (bool more = dir.GetFirst(&name, wxEmptyString, flags); more; more = dir.GetNext(&name))
        onDisk.insert(name);

    std::vector<wxTreeItemId> gone;
    wxArrayString names;   // enfants conservés, dans l'ordre de l'arbre
    wxTreeItemIdValue cookie;
    for (wxTreeItemId child = m_tree->GetFirstChild(item, cookie); child.IsOk();
         child = m_tree->GetNextChild(item, cookie))
    {
        const wxString childName = m_tree->GetItemText(child);
        if (onDisk.erase(childName) > 0)
            names.Add(childName);
        else
            gone.push_back(child);
    }
    if (gone.empty() && onDisk.empty())
        return;

    wxWindowUpdateLocker lock(m_tree);

    for (const wxTreeItemId& child : gone)
    {
        // Sans cela, l'arbre sélectionnerait un voisin quelconque.
        for (wxTreeItemId s = m_tree->GetSelection(); s.IsOk(); s = m_tree->GetItemParent(s))
        {
            if (s == child)
            {
                m_tree->SelectItem(item);
                break;
            }
            if (s == m_dirCtrl->GetRootId())
                break;
        }
        m_tree->Delete(child);
    }

    for (const wxString& added : onDisk)
    {
        // Même ordre et même « + » par défaut que wxGenericDirCtrl.
        size_t pos = 0;
        while (pos < names.GetCount() && wxCmpNatural(names[pos], added) <= 0)
            ++pos;
        auto* data = new wxDirItemData(WithSeparator(path) + added, added, true);
        const wxTreeItemId id = m_tree->InsertItem(item, pos, added,
                                                   wxFileIconsTable::folder, -1, data);
        m_tree->SetItemImage(id, wxFileIconsTable::folder_open, wxTreeItemIcon_Expanded);
        m_tree->SetItemHasChildren(id);
        names.Insert(added, pos);
    }

    // Un dossier vidé reste déplié, donc surveillé : s'il est regarni, ses
    // sous-dossiers réapparaissent, et son « + » avec eux.
    m_tree->SetItemHasChildren(item, !names.IsEmpty());
}

void ExplorerSync::UpdateExpander(const wxTreeItemId& item)
{
    wxDirItemData* data = DataOf(m_tree, item);
    // Remet le noeud dans l'état « jamais déplié » : wxGenericDirCtrl ne relit le
    // disque au dépliage que dans cet état.
    // Un « + » déjà présent est conservé sans interroger le disque ; son absence
    // vient d'un dossier trouvé vide, qui ne l'est peut-être plus.
    const bool hadExpander = m_tree->ItemHasChildren(item);
    m_tree->DeleteChildren(item);
    data->m_isExpanded = false;
    m_tree->SetItemHasChildren(item, hadExpander || data->HasSubDirs());
}

void ExplorerSync::CollectVisible(const wxTreeItemId& item, std::map<wxString, wxString>& out) const
{
    wxTreeItemIdValue cookie;
    for (wxTreeItemId child = m_tree->GetFirstChild(item, cookie); child.IsOk();
         child = m_tree->GetNextChild(item, cookie))
    {
        const wxDirItemData* data = DataOf(m_tree, child);
        if (!data || !data->m_isDir || !m_tree->IsExpanded(child))
            continue;
        out.emplace(PathKey(data->m_path), data->m_path);
        CollectVisible(child, out);
    }
}

std::map<wxString, wxString> ExplorerSync::VisibleFolders() const
{
    std::map<wxString, wxString> folders;
    CollectVisible(m_dirCtrl->GetRootId(), folders);
    const wxString shown = m_dirCtrl->GetPath();
    if (!shown.empty())
        folders.emplace(PathKey(shown), shown);
    return folders;
}

void ExplorerSync::SyncWatches()
{
    const std::map<wxString, wxString> wanted = VisibleFolders();

    for (auto it = m_watchers.begin(); it != m_watchers.end();)
        it = (m_stale.count(it->first) > 0 || wanted.count(it->first) == 0) ? m_watchers.erase(it)
                                                                            : std::next(it);
    m_stale.clear();

    for (const auto& folder : wanted)
    {
        if (m_watchers.count(folder.first) > 0 || IsRemovable(folder.second)
            || !wxDirExists(folder.second))
            continue;
        auto watcher = std::make_unique<wxFileSystemWatcher>();
        watcher->SetOwner(this);
        if (watcher->Add(wxFileName::DirName(folder.second)))
            m_watchers.emplace(folder.first, std::move(watcher));
    }
}
