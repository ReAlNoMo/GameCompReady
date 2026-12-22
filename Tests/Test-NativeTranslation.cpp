#include "../Native/Full/Translation.h"
#include <cassert>
int main() {
 assert(translation::text(L"Already running", false)==L"Läuft bereits");
 assert(translation::text(L"Läuft bereits", true)==L"Already running");
 assert(translation::text(L"Profil gespeichert", true)==L"Profile saved");
 assert(translation::text(L"Bereit", true)==L"Ready");
 assert(translation::text(L"Waiting for Discord window", false)==L"Warte auf Discord-Fenster");
 assert(translation::text(L"Discord window check unavailable; CS2 not started", false)==L"Discord-Fensterprüfung nicht verfügbar; CS2 wurde nicht gestartet");
 assert(translation::text(L"Discord-Fenster nicht bereit; CS2 wurde nicht gestartet", true)==L"Discord window not ready; CS2 not started");
 assert(translation::text(L"Discord window ready", false)==L"Discord-Fenster bereit");
 assert(translation::text(L"Installierte Programme werden gesucht …", true)==L"Searching for installed applications …");
 assert(translation::text(L"Mehrere Steam-Konten gefunden. Melde dich im gewünschten Konto an und starte CS2 einmal.", true)==L"Multiple Steam accounts found. Sign in to the intended account and launch CS2 once.");
 assert(translation::text(L"Unbekannter Text", true)==L"Unbekannter Text");
}
