#pragma once

// Appel execute par un autre thread, resultat attendu ici -- sans wxWidgets, pour
// etre teste dans TU.

#include <exception>
#include <future>
#include <type_traits>

namespace sinaia {

// `post` confie une tache sans argument au thread qui l'executera ; `fn` y est
// appelee. Rend son resultat. Une exception de `fn` est relancee chez l'APPELANT :
// perdue, elle le laisserait attendre sans fin.
template <typename Post, typename Fn>
auto CallAndWait(Post&& post, Fn&& fn) -> decltype(fn())
{
    using R = decltype(fn());
    std::promise<R> prom;
    auto fut = prom.get_future();
    post([&prom, &fn]() {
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
    });
    return fut.get();
}

} // namespace sinaia
