# À vérifier dans la VM

Le but : comparer `ft_ping` avec le vrai `ping` d'inetutils, au caractère près.
Pour chaque test, lancer les deux commandes et comparer la sortie et le code de sortie (`echo $?`).

## Mise en place
- [x] Installer : `apt install build-essential valgrind inetutils-ping`
- [x] `ping -V` : Debian 13 fournit inetutils **2.6** (le sujet demande la 2.0)
- [x] inetutils-2.0 compilé dans /root/inetutils-2.0 (ping/ping) : -?, erreurs d'options, unknown host,
      --ttl, -v, erreurs ICMP + dump identiques à ft_ping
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
- [x] Sans root, le vrai ping marche quand même (ttl=112) : pas de message d'erreur à copier
- [x] Sans root, ft_ping passe en SOCK_DGRAM et affiche ttl=0 : normal, le vrai ping est setuid root
      (`-rwsr-xr-x`). Avec `chmod u+s`, ft_ping affiche aussi ttl=112 : différence de droits, pas de code
- [x] En root, vérifier que `ft_ping` utilise bien le `SOCK_RAW` (et pas le `SOCK_DGRAM` de secours)

## Envoi
- [x] Envoi raté : sources 2.0 (ping.c:520) `error (EXIT_FAILURE, errno, "sending packet")`
      -> message + exit 1 tout de suite, sans stats. ft_ping corrigé pareil
- [x] `ping 255.255.255.255` : inetutils active SO_BROADCAST, envoie et reçoit `Destination Net Unreachable`
      (ft_ping disait `Permission denied` : corrigé dans socket.c)
- [x] `ft_ping 255.255.255.255` : identique (`Destination Net Unreachable`)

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
- [x] Réponse en retard : sources 2.0, affichée normalement (on écoute en continu : pareil)
- [x] Réponses en double : sources 2.0 (libping.c), ` (DUP!)`, comptées à part, `+N duplicates, ` dans les stats.
      Codé pareil (tableau `seen`). Pas provocable avec le NAT VirtualBox
- [ ] Écart-type : copie de `nsqrt` (variance < 0.0005 -> 0.000). Comparer 2.0 et ft_ping sur `127.0.0.1`
      (temps très réguliers -> stddev 0.000 des deux côtés ?)

## Erreurs ICMP et `-v`
- [x] `ping --ttl 1 8.8.8.8` : message `Time to live exceeded` (le NAT VirtualBox renvoie l'erreur depuis 10.0.2.2)
- [x] Ligne d'erreur du vrai ping : `92 bytes from 10.0.2.2: Time to live exceeded` (8 + 20 + 64)
- [x] Même ligne avec ft_ping : `92 bytes from 10.0.2.2: Time to live exceeded` (identique)
- [x] Textes des erreurs : copiés du tableau de ping_echo.c (2.0), + `Dest Unreachable, Unknown Code: N`
- [x] Une erreur ICMP compte-t-elle dans les statistiques ? (on ne la compte pas comme reçue)
- [x] `ping -v --ttl 1 8.8.8.8` : le dump de l'en-tête IP et ICMP (identique avec ft_ping)
- [x] Le programme continue après une erreur ICMP, il ne s'arrête pas
- [x] `--ttl=0`, `--ttl=300`, `--ttl=abc`, `--ttl=12a` : messages du vrai ping identiques au code (exit 1)
- [x] Les mêmes avec ft_ping : identiques (messages + exit)
- [x] `--ttl` sans valeur : message du vrai ping identique au code (exit 64)
- [x] `--ttl 64 8.8.8.8` et `--ttl=64 8.8.8.8` marchent tous les deux

## Fin
- [x] `valgrind ./ft_ping 8.8.8.8` puis Ctrl+C : aucune fuite, 0 erreur (enlever le setcap avant, sinon refus)
- [x] `make`, `make re`, `make clean`, `make fclean` fonctionnent (pas de relink)
- [ ] Supprimer ce fichier (ou le mettre dans `.gitignore`) avant le rendu
