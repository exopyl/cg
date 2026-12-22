#pragma once

// Règles des vignettes du panneau "Files", sans wxWidgets ni accès disque, pour
// être testées dans TU. ThumbnailService les applique.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "FormatCatalog.h"

namespace sinaia {

// À incrémenter quand le rendu change : invalide tout le cache.
inline constexpr int kThumbnailRenderVersion = 1;
inline constexpr int kThumbnailSize = 256;   // côté des images produites et mises en cache

// Au-delà, ou pour un format lent à importer, la vignette n'est générée que sur
// demande explicite.
inline constexpr std::uint64_t kThumbnailAutoMaxBytes = 100ull << 20;

struct FileStamp
{
    std::uint64_t size = 0;
    std::int64_t  modifiedMs = 0;   // ms depuis 1970, UTC

    bool operator==(const FileStamp& o) const { return size == o.size && modifiedMs == o.modifiedMs; }
    bool operator!=(const FileStamp& o) const { return !(*this == o); }
};

inline bool IsAutomaticThumbnail(const std::string& ext, std::uint64_t bytes)
{
    const std::string e = ToLowerAscii(ext);
    if (IsScadExtension(e) || e == "step" || e == "stp" || e == "iges" || e == "igs")
        return false;
    return bytes <= kThumbnailAutoMaxBytes;
}

// Extension du fichier de même nom dont dépend l'aspect du modèle, ou vide.
inline std::string CompanionExtension(const std::string& ext)
{
    const std::string e = ToLowerAscii(ext);
    if (e == "obj")  return "mtl";
    if (e == "gltf") return "bin";
    return std::string();
}

// Nom du fichier de cache : 32 chiffres hexadécimaux (deux FNV-1a 64 bits) du
// chemin, des états du modèle et de son compagnon, et de la version du rendu.
inline std::string ThumbnailKey(const std::string& path, const std::vector<FileStamp>& stamps)
{
    std::string text = path + '\n' + std::to_string(kThumbnailRenderVersion)
                     + '\n' + std::to_string(kThumbnailSize);
    for (const FileStamp& s : stamps)
        text += '\n' + std::to_string(s.size) + ':' + std::to_string(s.modifiedMs);
    std::uint64_t a = 14695981039346656037ull, b = 0x9E3779B97F4A7C15ull;
    for (const unsigned char c : text)
    {
        a = (a ^ c) * 1099511628211ull;
        b = (b ^ c) * 1099511628211ull;
        b ^= b >> 29;
    }
    char hex[33];
    std::snprintf(hex, sizeof hex, "%016llx%016llx",
                  static_cast<unsigned long long>(a), static_cast<unsigned long long>(b));
    return hex;
}

// Un fichier est-il entièrement écrit ? Windows ne signale pas la fin d'une
// écriture : il est jugé prêt si aucun programme ne l'a ouvert en écriture ET si
// son état ne bouge plus, soit parce que sa date est déjà ancienne, soit parce que
// deux observations espacées d'une seconde concordent.
class WriteGate
{
public:
    static constexpr std::int64_t kSettledMs = 3000;
    static constexpr std::int64_t kStableMs  = 1000;
    static constexpr std::int64_t kMaxDelayMs = 10000;

    // 0 : prêt. Sinon, délai avant la prochaine observation : 1 s, ou tant qu'un
    // programme écrit, 1, 2, 4 s, puis 10 s.
    std::int64_t Observe(const FileStamp& stamp, bool openForWriting, std::int64_t nowMs)
    {
        const bool same = m_seen && stamp == m_last;
        if (!same)
        {
            m_seen = true;
            m_last = stamp;
            m_since = nowMs;
        }
        // Une date dans le futur (horloge d'un serveur) ne prouve rien.
        const bool settled = nowMs - stamp.modifiedMs >= kSettledMs;
        const bool stable  = same && nowMs - m_since >= kStableMs;
        if (!openForWriting && (settled || stable))
            return 0;
        if (!openForWriting)
        {
            m_delayMs = kStableMs;
            return kStableMs;
        }
        const std::int64_t delay = m_delayMs;
        m_delayMs = delay >= 4000 ? kMaxDelayMs : 2 * delay;
        return delay;
    }

private:
    bool         m_seen = false;
    FileStamp    m_last;
    std::int64_t m_since = 0;
    std::int64_t m_delayMs = kStableMs;
};

} // namespace sinaia
