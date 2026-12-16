#pragma once

// Plateforme des references au bit de la voie .grammar du temple dorique (table
// figee, documents figes) : MSVC x64 optimise, flottants /fp:precise, sans
// clang-cl ni ARM64EC (qui definit aussi _M_X64). NDEBUG admet Release (/O2),
// RelWithDebInfo (/O2) et MinSizeRel (/O1) ; la table est relevee sous Release.
// Le choix a l'execution des chemins FMA3 de l'UCRT n'est pas garde (Dt-44).
// Registre : src/cgarchi/docs/temple_grammar_implementation.md, C-116, C-122.

namespace doric_temple_frozen
{

#if defined (_MSC_VER) && defined (_M_X64) && defined (NDEBUG) && !defined (__clang__) && !defined (_M_ARM64EC) && \
	!defined (_M_FP_FAST) && !defined (_M_FP_CONTRACT)
constexpr bool kFrozenPlatform = true;
#else
constexpr bool kFrozenPlatform = false;
#endif

constexpr const char *kFrozenSkip = "empreintes figees sous MSVC Release x64 seulement (C-116, C-122)";

} // namespace doric_temple_frozen
