# À vérifier dans la VM

Le but : comparer `ft_ping` avec le vrai `ping` d'inetutils, au caractère près.
Pour chaque test, lancer les deux commandes et comparer la sortie et le code de sortie (`echo $?`).

## Mise en place
- [ ] Installer : `apt install build-essential valgrind inetutils-ping`
- [ ] `ping -V` : noter la version (le sujet demande la 2.0)
- [ ] Tout tester **en root** (le raw socket en a besoin)

## Parsing des arguments
- [ ] `ping '-?'` : copier le texte d'aide exact dans `src/parse.c` (il est provisoire)
- [ ] `ping` : message `missing host operand` et code de sortie (on a mis 64)
- [ ] `ping -x 8.8.8.8` : message `invalid option -- 'x'` et code (on a mis 64)
- [ ] `ping --foo 8.8.8.8` : message `unrecognized option '--foo'` et code (on a mis 64)
- [ ] Ligne `Try ...` : guillemets `'ping --help'` ou `` `ping --help' `` ?
- [ ] Début des messages d'erreur : `ping:` ou le nom du programme lancé ?

## Résolution DNS
- [ ] `ping nexistepas.xyz` : message `unknown host` et code (on a mis 1)

## Socket
- [ ] Lancer `ping 8.8.8.8` sans être root : noter le message d'erreur exact (on a mis `ft_ping: socket: ...`)
- [ ] En root, vérifier que `ft_ping` utilise bien le `SOCK_RAW` (et pas le `SOCK_DGRAM` de secours)

## Envoi
- [ ] Message exact quand l'envoi échoue (on a mis `ft_ping: sending packet: ...`).
      Pour provoquer l'erreur : couper le réseau de la VM pendant que ping tourne

## Affichage
- [ ] Ligne d'en-tête : `PING google.com (x.x.x.x): 56 data bytes`
- [ ] Ligne d'en-tête avec `-v` (elle affiche aussi l'id)
- [ ] Ligne de réponse : `64 bytes from x.x.x.x: icmp_seq=0 ttl=117 time=12.345 ms`
- [ ] Statistiques après Ctrl+C (lignes `---`, perte en %, min/avg/max/stddev)
- [ ] Après Ctrl+C : `^C--- host ping statistics ---` sur la même ligne, ou retour à la ligne avant `---` ?
- [ ] Hôte qui ne répond pas : statistiques avec 100 % de perte et code de sortie

## Rythme d'envoi
- [x] ~~Un tour de boucle durait 2 s quand l'hôte ne répond pas~~ : corrigé, un envoi par seconde
      (`wait_replies` dans `main.c`). Reste une petite dérive de ~10-20 ms par seconde.
- [ ] Comparer avec `ping 10.255.255.1` (hôte qui ne répond pas) : un `icmp_seq` par seconde ?
- [ ] Une réponse qui arrive en retard (après le paquet suivant) est-elle quand même affichée ?

## Erreurs ICMP et `-v`
- [ ] `ping --ttl 1 8.8.8.8` : message `Time to live exceeded`
- [ ] Ligne d'erreur : format exact (`36 bytes from 192.168.1.1: Time to live exceeded` ?), nombre d'octets
- [ ] Textes exacts des erreurs `Destination ... Unreachable` (Net, Host, Protocol, Port...)
- [ ] Une erreur ICMP compte-t-elle dans les statistiques ? (on ne la compte pas comme reçue)
- [ ] `ping -v --ttl 1 8.8.8.8` : le dump de l'en-tête IP et ICMP
- [ ] Le programme continue après une erreur ICMP, il ne s'arrête pas

## Fin
- [ ] `valgrind ./ft_ping 8.8.8.8` puis Ctrl+C : aucune fuite
- [ ] `make`, `make re`, `make clean`, `make fclean` fonctionnent
- [ ] Supprimer ce fichier (ou le mettre dans `.gitignore`) avant le rendu
