#!/bin/sh
set -e
apk add --no-cache openssl >/dev/null 2>&1
cd /certs

# Personal admin client certificate, signed by the SAME IIoT Simulation CA.
NAME=khalil

printf "[v3_client]\nextendedKeyUsage = clientAuth\nkeyUsage = digitalSignature\n" > client_ext.cnf

openssl genrsa -out "$NAME.key" 2048
openssl req -new -key "$NAME.key" -subj "/CN=$NAME" -out "$NAME.csr"
openssl x509 -req -in "$NAME.csr" -CA ca.crt -CAkey ca.key -CAcreateserial -days 825 -sha256 -extfile client_ext.cnf -extensions v3_client -out "$NAME.crt"
openssl pkcs12 -export -out "$NAME.p12" -inkey "$NAME.key" -in "$NAME.crt" -certfile ca.crt -passout pass:"$NAME-p12pass"

rm -f "$NAME.csr" client_ext.cnf