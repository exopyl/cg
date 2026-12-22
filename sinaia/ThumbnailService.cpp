#include "ThumbnailService.h"

#ifdef _WIN32
#include <wx/msw/wrapwin.h>
#endif

#include <wx/filename.h>
#include <wx/image.h>
#include <wx/log.h>
#include <wx/stdpaths.h>

#include <algorithm>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <utility>

#include "../src/cgmesh/external_process.h"

namespace fs = std::filesystem;

namespace {

constexpr std::uintmax_t kCacheMaxBytes = 200ull << 20;
constexpr std::size_t    kPixelBytes    = std::size_t(sinaia::kThumbnailSize) * sinaia::kThumbnailSize * 4;

std::int64_t NowMs()
{
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

// État d'un fichier, ou rien s'il n'existe pas.
std::optional<sinaia::FileStamp> StampOf(const fs::path& path)
{
#ifdef _WIN32
    WIN32_FILE_ATTRIBUTE_DATA d;
    if (!::GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &d)
        || (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        return std::nullopt;
    const auto join = [](DWORD high, DWORD low) { return (std::uint64_t(high) << 32) | low; };
    sinaia::FileStamp s;
    s.size = join(d.nFileSizeHigh, d.nFileSizeLow);
    // FILETIME : unités de 100 ns depuis 1601.
    s.modifiedMs = std::int64_t(join(d.ftLastWriteTime.dwHighDateTime, d.ftLastWriteTime.dwLowDateTime) / 10000)
                 - 11644473600000ll;
    return s;
#else
    std::error_code ec;
    sinaia::FileStamp s;
    s.size = fs::file_size(path, ec);
    if (ec)
        return std::nullopt;
    const auto age = fs::file_time_type::clock::now() - fs::last_write_time(path, ec);
    s.modifiedMs = NowMs() - std::chrono::duration_cast<std::chrono::milliseconds>(age).count();
    return s;
#endif
}

// Un programme a-t-il ce fichier ouvert en écriture ? Hors Windows, inconnu : faux,
// seule la stabilité décide.
bool IsOpenForWriting(const fs::path& path)
{
#ifdef _WIN32
    // Refuser le partage en écriture fait échouer l'ouverture s'il y a un écrivain.
    const HANDLE h = ::CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
                                   nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return ::GetLastError() == ERROR_SHARING_VIOLATION;
    ::CloseHandle(h);
#else
    (void)path;
#endif
    return false;
}

fs::path CompanionOf(const fs::path& path)
{
    const std::string ext = path.extension().u8string();
    const std::string companion = sinaia::CompanionExtension(ext.empty() ? ext : ext.substr(1));
    return companion.empty() ? fs::path() : fs::path(path).replace_extension(companion);
}

// États du modèle puis de son compagnon ; vide si le modèle n'existe pas.
std::vector<sinaia::FileStamp> StampsOf(const fs::path& path)
{
    std::vector<sinaia::FileStamp> stamps;
    if (const auto model = StampOf(path))
    {
        stamps.push_back(*model);
        const fs::path companion = CompanionOf(path);
        if (!companion.empty())
            stamps.push_back(StampOf(companion).value_or(sinaia::FileStamp()));
    }
    return stamps;
}

std::shared_ptr<ThumbnailService::Pixels> ReadCached(const std::string& file)
{
    const wxString name = wxString::FromUTF8(file);
    if (!wxFileName::FileExists(name))
        return nullptr;
    wxLogNull noLog;   // image abîmée : elle sera refaite
    wxImage image;
    if (!image.LoadFile(name, wxBITMAP_TYPE_PNG) || !image.HasAlpha()
        || image.GetWidth() != sinaia::kThumbnailSize || image.GetHeight() != sinaia::kThumbnailSize)
        return nullptr;
    auto pixels = std::make_shared<ThumbnailService::Pixels>(kPixelBytes);
    for (std::size_t i = 0; i < kPixelBytes / 4; ++i)
    {
        std::memcpy(pixels->data() + 4 * i, image.GetData() + 3 * i, 3);
        (*pixels)[4 * i + 3] = image.GetAlpha()[i];
    }
    return pixels;
}

void WriteCached(const std::string& file, const ThumbnailService::Pixels& pixels)
{
    const fs::path target = fs::u8path(file);
    std::error_code ec;
    fs::create_directories(target.parent_path(), ec);

    wxImage image(sinaia::kThumbnailSize, sinaia::kThumbnailSize, false);
    image.InitAlpha();
    for (std::size_t i = 0; i < kPixelBytes / 4; ++i)
    {
        std::memcpy(image.GetData() + 3 * i, pixels.data() + 4 * i, 3);
        image.GetAlpha()[i] = pixels[4 * i + 3];
    }
    // Nom provisoire puis renommage : jamais de PNG à moitié écrit dans le cache.
    const fs::path partial = fs::u8path(file + ".tmp");
    wxLogNull noLog;   // cache indisponible : la vignette sera refaite une autre fois
    if (image.SaveFile(wxString::FromUTF8(partial.u8string()), wxBITMAP_TYPE_PNG))
        fs::rename(partial, target, ec);
    if (ec)
        fs::remove(partial, ec);
}

// Fichiers du cache, et eux seuls : <2 caractères>/<nom>.png ou .tmp.
struct CacheEntry { fs::path path; std::uintmax_t size; fs::file_time_type modified; };
std::vector<CacheEntry> CacheEntries(const fs::path& root)
{
    std::vector<CacheEntry> entries;
    std::error_code ec;
    for (fs::directory_iterator dir(root, ec), end; !ec && dir != end; dir.increment(ec))
    {
        std::error_code sub;
        if (dir->path().filename().u8string().size() != 2 || !dir->is_directory(sub))
            continue;
        for (fs::directory_iterator file(dir->path(), sub); !sub && file != end; file.increment(sub))
        {
            const fs::path ext = file->path().extension();
            std::error_code e1, e2;
            if (ext == ".png" || ext == ".tmp")
                entries.push_back({ file->path(), file->file_size(e1), file->last_write_time(e2) });
        }
    }
    return entries;
}

} // namespace

ThumbnailService::ThumbnailService(OnReady onReady)
    : m_onReady(std::move(onReady))
{
    const wxStandardPaths& paths = wxStandardPaths::Get();
    m_cacheDirectory = (paths.GetUserLocalDataDir() + wxFILE_SEP_PATH + wxT("thumbnails")).utf8_string();
    wxFileName exe(paths.GetExecutablePath());
    exe.SetName(wxT("sinaia_thumbnailer"));
    m_thumbnailer = exe.GetFullPath().utf8_string();
    m_thread = std::thread([this]() { Run(); });
}

ThumbnailService::~ThumbnailService()
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_stop = true;
        m_cancelCurrent = true;
    }
    m_wake.notify_all();
    m_thread.join();
}

