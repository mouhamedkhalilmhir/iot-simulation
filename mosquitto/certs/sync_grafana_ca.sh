#!/bin/sh
# sync_grafana_ca.sh — injecte la CA actuelle dans le datasource InfluxDB de Grafana.
# À exécuter APRÈS chaque génération/régénération de la PKI, sinon Grafana
# ne pourra pas vérifier le certificat TLS d'InfluxDB (CA différente).
# Usage :
#   docker run --rm -v "C:\chemin\vers\iiot-stage-simulation:/project" alpine sh /project/mosquitto/certs/sync_grafana_ca.sh
set -e
cd /project
YAML=grafana/provisioning/datasources/influxdb.yml

# Extrait les 2 lignes "-----BEGIN/END-----" et tout ce qu'il y a entre.
awk '/-----BEGIN CERTIFICATE-----/{p=1} p{print "        " $0} /-----END CERTIFICATE-----/{p=0}' mosquitto/certs/ca.crt > /tmp/ca_block.txt

# Remplace le bloc tlsCACert existant (de "tlsCACert: |" jusqu'à la ligne END CERTIFICATE incluse).
awk -v ca="$(cat /tmp/ca_block.txt)" '
  /^[[:space:]]*tlsCACert:/ { print "      tlsCACert: |"; print ca; skip=1; next }
  /-----END CERTIFICATE-----/ && skip { skip=0; next }
  !skip { print }
' "$YAML" > "$YAML.new" && mv "$YAML.new" "$YAML"

echo "OK - CA injectee dans $YAML"