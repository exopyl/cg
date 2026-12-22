#pragma once

// Vignettes du panneau "Files" : un fil de fond qui les cherche dans le cache
// disque, ou les fait produire par sinaia_thumbnailer, un processus à la fois.
//
// Un fichier en cours d'écriture attend (WriteGate, ThumbnailRules.h), et son état
// est relevé avant ET après la génération : s'il a changé, l'image est jetée et la
// demande repart. Un échec n'est retenu que pour l'état du fichier qui l'a causé.
//
// Toutes les méthodes publiques s'appellent sur le fil de l'interface, et aucune
// n'attend le fil de fond, sauf le destructeur, qui tue le processus en cours.

#include <wx/event.h>
#include <wx/string.h>

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "ThumbnailRules.h"

class ThumbnailService : public wxEvtHandler
{
public:
    // Pixels RGBA8, kThumbnailSize de côté.
    using Pixels  = std::vector<unsigned char>;
    // Appelé sur le fil de l'interface. `pixels` nul : la vignette demandée
    // explicitement n'a pas pu être produite.
    using OnReady = std::function<void(const wxString& path, const Pixels* pixels)>;

    explicit ThumbnailService(OnReady onReady);
    ~ThumbnailService() override;

    // Fichiers affichés. Ceux qui n'y sont plus sont abandonnés, génération en
    // cours comprise ; les autres sont vérifiés, et livrés s'ils ont changé.
    void SetFiles(const std::vector<std::string>& paths);

    // Fichiers visibles à l'écran : leurs vignettes sont générées en premier.
    void SetVisible(std::set<std::string> paths);

    // Oublie ce qui a été livré : l'affichage a été vidé.
    void ForgetDelivered();
    // Donne une nouvelle chance aux fichiers en échec (F5).
    void ForgetFailures();

    // Génère même un fichier exclu de la génération automatique.
    void Generate(const std::string& path, const std::string& openScadDirectory);

    void ClearCache();

private:
    struct Job
    {
        std::string       path;                 // UTF-8
        bool              lookedUp = false;     // cache déjà consulté : reste à générer
        bool              forced   = false;
        std::string       openScadDirectory;
        sinaia::WriteGate gate;
        std::int64_t      dueMs    = 0;
    };

    void Run();
    // Vrai si la demande est à reprendre à `job.dueMs`.
    bool Process(Job& job);
    bool RunThumbnailer(const Job& job, Pixels& pixels);
    void Deliver(const std::string& path, const std::string& key, std::shared_ptr<Pixels> pixels);
    void PruneCache() const;
    std::string CacheFile(const std::string& key) const;

    OnReady     m_onReady;
    std::string m_cacheDirectory;     // UTF-8
    std::string m_thumbnailer;        // UTF-8

    std::mutex                         m_mutex;      // protège tout ce qui suit
    std::condition_variable            m_wake;
    std::list<Job>                     m_jobs;
    std::set<std::string>              m_files;      // affichés
    std::set<std::string>              m_visible;    // sous-ensemble à l'écran
    std::map<std::string, std::string> m_delivered;  // chemin -> clé affichée
    std::set<std::string>              m_failed;     // clés
    std::string                        m_current;    // chemin en cours de traitement
    bool                               m_stop = false;

    std::atomic<bool> m_cancelCurrent { false };
    std::thread       m_thread;       // en dernier : démarre une fois le reste construit
};