void ThumbnailService::SetFiles(const std::vector<std::string>& paths)
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_files = std::set<std::string>(paths.begin(), paths.end());
        m_jobs.remove_if([this](const Job& j) { return m_files.count(j.path) == 0; });
        for (auto it = m_delivered.begin(); it != m_delivered.end();)
            it = m_files.count(it->first) == 0 ? m_delivered.erase(it) : std::next(it);
        if (!m_current.empty() && m_files.count(m_current) == 0)
            m_cancelCurrent = true;

        std::map<std::string, Job*> pending;
        for (Job& j : m_jobs)
            pending.emplace(j.path, &j);
        const std::int64_t now = NowMs();
        for (const std::string& path : paths)
        {
            const auto it = pending.find(path);
            if (it != pending.end())
            {
                // Déjà en attente de fin d'écriture : un signe d'activité la rapproche.
                it->second->dueMs = std::min(it->second->dueMs, now + sinaia::WriteGate::kStableMs);
                continue;
            }
            Job job;
            job.path = path;
            m_jobs.push_back(std::move(job));
        }
    }
    m_wake.notify_all();
}

void ThumbnailService::SetVisible(std::set<std::string> paths)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_visible = std::move(paths);   // lu au choix de la demande suivante
}

void ThumbnailService::ForgetDelivered()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_delivered.clear();
}

