#!/bin/sh
set -e
apk add --no-cache openssl >/dev/null 2>&1
cd /certs

# Re-sign nginx server certificate (same key) adding DNS:localhost,
# while keeping the reserved static IP SAN.
# Only nginx.crt changes; nginx.key is reused untouched.

cat > nginx_ext.cnf <<EOF
[v3_server]
subjectAltName = @alt_names

[alt_names]
DNS.1 = localhost
EOF

openssl req -new -key nginx.key -subj "/CN=nginx" -out nginx.csr
openssl x509 -req -in nginx.csr -CA ca.crt -CAkey ca.key -CAcreateserial -days 825 -sha256 -extfile nginx_ext.cnf -extensions v3_server -out nginx.crt

rm -f nginx.csr