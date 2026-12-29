// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
// The PAL disc's languages: its letter bytes and the words Native+ draws.
// Every text inside Native+ is in the game's own bytes, one a letter. Texts
// from OpenRAC and the other mods are UTF-8 and are converted as they come in
// (from_utf8), and back for everything OpenRAC draws or logs (to_utf8).
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string>
#include <unordered_map>

namespace words {
// The language byte of the disc: 0 and 1 are English.
enum Language { english=1, french=2, german=3, spanish=4, italian=5 };

// 0x80..0xAF, as OpenRAC's game_text (port/game/common/options_menu.cpp) has
// them; 0 is a byte with no known letter. tools/generate_fonts.py draws the
// same 48.
constexpr unsigned first_letter=0x80,letter_count=48;
constexpr uint16_t letters[letter_count]={
    0xC1,0xC0,0xC2,0xC4,0xE1,0xE0,0xE2,0xE4, 0xC9,0xC8,0xCA,0xCB,0xE9,0xE8,0xEA,0xEB,
    0xCD,0xCC,0xCE,0xCF,0xED,0xEC,0xEE,0xEF, 0xD3,0xD2,0xD4,0xD6,0xF3,0xF2,0xF4,0xF6,
    0xDA,0xD9,0xDB,0xDC,0xFA,0xF9,0xFB,0xFC, 0xD1,0xF1,0xC7,0xE7,0xDF,0,0xA1,0xBF};
constexpr bool accented(unsigned char c){return c>=first_letter&&c<first_letter+letter_count&&letters[c-first_letter];}
constexpr bool printable(unsigned char c){return (c>=32&&c<=126)||accented(c);}
// A letter of a word, not a sign ("¿" and "¡" are signs).
constexpr bool letter(unsigned char c){return (c>='A'&&c<='Z')||(c>='a'&&c<='z')||(accented(c)&&c<0xAD);}
// The plain letter under an accent, which stands at the same height.
constexpr char base_letter(unsigned char c){
    constexpr char vowels[]="AaEeIiOoUu";
    if(c<first_letter||c>=first_letter+letter_count)return char(c);
    if(c<0xA8)return vowels[(c-first_letter)/4];
    return c==0xA8?'N':c==0xA9?'n':c==0xAA?'C':c==0xAB?'c':c==0xAC?'B':'H';
}
constexpr unsigned char lower(unsigned char c){
    return c>='A'&&c<='Z'?static_cast<unsigned char>(c+32):c>=0x80&&c<0xA8&&!(c&4)?static_cast<unsigned char>(c+4):c==0xA8||c==0xAA?static_cast<unsigned char>(c+1):c;
}
constexpr unsigned char upper(unsigned char c){
    return c>='a'&&c<='z'?static_cast<unsigned char>(c-32):c>=0x80&&c<0xA8&&(c&4)?static_cast<unsigned char>(c-4):c==0xA9||c==0xAB?static_cast<unsigned char>(c-1):c;
}
inline std::string lower(std::string s){for(char& c:s)c=char(lower(static_cast<unsigned char>(c)));return s;}
inline std::string upper(std::string s){for(char& c:s)c=char(upper(static_cast<unsigned char>(c)));return s;}

// The length of the UTF-8 character at `i` and its number, or 0 when the bytes
// there are not one.
inline unsigned utf8_at(const std::string& s,size_t i,uint32_t& code){
    const auto byte=[&](size_t k){return k<s.size()?static_cast<unsigned char>(s[k]):0u;};
    const unsigned c=byte(i);
    if(c<0x80){code=c;return 1;}
    const unsigned size=c>=0xC2&&c<=0xDF?2u:(c&0xF0)==0xE0?3u:c>=0xF0&&c<=0xF4?4u:0u;
    if(!size)return 0;
    code=c&(0x7Fu>>size);
    for(unsigned k=1;k<size;++k){if((byte(i+k)&0xC0)!=0x80)return 0;code=(code<<6)|(byte(i+k)&0x3Fu);}
    return size;
}
// UTF-8 as game bytes. What the game has no letter for becomes "?", and
// `complete` false.
inline std::string from_utf8(const std::string& s,bool* complete=nullptr){
    std::string out;
    if(complete)*complete=true;
    for(size_t i=0;i<s.size();){
        uint32_t code=0;const unsigned size=utf8_at(s,i,code);
        i+=size?size:1;
        if(size==1){out+=char(code);continue;}
        const char* plain=nullptr;
        if(size)switch(code){
        case 0xA0:plain=" ";break;
        case 0x2013:case 0x2014:plain="-";break;
        case 0x2018:case 0x2019:plain="'";break;
        case 0x201C:case 0x201D:plain="\"";break;
        case 0x2026:plain="...";break;
        case 0x152:plain="OE";break;
        case 0x153:plain="oe";break;
        default:
            for(unsigned k=0;k<letter_count;++k)if(letters[k]==code){out+=char(first_letter+k);code=0;break;}
            if(!code)continue;
        }
        if(plain){out+=plain;continue;}
        out+='?';if(complete)*complete=false;
    }
    return out;
}
// Game bytes as UTF-8, at most `limit` bytes and never half a letter. Text
// that is UTF-8 already stays as it is.
inline std::string to_utf8(const std::string& s,size_t limit=std::string::npos){
    std::string out;
    for(size_t i=0;i<s.size();){
        uint32_t code=0;const unsigned size=utf8_at(s,i,code);
        std::string next=s.substr(i,size?size:1);
        const auto c=static_cast<unsigned char>(s[i]);
        if(!size&&accented(c)){
            const unsigned n=letters[c-first_letter];
            next={char(0xC0|(n>>6)),char(0x80|(n&0x3F))};
        }
        if(out.size()+next.size()>limit)break;
        out+=next;i+=size?size:1;
    }
    return out;
}

// The words Native+ draws: the English, the PAL text number of the game's own
// words for it (0 for none), and French, German, Spanish and Italian. The
// game's words are used where they can be read; the rest are Native+'s own
// translations.
struct Entry { const char* english; int32_t text; const char* other[4]; };
constexpr Entry table[]={
    // Prompts
    {"Exit",0x0B60,{"Quitter","Beenden","Salir","Esci"}},
    {"Equip",0x0B6C,{"Équiper","Ausrüsten","Equipar","Equipaggia"}},
    {"Select",0x0B86,{"Sélectionner","Auswählen","Seleccionar","Seleziona"}},
    {"Toggle",0x0B5F,{"Changer","Umschalten","Cambiar","Cambia"}},
    {"Back",0,{"Retour","Zurück","Volver","Indietro"}},
    {"Change",0,{"Modifier","Ändern","Cambiar","Modifica"}},
    {"Resume",0,{"Reprendre","Fortsetzen","Continuar","Riprendi"}},
    {"Yes",0,{"Oui","Ja","Sí","Sì"}},
    {"No",0,{"Non","Nein","No","No"}},
    // The pause menu
    {"Weapons",0x0B62,{"Armes","Waffen","Armas","Armi"}},
    {"Gadgets",0x0B63,{"Gadgets","Gadgets","Artilugios","Gadget"}},
    {"Quick Select",0x0B64,{"Sélection rapide","Schnellauswahl","Selección rápida","Selezione rapida"}},
    {"Items",0x0B65,{"Objets","Gegenstände","Objetos","Oggetti"}},
    {"Help",0x0B66,{"Aide","Hilfe","Ayuda","Aiuto"}},
    {"Options",0,{"Options","Optionen","Opciones","Opzioni"}},
    {"Special",0,{"Spécial","Extras","Especial","Speciale"}},
    {"Specials Menu",0,{"Menu spécial","Extras","Menú especial","Menu speciale"}},
    {"Paused",0,{"Pause","Pause","Pausa","Pausa"}},
    // Options
    {"HelpDesk",0x0BA4,{"HelpDesk","HelpDesk","HelpDesk","HelpDesk"}},
    {"Save",0x0BA5,{"Sauvegarder","Speichern","Guardar","Salva"}},
    {"Load",0x0BA6,{"Charger","Laden","Cargar","Carica"}},
    {"Controller",0x0B72,{"Manette","Controller","Mando","Controller"}},
    {"Sound",0x0BA8,{"Son","Sound","Sonido","Audio"}},
    {"Camera",0x0BA9,{"Caméra","Kamera","Cámara","Telecamera"}},
    {"Video",0,{"Vidéo","Video","Vídeo","Video"}},
    {"Subtitles",0x0BAA,{"Sous-titres","Untertitel","Subtítulos","Sottotitoli"}},
    {"Quit Game",0x0BAC,{"Quitter le jeu","Spiel beenden","Salir del juego","Esci dal gioco"}},
    {"Keyb. and Mouse",0,{"Clavier et souris","Tastatur und Maus","Teclado y ratón","Tastiera e mouse"}},
    {"Mods",0,{"Mods","Mods","Mods","Mod"}},
    {"GAME SETTINGS",0,{"RÉGLAGES DU JEU","SPIELEINSTELLUNGEN","AJUSTES DEL JUEGO","IMPOSTAZIONI DI GIOCO"}},
    {"Toggle in-game HelpDesk messages.",0,{
        "Active ou désactive les messages du HelpDesk.",
        "HelpDesk-Meldungen im Spiel ein- oder ausschalten.",
        "Activa o desactiva los mensajes del HelpDesk.",
        "Attiva o disattiva i messaggi dell'HelpDesk."}},
    {"Save your current game progress.",0,{
        "Sauvegarde votre progression.",
        "Speichert deinen Spielstand.",
        "Guarda tu progreso en el juego.",
        "Salva i tuoi progressi nel gioco."}},
    {"Load a saved game.",0,{
        "Charge une partie sauvegardée.",
        "Lädt einen gespeicherten Spielstand.",
        "Carga una partida guardada.",
        "Carica una partita salvata."}},
    {"Configure the controller.",0,{"Configure la manette.","Controller einstellen.","Configura el mando.","Configura il controller."}},
    {"Adjust music and sound settings.",0,{
        "Règle la musique et les effets sonores.",
        "Musik und Soundeffekte einstellen.",
        "Ajusta la música y los efectos de sonido.",
        "Regola la musica e gli effetti sonori."}},
    {"Adjust camera movement and speed.",0,{
        "Règle le mouvement et la vitesse de la caméra.",
        "Bewegung und Geschwindigkeit der Kamera einstellen.",
        "Ajusta el movimiento y la velocidad de la cámara.",
        "Regola il movimento e la velocità della telecamera."}},
    {"Open OpenRAC video settings.",0,{
        "Ouvre les réglages vidéo d'OpenRAC.",
        "Öffnet die Videoeinstellungen von OpenRAC.",
        "Abre los ajustes de vídeo de OpenRAC.",
        "Apre le impostazioni video di OpenRAC."}},
    {"Show the picture without interlacing.",0,{
        "Affiche l'image sans entrelacement.",
        "Bild ohne Zeilensprung anzeigen.",
        "Muestra la imagen sin entrelazado.",
        "Mostra l'immagine senza interlacciamento."}},
    {"Turn the controller's vibration on or off.",0,{
        "Active ou désactive les vibrations de la manette.",
        "Vibration des Controllers ein- oder ausschalten.",
        "Activa o desactiva la vibración del mando.",
        "Attiva o disattiva la vibrazione del controller."}},
    {"Continue without saving",0,{"Continuer sans sauvegarder","Weiter ohne Speichern","Continuar sin guardar","Continua senza salvare"}},
    {"Start on a planet of your choice.",0,{
        "Commence sur la planète de ton choix.",
        "Auf einem Planeten deiner Wahl starten.",
        "Empieza en el planeta que elijas.",
        "Inizia su un pianeta a tua scelta."}},
    {"Change subtitle settings.",0,{
        "Modifie les réglages des sous-titres.",
        "Untertitel einstellen.",
        "Cambia los ajustes de los subtítulos.",
        "Modifica le impostazioni dei sottotitoli."}},
    {"Return to the title screen.",0,{
        "Retourne à l'écran titre.",
        "Zurück zum Titelbildschirm.",
        "Vuelve a la pantalla de título.",
        "Torna alla schermata del titolo."}},
    {"Browse installed mods and Native+ settings.",0,{
        "Parcourt les mods installés et les réglages de Native+.",
        "Installierte Mods und Einstellungen von Native+ ansehen.",
        "Consulta los mods instalados y los ajustes de Native+.",
        "Sfoglia le mod installate e le impostazioni di Native+."}},
    {"Configure appearance and Native+ preferences.",0,{
        "Configure l'apparence et les préférences de Native+.",
        "Aussehen und Einstellungen von Native+ anpassen.",
        "Configura el aspecto y las preferencias de Native+.",
        "Configura l'aspetto e le preferenze di Native+."}},
    {"Open this mod's menu.",0,{
        "Ouvre le menu de ce mod.",
        "Öffnet das Menü dieser Mod.",
        "Abre el menú de este mod.",
        "Apre il menu di questa mod."}},
    {"Configure keyboard and mouse.",0,{
        "Configure le clavier et la souris.",
        "Tastatur und Maus einstellen.",
        "Configura el teclado y el ratón.",
        "Configura tastiera e mouse."}},
    // Camera, Sound, Controller, HelpDesk
    {"Up/Down movement",0x0BF3,{"Mouvement haut/bas","Bewegung auf/ab","Movimiento arriba/abajo","Movimento su/giù"}},
    {"Left/Right movement",0x0BF2,{"Mouvement gauche/droite","Bewegung links/rechts","Movimiento izquierda/derecha","Movimento sinistra/destra"}},
    {"Change camera rotation speed",0x0E3D,{
        "Vitesse de rotation de la caméra",
        "Drehgeschwindigkeit der Kamera",
        "Velocidad de giro de la cámara",
        "Velocità di rotazione telecamera"}},
    {"Normal",0,{"Normal","Normal","Normal","Normale"}},
    {"Reversed",0,{"Inversé","Umgekehrt","Invertido","Invertito"}},
    {"Slow",0,{"Lente","Langsam","Lenta","Lenta"}},
    {"Medium",0,{"Moyenne","Mittel","Media","Media"}},
    {"Fast",0,{"Rapide","Schnell","Rápida","Veloce"}},
    {"Sound effects volume",0x0E34,{
        "Volume des effets sonores",
        "Lautstärke der Soundeffekte",
        "Volumen de efectos de sonido",
        "Volume effetti sonori"}},
    {"Music volume",0x0E35,{"Volume de la musique","Lautstärke der Musik","Volumen de la música","Volume musica"}},
    {"Toggle stereo/mono",0x0E36,{"Stéréo/mono","Stereo/Mono","Estéreo/mono","Stereo/mono"}},
    {"Mono",0x0E37,{"Mono","Mono","Mono","Mono"}},
    {"Stereo",0x0E38,{"Stéréo","Stereo","Estéreo","Stereo"}},
    {"Controls",0,{"Commandes","Steuerung","Controles","Comandi"}},
    {"Vibration",0x0BAB,{"Vibrations","Vibration","Vibración","Vibrazione"}},
    {"Quick Select Pause",0x10FB,{"Pause sélection rapide","Pause bei Schnellauswahl","Pausa en selección rápida","Pausa selezione rapida"}},
    {"Text",0x0BF0,{"Texte","Text","Texto","Testo"}},
    {"Voice",0x0BEF,{"Voix","Stimme","Voz","Voce"}},
    {"On",0x0BD7,{"Activé","An","Sí","Sì"}},
    {"Off",0x0BD8,{"Désactivé","Aus","No","No"}},
    // Native+'s own pages
    {"MENU",0,{"MENU","MENÜ","MENÚ","MENU"}},
    {"Installed mods",0,{"Mods installés","Installierte Mods","Mods instalados","Mod installate"}},
    {"Mod settings",0,{"Réglages du mod","Mod-Einstellungen","Ajustes del mod","Impostazioni della mod"}},
    {"Appearance",0,{"Apparence","Aussehen","Aspecto","Aspetto"}},
    {"Native+ Options",0,{"Options de Native+","Native+-Optionen","Opciones de Native+","Opzioni di Native+"}},
    {"Runtime information",0,{"Informations système","Laufzeitinfos","Información del sistema","Informazioni di sistema"}},
    {"Native+ hub",0,{"Menu de Native+","Native+-Menü","Menú de Native+","Menu di Native+"}},
    {"Back to settings",0,{"Retour aux réglages","Zu den Einstellungen","Volver a los ajustes","Torna alle impostazioni"}},
    {"Back to mods",0,{"Retour aux mods","Zurück zu den Mods","Volver a los mods","Torna alle mod"}},
    {"Back to Options",0,{"Retour aux options","Zurück zu den Optionen","Volver a las opciones","Torna alle opzioni"}},
    {"Back to Native+",0,{"Retour à Native+","Zurück zu Native+","Volver a Native+","Torna a Native+"}},
    {"Previous page",0,{"Page précédente","Vorherige Seite","Página anterior","Pagina precedente"}},
    {"Next page",0,{"Page suivante","Nächste Seite","Página siguiente","Pagina successiva"}},
    {"Browse loaded mods Inspect their settings and version information.",0,{
        "Parcourez les mods chargés, leurs réglages et leur version.",
        "Geladene Mods, ihre Einstellungen und Versionen ansehen.",
        "Consulta los mods cargados, sus ajustes y su versión.",
        "Sfoglia le mod caricate, le loro impostazioni e la versione."}},
    {"Choose your font style and configure the custom menu renderer.",0,{
        "Choisissez la police et configurez l'affichage des menus.",
        "Schriftart wählen und die Menüdarstellung einstellen.",
        "Elige la fuente y configura la presentación de los menús.",
        "Scegli il carattere e configura la grafica dei menu."}},
    {"Configure Native+ sorting, defaults and other preferences.",0,{
        "Réglez le tri, les valeurs par défaut et les autres préférences de Native+.",
        "Sortierung, Standardwerte und weitere Einstellungen von Native+.",
        "Configura el orden, los valores predeterminados y otras preferencias de Native+.",
        "Configura l'ordine, i valori predefiniti e le altre preferenze di Native+."}},
    {"Inspect the active SDK, loaded mod count and renderer availability.",0,{
        "Consultez le SDK actif, le nombre de mods chargés et l'état de l'affichage.",
        "Aktives SDK, Anzahl der Mods und Zustand der Darstellung ansehen.",
        "Consulta el SDK activo, el número de mods cargados y el estado de la presentación.",
        "Consulta l'SDK attivo, il numero di mod caricate e lo stato della grafica."}},
    {"Learn the menu controls and current limitations.",0,{
        "Découvrez les commandes du menu et ses limites actuelles.",
        "Menüsteuerung und aktuelle Einschränkungen kennenlernen.",
        "Conoce los controles del menú y sus límites actuales.",
        "Scopri i comandi del menu e i limiti attuali."}},
    {"Return to the original game Options menu.",0,{
        "Retournez au menu Options du jeu.",
        "Zurück zum Optionsmenü des Spiels.",
        "Vuelve al menú de opciones del juego.",
        "Torna al menu Opzioni del gioco."}},
    {"Enhanced menu",0,{"Menu amélioré","Erweitertes Menü","Menú mejorado","Menu avanzato"}},
    {"loaded mods",0,{"mods chargés","geladene Mods","mods cargados","mod caricate"}},
    {"Page",0,{"Page","Seite","Página","Pagina"}},
    {"Pause menu theme",0,{"Thème du menu pause","Design des Pausenmenüs","Tema del menú de pausa","Tema del menu di pausa"}},
    {"Menu colourway",0,{"Couleurs du menu","Menüfarben","Colores del menú","Colori del menu"}},
    {"Font style",0,{"Style de police","Schriftstil","Estilo de fuente","Stile carattere"}},
    {"Overlay typeface",0,{"Police de l'affichage","Schriftart der Menüs","Fuente de los menús","Carattere dei menu"}},
    {"Visual settings for Native+",0,{
        "Réglages visuels de Native+",
        "Darstellung von Native+",
        "Ajustes visuales de Native+",
        "Impostazioni visive di Native+"}},
    {"Red",0,{"Rouge","Rot","Rojo","Rosso"}},
    {"Green",0,{"Vert","Grün","Verde","Verde"}},
    {"Blue",0,{"Bleu","Blau","Azul","Blu"}},
    {"Classic",0,{"Classique","Klassisch","Clásico","Classico"}},
    {"Violet",0,{"Violet","Violett","Violeta","Viola"}},
    {"Amber",0,{"Ambre","Bernstein","Ámbar","Ambra"}},
    {"Grey",0,{"Gris","Grau","Gris","Grigio"}},
    {"Custom",0,{"Personnalisé","Eigene","Personalizado","Personalizzato"}},
    {"Default",0,{"Par défaut","Standard","Predeterminado","Predefinito"}},
    {"Native",0,{"Du jeu","Vom Spiel","Del juego","Del gioco"}},
    {"Overlay",0,{"Native+","Native+","Native+","Native+"}},
    {"SDK interface",0,{"Interface SDK","SDK-Schnittstelle","Interfaz del SDK","Interfaccia SDK"}},
    {"Loaded mods",0,{"Mods chargés","Geladene Mods","Mods cargados","Mod caricate"}},
    {"Current level",0,{"Niveau actuel","Aktuelles Level","Nivel actual","Livello attuale"}},
    {"unknown",0,{"inconnu","unbekannt","desconocido","sconosciuto"}},
    {"Font preference",0,{"Police choisie","Gewählte Schrift","Fuente elegida","Carattere scelto"}},
    {"Custom renderer",0,{"Affichage Native+","Native+-Darstellung","Presentación de Native+","Grafica di Native+"}},
    {"Available",0,{"Disponible","Verfügbar","Disponible","Disponibile"}},
    {"Unavailable",0,{"Indisponible","Nicht verfügbar","No disponible","Non disponibile"}},
    {"Hub shares a single SDK page",0,{
        "Le menu utilise une seule page SDK",
        "Das Menü nutzt eine einzige SDK-Seite",
        "El menú usa una sola página del SDK",
        "Il menu usa una sola pagina SDK"}},
    {"Read-only session information",0,{
        "Informations en lecture seule",
        "Infos zur Sitzung, nur lesbar",
        "Información de solo lectura",
        "Informazioni di sola lettura"}},
    {"Up / Down: move selection",0,{
        "Haut / Bas : déplacer la sélection",
        "Hoch / Runter: Auswahl bewegen",
        "Arriba / Abajo: mover la selección",
        "Su / Giù: sposta la selezione"}},
    {"Select: open or change a setting",0,{
        "Sélectionner : ouvrir ou modifier",
        "Auswählen: öffnen oder ändern",
        "Seleccionar: abrir o cambiar",
        "Seleziona: apri o modifica"}},
    {"Back: return to the previous page",0,{
        "Retour : page précédente",
        "Zurück: vorherige Seite",
        "Volver: página anterior",
        "Indietro: pagina precedente"}},
    {"Left / Right: change a mod's setting",0,{
        "Gauche / Droite : régler un mod",
        "Links / Rechts: Mod einstellen",
        "Izq. / Der.: cambiar un ajuste de mod",
        "Sinistra / Destra: regola una mod"}},
    {"Other mod settings are read-only",0,{
        "Réglages des mods en lecture seule",
        "Mod-Einstellungen sind nur lesbar",
        "Ajustes de mods de solo lectura",
        "Impostazioni delle mod in sola lettura"}},
    {"Exit hub to return to game Options",0,{
        "Quittez le menu pour revenir au jeu",
        "Menü verlassen für die Spieloptionen",
        "Sal del menú para volver al juego",
        "Esci dal menu per tornare al gioco"}},
    {"Enhanced menu controls",0,{"Commandes du menu","Steuerung des Menüs","Controles del menú","Comandi del menu"}},
    {"Alphabetical list",0,{"Liste alphabétique","Alphabetische Liste","Lista alfabética","Elenco alfabetico"}},
    {"Mark default values",0,{
        "Marquer les valeurs par défaut",
        "Standardwerte markieren",
        "Marcar valores predeterminados",
        "Segna i valori predefiniti"}},
    {"Menu hover sound",0,{
        "Son au survol des menus",
        "Ton beim Überfahren",
        "Sonido al pasar el ratón",
        "Suono al passaggio del mouse"}},
    {"Enable Native+ overlay",0,{
        "Activer l'affichage Native+",
        "Native+-Darstellung aktivieren",
        "Activar los menús de Native+",
        "Attiva i menu di Native+"}},
    {"Replace native pause panels",0,{
        "Remplacer les panneaux du jeu",
        "Spielfenster ersetzen",
        "Reemplazar los paneles del juego",
        "Sostituisci i pannelli del gioco"}},
    {"Reset browser preferences",0,{
        "Réinitialiser les préférences",
        "Einstellungen zurücksetzen",
        "Restablecer preferencias",
        "Ripristina le preferenze"}},
    {"Changes apply to Native+ only",0,{"Ne concerne que Native+","Gilt nur für Native+","Solo afecta a Native+","Riguarda solo Native+"}},
    {"Version",0,{"Version","Version","Versión","Versione"}},
    {"(changes need a restart)",0,{"(redémarrage nécessaire)","(Neustart nötig)","(requiere reiniciar)","(serve un riavvio)"}},
    {"No declared settings",0,{"Aucun réglage déclaré","Keine Einstellungen vorhanden","Sin ajustes declarados","Nessuna impostazione dichiarata"}},
    {"was not changed",0,{"n'a pas été modifié","wurde nicht geändert","no se ha cambiado","non è stata modificata"}},
    {"Settings read-only",0,{"Lecture seule","Nur lesbar","Solo lectura","Sola lettura"}},
    {"Changes need a restart",0,{"Redémarrage nécessaire","Neustart nötig","Requiere reiniciar","Serve un riavvio"}},
    {"Changes apply at once",0,{"Effet immédiat","Gilt sofort","Efecto inmediato","Effetto immediato"}},
    {"default",0,{"par défaut","Standard","predeterminado","predefinito"}},
    {"No other mods loaded",0,{"Aucun autre mod chargé","Keine weiteren Mods geladen","No hay otros mods cargados","Nessun'altra mod caricata"}},
    {"Reset mod browser and font preferences?",0,{
        "Réinitialiser les préférences ?",
        "Einstellungen zurücksetzen?",
        "¿Restablecer las preferencias?",
        "Ripristinare le preferenze?"}},
};
// The words of one language in game bytes, by the English. Empty for English.
using Words=std::unordered_map<std::string,std::string>;
inline Words translations(int language){
    Words out;
    if(language<french||language>italian)return out;
    for(const auto& e:table)out.emplace(e.english,from_utf8(e.other[language-french]));
    return out;
}
inline std::string say(const Words* words,const std::string& english){
    if(!words)return english;
    const auto found=words->find(english);
    return found==words->end()?english:found->second;
}
}
