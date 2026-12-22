#pragma once

// Tient l'arbre de l'Explorer et le panneau "Files" à jour des changements faits
// sur le disque par d'autres programmes.
//
// Est surveillé, sans récursion, ce qui est VISIBLE : les dossiers dépliés de
// l'arbre et le dossier affiché dans "Files". Un wxFileSystemWatcher PAR DOSSIER :
// sous Windows (wx 3.3.2), la suppression d'un dossier surveillé termine le fil du
// watcher, et avec lui toutes ses autres surveillances. Les événements
// ne font que désigner des dossiers à relire ; la mise à jour elle-même compare
// le disque et les contrôles, et n'y touche que ce qui diffère (dépliage,
// sélection et défilement conservés). F5 (RefreshAll) suit le même chemin.
//
// Les lecteurs amovibles ne sont pas surveillés : l'accès que garde le watcher
// empêcherait leur éjection. Ils sont relus au retour de l'application au premier
// plan (OnAppActivated).

#include <wx/event.h>
#include <wx/fswatcher.h>
#include <wx/string.h>
#include <wx/timer.h>
#include <wx/treebase.h>

#include <functional>
#include <map>
#include <memory>
#include <set>

class wxGenericDirCtrl;
class wxTreeCtrl;

class ExplorerSync : public wxEvtHandler
{
public:
    // `refreshFiles` relit le dossier affiché dans le panneau "Files".
    // `dirCtrl` doit survivre à cet objet.
    ExplorerSync(wxGenericDirCtrl* dirCtrl, std::function<void()> refreshFiles);

    // Relit immédiatement tout ce qui est visible (F5).
    void RefreshAll();

    void OnAppActivated();

    // Suspend les mises à jour tant qu'il vit : glisser ou menu contextuel en
    // cours, dont la cible est désignée par un INDEX de la liste. Les changements
    // survenus entre-temps sont appliqués ensuite.
    class Pause
    {
    public:
        explicit Pause(ExplorerSync* sync) : m_sync(sync) { if (m_sync) ++m_sync->m_paused; }
        ~Pause() { if (m_sync) --m_sync->m_paused; }
        Pause(const Pause&)            = delete;
        Pause& operator=(const Pause&) = delete;
    private:
        ExplorerSync* m_sync;
    };

private:
    void OnFileSystemEvent(wxFileSystemWatcherEvent& evt);
    void OnTimer(wxTimerEvent& evt);
    void Schedule();
    void Flush();

    // Parcourt les noeuds visibles sous `item` et relit ceux qui sont à relire.
    void VisitChildren(const wxTreeItemId& item, bool isRoot);
    void SyncSubfolders(const wxTreeItemId& item);
    void UpdateExpander(const wxTreeItemId& item);

    // Dossiers visibles, clé -> chemin.
    void CollectVisible(const wxTreeItemId& item, std::map<wxString, wxString>& out) const;
    std::map<wxString, wxString> VisibleFolders() const;
    void SyncWatches();

    wxGenericDirCtrl*     m_dirCtrl;
    wxTreeCtrl*           m_tree;
    std::function<void()> m_refreshFiles;

    std::map<wxString, std::unique_ptr<wxFileSystemWatcher>> m_watchers;   // par clé de dossier
    std::set<wxString> m_stale;      // surveillances interrompues, à refaire

    std::set<wxString> m_dirty;      // dossiers dont le contenu a changé
    std::set<wxString> m_touched;    // entrées modifiées : leur « + » est à revoir
    bool               m_allDirty = false;

    wxTimer    m_timer;
    wxLongLong m_firstPending = 0;   // date de la plus ancienne demande en attente, 0 = aucune
    int        m_paused = 0;
};
