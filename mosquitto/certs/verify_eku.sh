#!/bin/sh
for c in telegraf nodered browser; do
  echo "== $c =="
  openssl x509 -in /certs/$c.crt -noout -purpose | head -2
  echo ""
done
