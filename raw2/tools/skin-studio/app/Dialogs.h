#pragma once
// Fenêtres système d'ouverture et d'enregistrement de fichiers (ABRASION Skin Studio).
// Chemins en UTF-8 ; chaîne vide si l'utilisateur annule.
#include <string>

namespace skinstudio {

enum class Kind { Skin, Media };
std::string openFileDialog(void* window, Kind kind);
std::string saveFileDialog(void* window, const std::string& suggestedName);

} // namespace skinstudio
