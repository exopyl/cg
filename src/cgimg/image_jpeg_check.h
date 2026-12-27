#pragma once

#include <cstddef>

namespace cgjpeg {

// Raison pour laquelle un JPEG n'est pas entier, d'apres ses seuls marqueurs, ou
// nullptr : fin de fichier avant le marqueur de fin, marqueurs de reprise absents ou
// dans le desordre. Le decodeur rend pourtant une image. Donnees alterees entre deux
// marqueurs : non vues.
const char* incomplete (const unsigned char* data, size_t size);

} // namespace cgjpeg
