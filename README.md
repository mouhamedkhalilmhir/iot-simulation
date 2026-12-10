# Projet Simulation IIoT — Docodify

Plateforme de supervision d'une usine simulée : 3 lignes de production émises par Node-RED, un capteur DHT11 temps réel (ESP32-S3), un broker Mosquitto **chiffré + authentifié par certificats (mTLS)**, une chaîne Telegraf → InfluxDB → Grafana, et un dashboard web en temps réel servi via nginx.

Ce guide permet d'installer le projet sur une machine vierge, pas à pas.

---

## 1. Prérequis

| Outil | Rôle |
|-------|------|
| Windows 10/11 | OS supporté (PowerShell requis) |
| Docker Desktop | Exécution des conteneurs |
| Git | Clonage du dépôt |
| Chrome | Le navigateur doit fournir un **certificat client** (mTLS) |

Vérification rapide :

```powershell
docker --version
git --version
```

---

## 2. Cloner le dépôt

```powershell
git clone <URL-DU-REPO>
cd iot-simulation
```

---

## 3. Créer la configuration `.env`

Aucun secret n'est versionné. On part du modèle :

```powershell
Copy-Item .env.example .env
```

Variables importantes à personnaliser (le reste garde les valeurs par défaut) :

| Variable | Description | Défaut |
|----------|-------------|--------|
| `MQTT_USER` / `MQTT_PASSWORD` | Compte MQTT zone IT (Telegraf) | telegraf / telegraf_password |
| `MQTT_OT_USER` / `MQTT_OT_PASSWORD` | Compte MQTT zone OT (Node-RED) | nodered / nodered_password |
| `INFLUXDB_TOKEN` | Jeton d'écriture InfluxDB | my-super-secret-auth-token-for-telegraf |
| `SMTP_USER` / `SMTP_PASSWORD` | Alertes email Gmail (mot de passe d'application) | — |

> ⚠️ **Ne jamais commiter `.env`** (déjà exclu par `.gitignore`).

---

## 4. Générer la PKI (CA + certificats)

Tout ce qui est chiffré repose sur **une seule CA privée**. Rien de sensible n'est versionné :
`git add` ignore `mosquitto/certs/*` (seuls les scripts `.sh` sont conservés).

Génération sur un poste vierge (docker serve à exécuter openssl, absent de Windows) :

```powershell
docker run --rm -v "C:\chemin\vers\iot-simulation\mosquitto\certs:/certs" alpine sh /certs/gen_certs.sh
```

Ce script crée tout : la CA, le certificat serveur broker, le certificat nginx, le certificat InfluxDB (HTTPS interne), et 4 certificats clients (`telegraf`, `nodered`, `browser`, `khalil`) + les fichiers `.p12`.

> 🔑 **`ca.key` est le tampon secret de la CA : il reste sur la machine, il n'est JAMAIS committé ni partagé.** Celui qui le possède peut signer n'importe quelle identité.

Fichiers produits dans `mosquitto/certs/` :

| Fichier | Rôle | Sensibilité |
|---------|------|-------------|
| `ca.crt` / `ca.key` | Autorité de certification (racine de confiance) | 🔴 ca.key = SECRET |
| `broker.crt` / `broker.key` | Certificat serveur Mosquitto (8883 / 9001) | clé privée |
| `nginx.crt` / `nginx.key` | Certificat serveur nginx (3443 / 3444 / 8443) | clé privée |
| `influxdb.crt` / `influxdb.key` | Certificat serveur InfluxDB (HTTPS interne 8086) | clé privée |
| `browser.crt/.key/.p12` | Identité du navigateur | clé privée |
| `khalil.crt/.key/.p12` | Identité personnelle de l'admin | clé privée |
| `telegraf.*`, `nodered.*` | Identités machines Telegraf / Node-RED | clé privée |

> ⚠️ **Après toute génération de PKI**, Grafana doit connaître la nouvelle CA (le datasource l'embarque en dur). Exécute :
> ```powershell
> docker run --rm -v "C:\chemin\vers\iot-simulation:/project" alpine sh /project/mosquitto/certs/sync_grafana_ca.sh
> ```
> Puis `docker compose restart grafana`.

---

## 5. Faire confiance à la CA et importer les certificats dans Windows

Le navigateur doit **reconnaître la CA** (pour valider les serveurs) et **posséder un certificat client** (pour s'authentifier).

### 5.1 Installer la CA dans les racines de confiance

```powershell
certutil -user -addstore Root "mosquitto\certs\ca.crt"
```

### 5.2 Importer les certificats clients

```powershell
certutil -user -p browserp12pass -importPFX my "mosquitto\certs\browser.p12"
certutil -user -p khalil-p12pass -importPFX my "mosquitto\certs\khalil.p12"
```

### 5.3 Redémarrer Chrome complètement

Chrome prend un **instantané du magasin de certificats au démarrage**. Fermer **toutes** les fenêtres Chrome puis rouvrir :

```powershell
Get-Process chrome -ErrorAction SilentlyContinue | Stop-Process -Force
```

---

## 6. Démarrer la plateforme

```powershell
docker compose up -d
```

Au premier lancement :
- les images sont téléchargées (quelques minutes) ;
- Mosquitto génère automatiquement son fichier `pwfile` avec les comptes `telegraf` et `nodered` ;
- Telegraf (9 connecteurs MQTT) et Node-RED se connectent en **mTLS** sur `8883`.

Vérification :

```powershell
docker compose ps
```

---

## 7. Accès aux interfaces

| Interface | URL | Authentification |
|-----------|-----|------------------|
| **Dashboard web (temps réel)** | `https://localhost:3444/login.html` | certificat client + `telegraf`/`telegraf_password` |
| **Grafana** | `https://localhost:3443` | certificat client + `admin`/`admin` |
| **InfluxDB** | `https://localhost:8443` | certificat client + `admin`/`adminpassword` |
| Node-RED (flows) | `http://localhost:1880` | — |
| MQTT zone IT | `localhost:1883` | `telegraf`/`telegraf_password` |
| MQTT zone OT | `localhost:1884` (anonyme) | — |
| MQTT TLS (machines) | `localhost:8883` | certificat + identifiants |
| MQTT WebSocket (dashboard) | `wss://localhost:9001` | certificat + identifiants |

> **Dashboard / Grafana / InfluxDB passent d'abord par nginx** (ports 3444/3443/8443), qui exige un certificat client. Le dashboard se connecte ensuite en direct à Mosquitto sur `wss://localhost:9001`.

---

## 8. Sécurité en un coup d'œil

- **Une seule CA** = une seule racine de confiance pour tout l'environnement.
- **mTLS** : les machines (Telegraf, Node-RED, navigateur) s'authentifient par certificat **et** par identifiants (`pwfile`) — double identité.
- `require_certificate true` sur le listener `8883` : sans certificat signé par la CA → connexion coupée. (Le websocket `9001` reste chiffré TLS + login/password, sans certificat client — limitation Chromium.)
- **ACL** (`mosquitto/aclfile`) : chaque identité ne voit que ses topics.
- **nginx** = checkpoint mTLS devant Grafana/InfluxDB/dashboard (qui ne savent pas vérifier les certificats clients).
- **HTTPS interne** : le lien Telegraf → InfluxDB et Grafana → InfluxDB passe par `https://influxdb:8086` (certificat `influxdb.crt` signé par la CA). Authentifié par token, transport chiffré.
- 🔴 **`ca.key` ne doit jamais être committé, partagé ou copié hors de la machine hôte.**

---

## 9. Dépannage rapide

| Symptôme | Cause probable | Action |
|----------|----------------|--------|
| `No required SSL certificate was sent` | Pas de certificat client | Importer le `.p12` + CA dans Windows, redémarrer Chrome |
| Le dashboard reste « Deconnecte » | Chrome a un ancien instantané du magasin | `Get-Process chrome … Stop-Process -Force` puis relancer |
| `unexpected eof while reading` dans Mosquitto | Le client a coupé la poignée de main TLS | Vérifier CA + certificat client côté navigateur |
| `docker logs` illisible | Logs Mosquitto mélangés | `docker logs mosquitto-broker --since 30s` |
| openssl introuvable sur Windows | openssl n'existe pas nativement | Lancer openssl via `docker run --rm alpine …` |

---

## 10. Thèmes MQTT

| Topic | Source | Format |
|-------|--------|--------|
| `usine/ligne{1..3}/taux_piece_min` | Node-RED | Float (pcs/min) |
| `usine/ligne{1..3}/cumul` | Node-RED | Entier (pièces avant QC) |
| `usine/ligne{1..3}/Bonnes` | Node-RED | Entier (pièces bonnes) |
| `usine/ligne{1..3}/Mauvaises` | Node-RED | Entier (pièces défectueuses) |
| `usine/ligne{1..3}/status` | Node-RED | JSON (heartbeat) |
| `usine/ligne1/alerte` | Node-RED | `ALERT_ACTIVE` / `ALERT_START` |
| `usine/machine/temperature` | Node-RED | Float (température machine) |
| `usine/sensor/dht11` | ESP32 virtuel (Node-RED, simulé) | `{"temperature":24.5,"humidity":62.3}` |
| `usine/machine/energie` | ESP32 virtuel (Node-RED, simulé) | `{"voltage":5.02,"current_mA":120.4,"power_mW":604.1,"current_peak_mA":410.0,"simulated":true}` |
| `usine/ligne1/commande` | Dashboard web (compte `telegraf`) | `open` / `close` / `0`..`180` — seul ce compte peut écrire (ACL ; `nodered` est bloqué par `topic deny`) |
| `usine/ligne1/servo/etat` | ESP32 virtuel (servo simulé) | `{"angle":90,"state":"open"}` (retenu) |

---

## 11. Architecture

```
 Zone OT                        Frontière                     Zone IT
───────────────────            ──────────────────           ──────────────────
 Node-RED ─ 1884 ─┐            Mosquitto                    Telegraf ──► InfluxDB ──► Grafana
 ESP32/DHT11 ─1884┤            ├ 1884 (OT, anonyme)                (mTLS 8883)         │
 (WiFi)           └──►         ├ 1883 (IT, user/pass)                                 ▼
                               ├ 8883 (mTLS: cert+user/pass)                 nginx HTTPS + mTLS
                               └ 9001 (WSS TLS + user/pass: dashboard)                         │
                                                                        ┌────────────┴───────────┐
                                                                        ▼                      ▼
                                                               Dashboard web          Grafana / InfluxDB
                                                               :3444                  :3443 / :8443
```

---

## 12. Contenu du dépôt

```
iot-simulation/
├── docker-compose.yml     # Orchestration (5 conteneurs + nginx-proxy)
├── .env.example           # Modèle de configuration
├── start-project.ps1      # Démarrage automatique (au boot Windows)
├── README.md              # Ce guide
├── nginx/nginx.conf       # Reverse-proxy mTLS (3443, 3444, 8443)
├── mosquitto/
│   ├── mosquitto.conf     # 4 listeners + ACL
│   ├── aclfile            # Droits par identité
│   └── certs/*.sh         # Scripts PKI (gen, regen, verify)
├── nodered/flows.json     # Simulation 3 lignes + alertes + ESP32 virtuel
├── demo/                  # Démo interactive, vidéo du pipeline, présentation
├── telegraf/telegraf.conf # 9 connecteurs MQTT → InfluxDB (mTLS)
├── influxdb/              # Init + données
├── grafana/               # Provisioning (dashboards, alerting, datasources)
├── mqtt-web-client/       # Dashboard web (login + dashboard)
└── esp32-sensor/          # Code ESP32-S3 : DHT11 + INA219/servo SG90
```

---

## 13. Alertes e-mail (SMTP)

Règles provisionnées dans `grafana/provisioning/alerting/rules.yml`, évaluées toutes les 30 s :

| Règle | Condition | Gravité |
|-------|-----------|---------|
| Système arrêté | moins de 10 mesures `production` en 2 min | critique |
| Ligne en panne ou en baisse | alerte de production reçue | critique |
| Surchauffe atelier | `temperature` > 35 °C | avertissement |
| Surintensité servo | `current_peak_mA` > 600 mA | avertissement |

Le destinataire est défini par `ALERT_EMAIL`. Politique d'envoi : `notification-policies.yml` (regroupement 30 s, rappel toutes les 4 h).

### Configurer Gmail (obligatoire pour recevoir les e-mails)

1. Sur le compte Google expéditeur, activer la **validation en deux étapes**.
2. Créer un **mot de passe d'application** : <https://myaccount.google.com/apppasswords>.
3. Dans `.env` (jamais committé) :
   ```
   SMTP_USER=adresse@gmail.com
   SMTP_PASSWORD=xxxxxxxxxxxxxxxx
   SMTP_FROM_ADDRESS=adresse@gmail.com
   ALERT_EMAIL=destinataire@example.com
   ```
4. Recréer Grafana : `docker compose up -d grafana` (un simple `restart` ne relit pas `.env`).

Sans mot de passe d'application, les règles se déclenchent mais Gmail refuse l'envoi (`535 Username and Password not accepted` dans `docker logs grafana-dashboard`).

### Tester une alerte

Dans Node-RED (<http://localhost:1880>), groupe **ESP32 virtuel** en bas du flow, cliquer sur **Demo : surchauffe** ou **Demo : surintensite** (effet pendant 90 s).

---

## 14. Capteurs simulés (ESP32 virtuel)

Les capteurs physiques n'étant pas opérationnels, le groupe **ESP32 virtuel** (en bas du flow Node-RED) génère les valeurs :
température et humidité, tension/courant/puissance, et la position d'une vanne qui répond à `usine/ligne1/commande`.

- Il se connecte sur le port OT `1884` en anonyme, avec les mêmes droits que la vraie carte.
- Les messages d'énergie portent `"simulated": true`. Ces valeurs **ne sont pas des mesures**.
- Si la vraie carte est utilisée en application complète (`TEST_MODE 0`), désactiver le groupe virtuel pour éviter les doublons.

### Carte ESP32-S3 (optionnel)

Code modulaire et modes de test : [esp32-sensor/ina219_servo/SETUP.md](esp32-sensor/ina219_servo/SETUP.md).

| Élément | Broche |
|---------|--------|
| Servo SG90 (signal) | GPIO5 |
| Capteur IR (OUT) | GPIO6 |
| INA219 SDA / SCL | GPIO8 / GPIO9 |

État constaté : WiFi, MQTT et commandes vérifiés ; INA219 non détecté sur le bus I2C ; capteur IR et mouvement du servo non validés.

> L'ESP32 ne se connecte qu'en **2,4 GHz**. Dans `secrets.h`, `MQTT_SERVER` doit être l'IP actuelle du PC.
> Un service Mosquitto installé sous Windows occupe `localhost:1883` : tester avec l'IP locale du PC.

---

## 15. Démonstration et présentation

> Seul `demo/demo.html` est versionné : la présentation et les vidéos sont fournies à part.

| Fichier | Contenu |
|---------|---------|
| `demo/demo.html` | Démo interactive des 4 piliers (hors ligne, simulée) |
| `demo/Presentation-IIoT.pptx` | Présentation courte : zoom sur chaque composant et ses broches (garder `demo.html` dans le même dossier) |
| `demo/demo-narree.mp4` | Démonstration commentée en français |
| `demo/pipeline-complet.mp4` | Vidéo du pipeline complet |