void ThumbnailService::ForgetFailures()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_failed.clear();
}

void ThumbnailService::Generate(const std::string& path, const std::string& openScadDirectory)
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_jobs.remove_if([&path](const Job& j) { return j.path == path; });
        Job job;
        job.path = path;
        job.forced = true;
        job.openScadDirectory = openScadDirectory;
        m_jobs.push_front(std::move(job));
        m_failed.clear();
    }
    m_wake.notify_all();
}

void ThumbnailService::ClearCache()
{
    std::error_code ec;
    for (const CacheEntry& entry : CacheEntries(fs::u8path(m_cacheDirectory)))
        fs::remove(entry.path, ec);
}

std::string ThumbnailService::CacheFile(const std::string& key) const
{
    return (fs::u8path(m_cacheDirectory) / key.substr(0, 2) / (key + ".png")).u8string();
}

void ThumbnailService::PruneCache() const
{
    std::vector<CacheEntry> entries = CacheEntries(fs::u8path(m_cacheDirectory));
    std::uintmax_t total = 0;
    for (const CacheEntry& e : entries)
        total += e.size;
    std::sort(entries.begin(), entries.end(),
              [](const CacheEntry& a, const CacheEntry& b) { return a.modified < b.modified; });
    std::error_code ec;
    for (const CacheEntry& e : entries)
    {
        if (total <= kCacheMaxBytes)
            break;
        if (fs::remove(e.path, ec))
            total -= e.size;
    }
}

void ThumbnailService::Run()
{
    PruneCache();

    std::unique_lock<std::mutex> lock(m_mutex);
    while (!m_stop)
    {
        // Une demande explicite d'abord, puis les consultations du cache, rapides,
        // puis les générations, fichiers visibles en tête ; dans l'ordre d'arrivée à
        // rang égal.
        const std::int64_t now = NowMs();
        const auto rank = [this](const Job& j) {
            return j.forced ? 0 : !j.lookedUp ? 1 : m_visible.count(j.path) > 0 ? 2 : 3;
        };
        auto next = m_jobs.end();
        std::int64_t earliest = 0;
        for (auto it = m_jobs.begin(); it != m_jobs.end(); ++it)
        {
            if (it->dueMs > now)
                earliest = earliest == 0 ? it->dueMs : std::min(earliest, it->dueMs);
            else if (next == m_jobs.end() || rank(*it) < rank(*next))
                next = it;
        }
        if (next == m_jobs.end())
        {
            if (earliest == 0)
                m_wake.wait(lock);
            else
                m_wake.wait_for(lock, std::chrono::milliseconds(earliest - now));
            continue;
        }

        Job job = std::move(*next);
        m_jobs.erase(next);
        m_current = job.path;
        m_cancelCurrent = false;
        lock.unlock();

        bool again = false;
        try
        {
            again = Process(job);
        }
        catch (const std::exception&)
        {
            // Chemin ou mémoire : ce fichier garde son icône, les autres continuent.
        }

        lock.lock();
        m_current.clear();
        const bool requested = std::any_of(m_jobs.begin(), m_jobs.end(),
                                           [&job](const Job& j) { return j.path == job.path; });
        if (again && !requested && m_files.count(job.path) > 0)
            m_jobs.push_back(std::move(job));
    }
}

