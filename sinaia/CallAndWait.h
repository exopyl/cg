#pragma once

// Appel execute par un autre thread, resultat attendu ici -- sans wxWidgets, pour
// etre teste dans TU.

#include <cstdint>
#include <exception>
#include <functional>
#include <future>
#include <map>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace sinaia {

// Donne a `prom` le resultat de `fn`, ou son exception.
template <typename R, typename Fn>
void Fulfil(std::promise<R>& prom, Fn& fn)
{
    try
    {
        if constexpr (std::is_void_v<R>)
        {
            fn();
            prom.set_value();
        }
        else
            prom.set_value(fn());
    }
    catch (...)
    {
        prom.set_exception(std::current_exception());
    }
}

// `post` confie une tache sans argument au thread qui l'executera ; `fn` y est
// appelee. Rend son resultat. Une exception de `fn` est relancee chez l'APPELANT :
// perdue, elle le laisserait attendre sans fin.
template <typename Post, typename Fn>
auto CallAndWait(Post&& post, Fn&& fn) -> decltype(fn())
{
    using R = decltype(fn());
    std::promise<R> prom;
    auto fut = prom.get_future();
    post([&prom, &fn]() { Fulfil(prom, fn); });
    return fut.get();
}

// CallAndWait que le thread executant peut INTERROMPRE. Un thread qui en attend un
// autre (join) ne traite plus ses taches : il appelle Close() d'abord, sans quoi
// l'appelant attend une tache que personne n'executera.
//
// Close() s'appelle sur le thread qui execute les taches, hors de toute tache. Les
// appels en attente et les suivants levent CallGate::Closed ; une tache deja postee ne
// fait plus rien, donc ne touche plus aux objets que `fn` designe. L'objet doit
// survivre aux taches postees.
class CallGate
{
public:
    struct Closed : std::runtime_error
    {
        Closed() : std::runtime_error("application is closing") {}
    };

    template <typename Post, typename Fn>
    auto Call(Post&& post, Fn&& fn) -> decltype(fn())
    {
        using R = decltype(fn());
        // Partage : l'appelant peut repartir avant la fin de set_value / set_exception.
        const auto prom = std::make_shared<std::promise<R>>();
        auto fut = prom->get_future();

        std::uint64_t id = 0;
        {
            const std::lock_guard<std::mutex> lock(m_mutex);
            if (m_closed)
                throw Closed();
            id = m_next++;
            m_waiting[id] = { [prom, &fn]() { Fulfil(*prom, fn); },
                              [prom]() { prom->set_exception(std::make_exception_ptr(Closed())); } };
        }
        post([this, id]() { Run(id); });
        return fut.get();
    }

    void Open()
    {
        const std::lock_guard<std::mutex> lock(m_mutex);
        m_closed = false;
    }

    void Close()
    {
        std::map<std::uint64_t, Waiting> waiting;
        {
            const std::lock_guard<std::mutex> lock(m_mutex);
            m_closed = true;
            waiting.swap(m_waiting);
        }
        for (auto& entry : waiting)
            entry.second.cancel();
    }

private:
    struct Waiting
    {
        std::function<void()> run;
        std::function<void()> cancel;
    };

    void Run(std::uint64_t id)
    {
        Waiting call;
        {
            const std::lock_guard<std::mutex> lock(m_mutex);
            const auto it = m_waiting.find(id);
            if (it == m_waiting.end())
                return;
            call = std::move(it->second);
            m_waiting.erase(it);
        }
        call.run();
    }

    std::mutex                       m_mutex;
    std::map<std::uint64_t, Waiting> m_waiting;
    std::uint64_t                    m_next   = 0;
    bool                             m_closed = false;
};

} // namespace sinaia
