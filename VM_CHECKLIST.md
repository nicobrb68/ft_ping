# À vérifier dans la VM

Le but : comparer `ft_ping` avec le vrai `ping` d'inetutils, au caractère près.
Pour chaque test, lancer les deux commandes et comparer la sortie et le code de sortie (`echo $?`).

## Mise en place
- [x] Installer : `apt install build-essential valgrind inetutils-ping`
- [x] `ping -V` : Debian 13 fournit inetutils **2.6** (le sujet demande la 2.0)
- [ ] À la fin : compiler inetutils-2.0 depuis les sources GNU dans la VM (sans l'installer)
      et refaire les comparaisons avec son binaire `ping/ping`, pour repérer les écarts 2.0 / 2.6
- [x] Tout tester **en root** (le raw socket en a besoin)

## Parsing des arguments
- [x] `ping '-?'` : texte d'aide exact copié dans `src/parse.c` (avec `Usage: ft_ping`)
- [x] `ping` : message `missing host operand` et code de sortie 64 (identique)
- [x] `ping -x 8.8.8.8` : message `invalid option -- 'x'` et code 64 (identique)
- [x] `ping --foo 8.8.8.8` : message `unrecognized option '--foo'` et code 64 (identique)
- [x] Ligne `Try ...` : guillemets droits `'ping --help'` (identique)
- [x] Début des messages d'erreur : le nom du programme (`ping:` pour ping, donc `ft_ping:` pour nous)

## Résolution DNS
- [x] `ping nexistepas.xyz` : message `unknown host` et code 1 (identique)

## Socket
- [ ] Lancer `ping 8.8.8.8` sans être root : noter le message d'erreur exact (on a mis `ft_ping: socket: ...`)
- [x] En root, vérifier que `ft_ping` utilise bien le `SOCK_RAW` (et pas le `SOCK_DGRAM` de secours)

## Envoi
- [ ] Message exact quand l'envoi échoue (on a mis `ft_ping: sending packet: ...`).
      Pour provoquer l'erreur : couper le réseau de la VM pendant que ping tourne

## Affichage
- [x] Ligne d'en-tête : `PING google.com (x.x.x.x): 56 data bytes`
- [x] Ligne d'en-tête avec `-v` : `, id 0x0940 = 2368` (identique)
- [x] Ligne de réponse : `64 bytes from x.x.x.x: icmp_seq=0 ttl=117 time=12.345 ms`
- [x] Statistiques après Ctrl+C (lignes `---`, perte en %, min/avg/max/stddev)
- [x] Après Ctrl+C : `^C--- host ping statistics ---` sur la même ligne (vérifié, identique)
- [x] Hôte qui ne répond pas : statistiques avec 100 % de perte (identique)
- [x] Code de sortie après Ctrl+C : 0 avec au moins une réponse, 1 sans aucune réponse (corrigé dans `main.c`)

## Rythme d'envoi
- [x] ~~Un tour de boucle durait 2 s quand l'hôte ne répond pas~~ : corrigé, un envoi par seconde
      (`wait_replies` dans `main.c`). Reste une petite dérive de ~10-20 ms par seconde.
- [x] `ping 10.255.255.1` : 4 paquets en 3,5 s des deux côtés, même affichage (identique)
- [ ] Une réponse qui arrive en retard (après le paquet suivant) est-elle quand même affichée ?

## Erreurs ICMP et `-v`
- [x] `ping --ttl 1 8.8.8.8` : message `Time to live exceeded` (le NAT VirtualBox renvoie l'erreur depuis 10.0.2.2)
- [x] Ligne d'erreur du vrai ping : `92 bytes from 10.0.2.2: Time to live exceeded` (8 + 20 + 64)
- [x] Même ligne avec ft_ping : `92 bytes from 10.0.2.2: Time to live exceeded` (identique)
- [ ] Textes exacts des erreurs `Destination ... Unreachable` (Net, Host, Protocol, Port...)
- [x] Une erreur ICMP compte-t-elle dans les statistiques ? (on ne la compte pas comme reçue)
- [ ] `ping -v --ttl 1 8.8.8.8` : le dump de l'en-tête IP et ICMP
- [x] Le programme continue après une erreur ICMP, il ne s'arrête pas
- [x] `--ttl=0`, `--ttl=300`, `--ttl=abc`, `--ttl=12a` : messages du vrai ping identiques au code (exit 1)
- [x] Les mêmes avec ft_ping : identiques (messages + exit)
- [x] `--ttl` sans valeur : message du vrai ping identique au code (exit 64)
- [x] `--ttl 64 8.8.8.8` et `--ttl=64 8.8.8.8` marchent tous les deux

## Fin
- [ ] `valgrind ./ft_ping 8.8.8.8` puis Ctrl+C : aucune fuite
- [ ] `make`, `make re`, `make clean`, `make fclean` fonctionnent
- [ ] Supprimer ce fichier (ou le mettre dans `.gitignore`) avant le rendu
