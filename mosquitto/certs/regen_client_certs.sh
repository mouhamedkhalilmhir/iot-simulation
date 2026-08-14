#!/bin/sh
set -e
apk add --no-cache openssl >/dev/null 2>&1
cd /certs

printf "[v3_client]\nextendedKeyUsage = clientAuth\nkeyUsage = digitalSignature\n" > client_ext.cnf

openssl req -new -key telegraf.key -subj "/CN=telegraf" -out telegraf.csr
openssl req -new -key nodered.key -subj "/CN=nodered" -out nodered.csr
openssl req -new -key browser.key -subj "/CN=browser" -out browser.csr

openssl x509 -req -in telegraf.csr -CA ca.crt -CAkey ca.key -CAcreateserial -days 825 -sha256 -extfile client_ext.cnf -extensions v3_client -out telegraf.crt
openssl x509 -req -in nodered.csr -CA ca.crt -CAkey ca.key -CAcreateserial -days 825 -sha256 -extfile client_ext.cnf -extensions v3_client -out nodered.crt
openssl x509 -req -in browser.csr -CA ca.crt -CAkey ca.key -CAcreateserial -days 825 -sha256 -extfile client_ext.cnf -extensions v3_client -out browser.crt

openssl pkcs12 -export -out browser.p12 -inkey browser.key -in browser.crt -certfile ca.crt -passout pass:browserp12pass

rm -f telegraf.csr nodered.csr browser.csr client_ext.cnf