bool ThumbnailService::Process(Job& job)
{
    const fs::path path = fs::u8path(job.path);
    const std::vector<sinaia::FileStamp> stamps = StampsOf(path);
    if (stamps.empty())
        return false;   // disparu : la liste va suivre
    const std::string key = sinaia::ThumbnailKey(job.path, stamps);

    if (!job.lookedUp)
    {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            const auto it = m_delivered.find(job.path);
            if (!job.forced && ((it != m_delivered.end() && it->second == key) || m_failed.count(key) > 0))
                return false;
        }
        if (auto cached = ReadCached(CacheFile(key)))
        {
            Deliver(job.path, key, std::move(cached));
            return false;
        }
        const std::string ext = path.extension().u8string();
        if (!job.forced && !sinaia::IsAutomaticThumbnail(ext.empty() ? ext : ext.substr(1), stamps[0].size))
            return false;
        job.lookedUp = true;
        if (!job.forced)
            return true;
    }

    // Prêt quand le modèle ET son compagnon le sont.
    sinaia::FileStamp state = stamps[0];
    const fs::path companion = CompanionOf(path);
    if (stamps.size() > 1)
    {
        state.size += stamps[1].size;
        state.modifiedMs = std::max(state.modifiedMs, stamps[1].modifiedMs);
    }
    const bool writing = IsOpenForWriting(path) || (!companion.empty() && IsOpenForWriting(companion));
    if (const std::int64_t delay = job.gate.Observe(state, writing, NowMs()))
    {
        job.dueMs = NowMs() + delay;
        return true;
    }

    auto pixels = std::make_shared<Pixels>();
    const bool ok = RunThumbnailer(job, *pixels);
    if (m_cancelCurrent)
        return false;
    if (StampsOf(path) != stamps)
    {
        // Modifié pendant la génération : l'image décrit un état intermédiaire.
        job.lookedUp = false;
        job.gate = sinaia::WriteGate();
        job.dueMs = NowMs() + sinaia::WriteGate::kStableMs;
        return true;
    }
    if (!ok)
    {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_failed.insert(key);
        }
        if (job.forced)
            Deliver(job.path, key, nullptr);
        return false;
    }
    WriteCached(CacheFile(key), *pixels);
    Deliver(job.path, key, std::move(pixels));
    return false;
}

bool ThumbnailService::RunThumbnailer(const Job& job, Pixels& pixels)
{
    const cgmesh::process::TemporaryDirectory temporary("sinaia-thumbnail");
    const fs::path output = temporary.path() / "image.rgba";

    cgmesh::process::ProcessRequest request;
    request.executable = fs::u8path(m_thumbnailer);
    request.arguments = { job.path, output.u8string(), std::to_string(sinaia::kThumbnailSize) };
    if (!job.openScadDirectory.empty())
        request.arguments.push_back(job.openScadDirectory);
    request.timeout = job.forced ? std::chrono::minutes(10) : std::chrono::minutes(1);
    request.shouldCancel = [this]() { return m_cancelCurrent.load(); };
    request.pollInterval = std::chrono::milliseconds(10);

    const cgmesh::process::ProcessResult result = cgmesh::process::RunProcess(request);
    if (result.outcome != cgmesh::process::ProcessOutcome::Exited || result.exitCode != 0)
        return false;
    pixels.resize(kPixelBytes);
    std::ifstream in(output, std::ios::binary);
    in.read(reinterpret_cast<char*>(pixels.data()), static_cast<std::streamsize>(kPixelBytes));
    return in.gcount() == static_cast<std::streamsize>(kPixelBytes);
}

void ThumbnailService::Deliver(const std::string& path, const std::string& key, std::shared_ptr<Pixels> pixels)
{
    CallAfter([this, path, key, pixels = std::move(pixels)]() {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_files.count(path) == 0)
                return;   // dossier quitté entre-temps
            if (pixels)
                m_delivered[path] = key;
        }
        m_onReady(wxString::FromUTF8(path), pixels.get());
    });
}
