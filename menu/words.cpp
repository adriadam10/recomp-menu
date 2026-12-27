#include "words.h"

#include <cstdio>
#include <ctime>
#include <string_view>
#include <unordered_map>

namespace rmenu {
namespace {

const Phrase kOwn[] = {
    {"Play", "Jugar", "Jouer", "Spielen", "Gioca"},
    {"Resume", "Seguir jugando", "Reprendre", "Weiterspielen", "Riprendi"},
    {"Paused", "En pausa", "En pause", "Pause", "In pausa"},
    {"Settings", "Ajustes", "Réglages", "Einstellungen", "Impostazioni"},
    {"Saves", "Partidas", "Sauvegardes", "Spielstände", "Salvataggi"},
    {"Game files", "Archivos del juego", "Fichiers du jeu", "Spieldateien", "File del gioco"},
    {"Quit", "Salir", "Quitter", "Beenden", "Esci"},
    {"Back", "Volver", "Retour", "Zurück", "Indietro"},
    {"Cancel", "Cancelar", "Annuler", "Abbrechen", "Annulla"},
    {"OK", "Aceptar", "OK", "OK", "OK"},
    {"Are you sure?", "¿Seguro?", "Vous confirmez ?", "Sicher?", "Confermi?"},
    {"On", "Sí", "Oui", "Ein", "Sì"},
    {"Off", "No", "Non", "Aus", "No"},
    {"today", "hoy", "aujourd'hui", "heute", "oggi"},
    {"yesterday", "ayer", "hier", "gestern", "ieri"},
    {"The game is ready", "El juego está listo", "Le jeu est prêt", "Das Spiel ist bereit", "Il gioco è pronto"},
    {"The game is not set up yet", "El juego aún no está preparado", "Le jeu n'est pas encore préparé",
     "Das Spiel ist noch nicht eingerichtet", "Il gioco non è ancora pronto"},
    {"Choose your copy of the game", "Elegir tu copia del juego", "Choisir votre copie du jeu", "Deine Kopie des Spiels wählen",
     "Scegli la tua copia del gioco"},
    {"Choose another copy", "Elegir otra copia", "Choisir une autre copie", "Eine andere Kopie wählen", "Scegli un'altra copia"},
    {"Try again", "Volver a intentarlo", "Réessayer", "Erneut versuchen", "Riprova"},
    {"Set the game up again", "Preparar el juego de nuevo", "Préparer le jeu à nouveau", "Das Spiel neu einrichten",
     "Prepara di nuovo il gioco"},
    {"From the files already copied. Your saves stay as they are.", "Con los archivos ya copiados. Tus partidas no se tocan.",
     "À partir des fichiers déjà copiés. Vos sauvegardes ne changent pas.",
     "Aus den schon kopierten Dateien. Deine Spielstände bleiben erhalten.",
     "Dai file già copiati. I tuoi salvataggi non cambiano."},
    {"You can also drop the file on this window.", "También puedes soltar el archivo en esta ventana.",
     "Vous pouvez aussi déposer le fichier sur cette fenêtre.", "Du kannst die Datei auch auf dieses Fenster ziehen.",
     "Puoi anche trascinare il file su questa finestra."},
    {"Open the folder", "Abrir la carpeta", "Ouvrir le dossier", "Ordner öffnen", "Apri la cartella"},
    {"Open the log folder", "Abrir la carpeta de registros", "Ouvrir le dossier des journaux", "Protokollordner öffnen",
     "Apri la cartella dei log"},
    {"Getting the game ready", "Preparando el juego", "Préparation du jeu", "Das Spiel wird eingerichtet", "Preparazione del gioco"},
    {"A few minutes, only the first time. It is done on your PC, from your copy.",
     "Unos minutos, solo la primera vez. Se hace en tu PC, desde tu copia.",
     "Quelques minutes, seulement la première fois. Tout se fait sur votre PC, à partir de votre copie.",
     "Ein paar Minuten, nur beim ersten Mal. Das geschieht auf deinem PC, aus deiner Kopie.",
     "Qualche minuto, solo la prima volta. Avviene sul tuo PC, dalla tua copia."},
    {"A few minutes, only after an update. Your saves stay as they are.",
     "Unos minutos, solo tras una actualización. Tus partidas no se tocan.",
     "Quelques minutes, seulement après une mise à jour. Vos sauvegardes ne changent pas.",
     "Ein paar Minuten, nur nach einem Update. Deine Spielstände bleiben erhalten.",
     "Qualche minuto, solo dopo un aggiornamento. I tuoi salvataggi non cambiano."},
    {"You can leave it working", "Puedes dejarlo trabajando", "Vous pouvez le laisser travailler", "Du kannst es arbeiten lassen",
     "Puoi lasciarlo lavorare"},
    {"The game could not be set up", "No se ha podido preparar el juego", "Le jeu n'a pas pu être préparé",
     "Das Spiel konnte nicht eingerichtet werden", "Non è stato possibile preparare il gioco"},
    {"Stop getting the game ready?", "¿Dejar de preparar el juego?", "Arrêter la préparation du jeu ?", "Einrichtung abbrechen?",
     "Interrompere la preparazione del gioco?"},
    {"It will have to start from the beginning.", "Habrá que empezar desde el principio.", "Il faudra recommencer depuis le début.",
     "Sie muss dann von vorn beginnen.", "Si dovrà ricominciare da capo."},
    {"Stop", "Parar", "Arrêter", "Abbrechen", "Interrompi"},
    {"Go on", "Seguir", "Continuer", "Weitermachen", "Continua"},
    {"Up one folder", "Subir una carpeta", "Dossier parent", "Übergeordneter Ordner", "Cartella superiore"},
    {"This folder cannot be read", "Esta carpeta no se puede leer", "Ce dossier ne peut pas être lu",
     "Dieser Ordner kann nicht gelesen werden", "Questa cartella non può essere letta"},
    {"Nothing here that can be chosen", "Aquí no hay nada que se pueda elegir", "Rien à choisir ici", "Hier gibt es nichts zur Auswahl",
     "Qui non c'è nulla da scegliere"},
    // the player's mods (mods.h)
    {"Mods", "Mods", "Mods", "Mods", "Mod"},
    {"Order of the mods", "Orden de los mods", "Ordre des mods", "Reihenfolge der Mods", "Ordine delle mod"},
    {"If two mods change the same thing, the one above wins. Choose a mod to move it up.",
     "Si dos mods cambian lo mismo, gana el de más arriba. Elige un mod para subirlo.",
     "Si deux mods changent la même chose, celui du dessus l'emporte. Choisissez un mod pour le monter.",
     "Wenn zwei Mods dasselbe ändern, gewinnt der obere. Wähle eine Mod, um sie nach oben zu schieben.",
     "Se due mod cambiano la stessa cosa, vince quella più in alto. Scegli una mod per spostarla in su."},
    {"There are no mods yet", "Aún no hay mods", "Il n'y a pas encore de mods", "Noch keine Mods vorhanden", "Non ci sono ancora mod"},
    {"Open the mods folder", "Abrir la carpeta de mods", "Ouvrir le dossier des mods", "Mod-Ordner öffnen", "Apri la cartella delle mod"},
    {"Changes are for the next time the game starts.", "Los cambios valen para la próxima vez que se abra el juego.",
     "Les changements s'appliquent au prochain démarrage du jeu.", "Änderungen gelten ab dem nächsten Start des Spiels.",
     "Le modifiche valgono dal prossimo avvio del gioco."},
    {"It could not be saved", "No se ha podido guardar", "L'enregistrement a échoué", "Es konnte nicht gespeichert werden",
     "Non è stato possibile salvare"},
    // a newer version (update_rows.h)
    {"Unpacking", "Descomprimiendo", "Décompression", "Wird entpackt", "Estrazione"},
    {"Update to {}", "Actualizar a la {}", "Mettre à jour vers {}", "Auf {} aktualisieren", "Aggiorna alla {}"},
    {"Downloading {}", "Descargando la {}", "Téléchargement de {}", "{} wird heruntergeladen", "Download della {}"},
    {"Install {}", "Instalar la {}", "Installer {}", "{} installieren", "Installa la {}"},
    {"The program restarts, and may take some minutes to get the game ready again. Your saves stay as they are.",
     "El programa se reinicia, y puede tardar unos minutos en volver a preparar el juego. Tus partidas se quedan como están.",
     "Le programme redémarre et peut prendre quelques minutes pour préparer à nouveau le jeu. Vos sauvegardes restent telles quelles.",
     "Das Programm startet neu und braucht eventuell einige Minuten, um das Spiel wieder vorzubereiten. Deine Spielstände bleiben, wie sie sind.",
     "Il programma si riavvia e può impiegare alcuni minuti per preparare di nuovo il gioco. I tuoi salvataggi restano come sono."},
    {"{} is out", "Ha salido la {}", "{} est sortie", "{} ist da", "È uscita la {}"},
    {"This folder cannot be written to, so it cannot update itself.", "En esta carpeta no se puede escribir, así que no puede actualizarse solo.",
     "Ce dossier n'est pas accessible en écriture : pas de mise à jour automatique.",
     "In diesen Ordner kann nicht geschrieben werden, daher ist kein automatisches Update möglich.",
     "In questa cartella non si può scrivere, quindi non può aggiornarsi da solo."},
    {"It did not work: {}", "No ha funcionado: {}", "Échec : {}", "Es hat nicht geklappt: {}", "Non ha funzionato: {}"},
    {"Check for new versions", "Buscar versiones nuevas", "Rechercher les nouvelles versions", "Nach neuen Versionen suchen", "Cerca nuove versioni"},
    {"At each start, it asks GitHub for the latest version. Nothing else is sent.",
     "En cada inicio pregunta a GitHub por la última versión. No envía nada más.",
     "À chaque démarrage, il demande à GitHub la dernière version. Rien d'autre n'est envoyé.",
     "Bei jedem Start wird GitHub nach der neuesten Version gefragt. Sonst wird nichts gesendet.",
     "A ogni avvio chiede a GitHub l'ultima versione. Non invia altro."},
};

Lang g_lang = Lang::En;
using Table = std::unordered_map<std::string_view, const Phrase *>;

Table &All() {
    static Table t = [] {
        Table own;
        for (const Phrase &p : kOwn) own[p.text[0]] = &p;
        return own;
    }();
    return t;
}

}  // namespace

void AddPhrases(const Phrase *phrases, size_t count) {
    for (size_t i = 0; i < count; i++) All()[phrases[i].text[0]] = &phrases[i];
}

void SetLang(Lang lang) { g_lang = lang; }
Lang CurrentLang() { return g_lang; }

Lang LangFromCode(const std::string &code) {
    const char *const codes[kLangs] = {"en", "es", "fr", "de", "it"};
    for (int i = 0; i < kLangs; i++)
        if (code.compare(0, 2, codes[i]) == 0) return static_cast<Lang>(i);
    return Lang::En;
}

std::string T(const std::string &english) {
    const auto it = All().find(english);
    const char *t = it == All().end() ? nullptr : it->second->text[static_cast<int>(g_lang)];
    return t ? t : english;
}

std::string T(const std::string &english, const std::string &value) {
    std::string s = T(english);
    if (const size_t at = s.find("{}"); at != std::string::npos) s.replace(at, 2, value);
    return s;
}

std::string When(long long time, long long now) {
    const auto local = [](long long t) {
        const std::time_t v = static_cast<std::time_t>(t);
        std::tm out{};
#ifdef _WIN32
        localtime_s(&out, &v);
#else
        localtime_r(&v, &out);
#endif
        return out;
    };
    const std::tm t = local(time), today = local(now);
    std::tm before = today;  // noon the day before: right whatever the clocks do in between
    before.tm_mday--, before.tm_hour = 12, before.tm_isdst = -1;
    std::mktime(&before);
    char clock[16], date[48];
    std::snprintf(clock, sizeof clock, "%d:%02d", t.tm_hour, t.tm_min);
    if (t.tm_year == today.tm_year && t.tm_yday == today.tm_yday) return T("today") + ", " + clock;
    if (t.tm_year == before.tm_year && t.tm_yday == before.tm_yday) return T("yesterday") + ", " + clock;
    std::snprintf(date, sizeof date, "%02d/%02d/%d, ", t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
    return std::string(date) + clock;
}

}  // namespace rmenu
