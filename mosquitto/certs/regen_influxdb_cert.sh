#!/bin/sh
set -e
apk add --no-cache openssl >/dev/null 2>&1
cd /certs

# Certificat serveur InfluxDB (HTTPS sur la liaison Telegraf/Grafana -> InfluxDB)
# InfluxDB ecoute en interne sous le nom "influxdb", d'ou le SAN.

cat > influxdb_ext.cnf <<EOF
[v3_server]
subjectAltName = @alt_names

[alt_names]
DNS.1 = influxdb
DNS.2 = localhost
IP.1 = 127.0.0.1
EOF

openssl genrsa -out influxdb.key 2048
openssl req -new -key influxdb.key -subj "/CN=influxdb" -out influxdb.csr
openssl x509 -req -in influxdb.csr -CA ca.crt -CAkey ca.key -CAcreateserial -days 825 -sha256 -extfile influxdb_ext.cnf -extensions v3_server -out influxdb.crt

rm -f influxdb.csr influxdb_ext.cnf

echo "DONE - influxdb.crt / influxdb.key generes."
ls -la /certs/influxdb.*