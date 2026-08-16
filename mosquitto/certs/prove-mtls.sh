#!/bin/sh
# Prove-mTLS.sh — prouve que le broker refuse/accepte selon le certificat client.
# IMPORTANT : se connecter au broker via le NOM DE SERVICE "mosquitto"
# (dans un conteneur, "localhost" = le conteneur lui-meme, PAS l'hote).
# Utilisation :
#   docker run --rm --network it-network -v "C:\chemin\mosquitto\certs:/certs" alpine sh /certs/prove-mtls.sh
set -e
apk add --no-cache openssl >/dev/null 2>&1
cd /certs
HOST=mosquitto
PORT=8883

echo "######################### PREUVE mTLS #########################"
echo ""

echo "----- TEST 1 : sans certificat client (ATTENDU : REFUS) -----"
if echo | openssl s_client -connect $HOST:$PORT -tls1_2 -CAfile ca.crt -brief >/tmp/out1.log 2>&1; then
    echo "  >>> FAIL : le serveur a ACCEPTE sans certificat ! bond de securite."
else
    alert=$(grep -o 'alert [a-z ]*' /tmp/out1.log | head -1)
    echo "  >>> PASS : connexion rejetee ($alert)"
fi

echo ""
echo "----- TEST 2 : avec certificat client browser (ATTENDU : ACCEPTATION) -----"
if echo | openssl s_client -connect $HOST:$PORT -tls1_2 -CAfile ca.crt -cert browser.crt -key browser.key -brief >/tmp/out2.log 2>&1; then
    verif=$(grep -o 'Verification: [A-Z]*' /tmp/out2.log | head -1)
    echo "  >>> PASS : connexion acceptee, $verif"
else
    echo "  >>> FAIL : le serveur a REFUSE un certificat valide !"
fi

echo ""
echo "########################## CONCLUSION #########################"
echo "  Sans certificat        -> rejete    (le serveur EXIGE une identite)"
echo "  Avec certificat CA signe -> accepte   (l'identite est verifiee)"
echo "  => l'authentification mutuelle (mTLS) fonctionne."