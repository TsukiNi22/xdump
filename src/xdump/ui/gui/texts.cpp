/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author TsukiNi

File Name:
##  @file texts.cpp

File Description:
##  Table of the texts of the window
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/ui/gui/texts.hpp"

struct Line {
    const char* key;
    const char* en;
    const char* fr;
};

static constexpr Line LINES[] = {
    /* window */
    {"page.modules", "Modules", "Modules"},
    {"page.editor", "Editor", "Éditeur"},
    {"page.sync", "Sync", "Synchro"},
    {"profile.open", "Open profile…", "Ouvrir un profil…"},
    {"profile.none", "No profile opened", "Aucun profil ouvert"},
    {"restart", "The language applies at the next start", "La langue s'applique au prochain démarrage"},
    {"busy.close", "A task is running: wait for its end", "Une tâche est en cours : attendez sa fin"},
    {"task.failed", "Failed", "Échec"},
    {"log", "Output", "Sortie"},
    /* modules */
    {"module", "Module", "Module"},
    {"category", "Category", "Catégorie"},
    {"state", "State", "État"},
    {"applied", "Applied", "Appliqué"},
    {"marks", "Marks", "Marques"},
    {"yes", "yes", "oui"},
    {"optional", "optional", "optionnel"},
    {"state.set", "set", "en place"},
    {"state.partly", "partly", "en partie"},
    {"state.absent", "absent", "absent"},
    {"state.skipped", "skipped", "ignoré"},
    {"state.unknown", "unknown", "inconnu"},
    {"selection", "Tick modules to act on them; none ticked: apply takes the usual ones, revert all that is applied",
        "Cochez des modules pour agir dessus ; aucun coché : appliquer prend les habituels, annuler tout ce qui est appliqué"},
    {"apply", "Apply…", "Appliquer…"},
    {"revert", "Revert…", "Annuler…"},
    {"refresh", "Refresh", "Actualiser"},
    {"approve", "Approve profile…", "Approuver le profil…"},
    {"trusted", "Profile approved", "Profil approuvé"},
    {"untrusted", "Profile not approved: nothing runs before", "Profil non approuvé : rien ne s'exécute avant"},
    {"approve.title", "Approve the profile", "Approuver le profil"},
    {"approve.intro", "A profile can run anything: approve it like you would a program. It runs:",
        "Un profil peut tout exécuter : approuvez-le comme un programme. Il exécute :"},
    {"approve.accept", "Approve", "Approuver"},
    {"plan.apply", "Apply plan", "Plan d'application"},
    {"plan.revert", "Revert plan", "Plan d'annulation"},
    {"plan.intro", "{n} steps. Read them before going on.", "{n} étapes. Lisez-les avant de continuer."},
    {"plan.root", "Some steps run as root.", "Des étapes s'exécutent en root."},
    {"plan.risk", "Risky change: a mistake can stop the computer from starting or lock you out.",
        "Changement risqué : une erreur peut empêcher l'ordinateur de démarrer ou vous bloquer dehors."},
    {"plan.nothing", "Nothing to do", "Rien à faire"},
    {"plan.go.apply", "Apply", "Appliquer"},
    {"plan.go.revert", "Revert", "Annuler"},
    {"confirm.title", "Confirm", "Confirmer"},
    {"confirm.host", "Type the name of this computer ({host}) to go on", "Tapez le nom de cet ordinateur ({host}) pour continuer"},
    {"confirm.wrong", "Not confirmed: nothing done", "Non confirmé : rien fait"},
    {"run.done", "{done} done, {failed} failed, {skipped} skipped", "{done} faites, {failed} échouées, {skipped} ignorées"},
    {"run.refused", "The password was not given: stopped there", "Mot de passe non donné : arrêt ici"},
    /* editor */
    {"editor.title", "Title", "Titre"},
    {"editor.description", "Description", "Description"},
    {"editor.category", "Category", "Catégorie"},
    {"editor.needs", "Needs (modules)", "Nécessite (modules)"},
    {"editor.families", "Only on distributions", "Seulement sur les distributions"},
    {"editor.desktops", "Only on desktops", "Seulement sur les bureaux"},
    {"editor.optional", "Only applied when named", "Appliqué seulement s'il est nommé"},
    {"editor.packages", "Packages (one per line)", "Paquets (un par ligne)"},
    {"editor.flatpaks", "Flatpak apps", "Applications flatpak"},
    {"editor.files", "Files", "Fichiers"},
    {"editor.source", "In the profile", "Dans le profil"},
    {"editor.target", "Target", "Destination"},
    {"editor.link", "Link", "Lien"},
    {"editor.addfile", "Add a file…", "Ajouter un fichier…"},
    {"editor.services", "Services", "Services"},
    {"editor.unit", "Unit", "Unité"},
    {"editor.system", "System", "Système"},
    {"editor.addservice", "Add a service", "Ajouter un service"},
    {"editor.delete", "Delete row", "Supprimer la ligne"},
    {"editor.theme", "Theme (GNOME)", "Thème (GNOME)"},
{"editor.colorscheme", "Color scheme", "Jeu de couleurs"},
{"editor.gtk", "Applications", "Applications"},
{"editor.icons", "Icons", "Icônes"},
{"editor.cursor", "Cursor", "Curseur"},
{"editor.unchanged", "Left as it is", "Inchangé"},
{"editor.shortcuts", "Keyboard shortcuts", "Raccourcis clavier"},
{"editor.shortcutname", "Name", "Nom"},
{"editor.binding", "Keys", "Touches"},
{"editor.command", "Command", "Commande"},
{"editor.addshortcut", "Add a shortcut", "Ajouter un raccourci"},
{"editor.settings", "Settings", "Réglages"},
{"editor.schema", "Schema (empty: dconf)", "Schéma (vide : dconf)"},
{"editor.key", "Key", "Clé"},
{"editor.value", "Value", "Valeur"},
{"editor.addsetting", "Add a setting", "Ajouter un réglage"},
{"editor.save", "Save", "Enregistrer"},
    {"editor.new", "New module…", "Nouveau module…"},
    {"editor.remove", "Remove module…", "Retirer le module…"},
    {"editor.name", "Name (lower case, digits, - and _)", "Nom (minuscules, chiffres, - et _)"},
    {"editor.saved", "Saved: the profile must be approved again", "Enregistré : le profil devra être approuvé à nouveau"},
    {"editor.removing", "The module leaves the profile; its folder is kept in the state folder of xdump.",
        "Le module quitte le profil ; son dossier est gardé dans le dossier d'état de xdump."},
    {"editor.applied", "Revert this module before removing it", "Annulez ce module avant de le retirer"},
    /* sync */
    {"sync.none", "No sync", "Pas de synchro"},
    {"sync.folder", "Folder: {path}", "Dossier : {path}"},
    {"sync.git", "Git remote: {remote}", "Dépôt git distant : {remote}"},
    {"sync.gitlocal", "Git repository without remote", "Dépôt git sans distant"},
    {"sync.usefolder", "Use a folder…", "Utiliser un dossier…"},
    {"sync.usegit", "Use a git remote…", "Utiliser un dépôt git…"},
    {"sync.off", "Stop using the folder", "Ne plus utiliser le dossier"},
    {"sync.url", "URL of the remote", "URL du dépôt distant"},
    {"sync.push", "Push…", "Envoyer…"},
    {"sync.pull", "Pull", "Récupérer"},
    {"sync.nothing", "Nothing to sync", "Rien à synchroniser"},
    {"sync.conflict", "Changed on both sides. Which side wins?", "Modifiés des deux côtés. Quel côté gagne ?"},
    {"sync.keep.local", "The profile", "Le profil"},
    {"sync.keep.remote", "The folder", "Le dossier"},
    {"sync.write", "Write these files?", "Écrire ces fichiers ?"},
    {"sync.accept", "Write", "Écrire"},
    {"sync.done", "{n} files synced", "{n} fichiers synchronisés"},
    {"sync.secret", "A secret stops the sync", "Un secret bloque la synchro"},
    {"sync.public", "PUBLIC repository: anyone can read what you push", "Dépôt PUBLIC : tout le monde peut lire ce que vous envoyez"},
    {"sync.private", "Private repository", "Dépôt privé"},
    {"sync.unknown", "Visibility unknown: make sure the repository is not public",
        "Visibilité inconnue : vérifiez que le dépôt n'est pas public"},
    {"sync.outgoing", "{n} commits for {remote}", "{n} commits pour {remote}"},
};

x::design::Texts xdump::gui::make_texts(const x::design::Language language)
{
    x::design::Texts texts(language);

    for (const Line& line: LINES)
        texts.add(line.key, line.en, line.fr);
    return texts;
}
