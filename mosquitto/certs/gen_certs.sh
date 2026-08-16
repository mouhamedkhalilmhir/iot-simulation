#!/bin/sh
set -e
apk add --no-cache openssl >/dev/null 2>&1
cd /certs

# =====================================================================
# Bootstrap complet de la PKI (à exécuter UNIQUEMENT sur une machine
# vierge, il régénère TOUT).
#
#   docker run --rm -v "C:\chemin\vers\mosquitto\certs:/certs" alpine sh /certs/gen_certs.sh
#
# Règle d'or : ca.key est le tampon privé de la CA — ne JAMAIS le
# commiter, ne JAMAIS le copier hors de cette machine.
# =====================================================================

# ---------- 1. CA ----------
openssl genrsa -out ca.key 2048
openssl req -x509 -new -nodes -key ca.key -sha256 -days 3650 \
  -subj "/C=FR/O=Docodify/CN=IIoT Simulation CA" \
  -out ca.crt

# ---------- 2. Broker (MQTTS 8883 / WSS 9001) ----------
openssl genrsa -out broker.key 2048
openssl req -new -key broker.key -subj "/CN=mosquitto-broker" -out /tmp/broker.csr
cat > /tmp/san.cnf <<EOF
[v3_req]
subjectAltName = @alt_names
[alt_names]
DNS.1 = localhost
DNS.2 = mosquitto
DNS.3 = broker
IP.1 = 127.0.0.1
EOF
openssl x509 -req -in /tmp/broker.csr -CA ca.crt -CAkey ca.key -CAcreateserial \
  -days 825 -sha256 -extfile /tmp/san.cnf -extensions v3_req -out broker.crt

# ---------- 3. Nginx (front HTTPS + mTLS) ----------
openssl genrsa -out nginx.key 2048
openssl req -new -key nginx.key -subj "/CN=nginx" -out /tmp/nginx.csr
cat > /tmp/nginx_ext.cnf <<EOF
[v3_server]
subjectAltName = @alt_names
[alt_names]
DNS.1 = localhost
EOF
openssl x509 -req -in /tmp/nginx.csr -CA ca.crt -CAkey ca.key -CAcreateserial \
  -days 825 -sha256 -extfile /tmp/nginx_ext.cnf -extensions v3_server -out nginx.crt

# ---------- 3b. InfluxDB (HTTPS interne 8086) ----------
openssl genrsa -out influxdb.key 2048
openssl req -new -key influxdb.key -subj "/CN=influxdb" -out /tmp/influxdb.csr
cat > /tmp/influxdb_ext.cnf <<EOF
[v3_server]
subjectAltName = @alt_names
[alt_names]
DNS.1 = influxdb
DNS.2 = localhost
IP.1 = 127.0.0.1
EOF
openssl x509 -req -in /tmp/influxdb.csr -CA ca.crt -CAkey ca.key -CAcreateserial \
  -days 825 -sha256 -extfile /tmp/influxdb_ext.cnf -extensions v3_server -out influxdb.crt
chmod 644 influxdb.key

# ---------- 4. Certificats clients (clientAuth) ----------
printf "[v3_client]\nextendedKeyUsage = clientAuth\nkeyUsage = digitalSignature\n" > /tmp/client_ext.cnf
for name in telegraf nodered browser khalil; do
  openssl genrsa -out "$name.key" 2048
  openssl req -new -key "$name.key" -subj "/CN=$name" -out "/tmp/$name.csr"
  openssl x509 -req -in "/tmp/$name.csr" -CA ca.crt -CAkey ca.key -CAcreateserial \
    -days 825 -sha256 -extfile /tmp/client_ext.cnf -extensions v3_client -out "$name.crt"
done

# Paquets navigation (certificat + clé privée + CA) — à importer dans Windows
openssl pkcs12 -export -out browser.p12 -inkey browser.key -in browser.crt -certfile ca.crt -passout pass:browserp12pass
openssl pkcs12 -export -out khalil.p12 -inkey khalil.key -in khalil.crt -certfile ca.crt -passout pass:khalil-p12pass

# ---------- Nettoyage ----------
rm -f /tmp/broker.csr /tmp/nginx.csr /tmp/telegraf.csr /tmp/nodered.csr /tmp/browser.csr /tmp/khalil.csr /tmp/influxdb.csr
rm -f /tmp/san.cnf /tmp/nginx_ext.cnf /tmp/client_ext.cnf /tmp/influxdb_ext.cnf

echo "DONE - PKI generee. ca.key est un SECRET, ne jamais le partager."
ls -la /certs