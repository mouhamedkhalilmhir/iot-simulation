# Projet Simulation IIoT (Docodify)

Systeme de monitoring IIoT simulant 3 lignes de production avec detection independante des bonnes et mauvaises pieces, capteur DHT11 temps reel via ESP32, et affichage sur dashboard web, Grafana, et MQTT.

## Architecture

```
┌─────────────────────────────────────────────────────────────────────┐
│  Zone OT (Reseau Industriel)                                        │
│                                                                     │
│  Node-RED (Gateway IoT2050)                                         │
│    ├─ Ligne 1: pulse 1.5s + mauvaises pieces (15%)                  │
│    ├─ Ligne 2: pulse 2.5s + mauvaises pieces (10%)                  │
│    └─ Ligne 3: pulse 3.5s + mauvaises pieces (5%)                   │
│                                                                     │
│  ESP32-S3 + DHT11 ──publie JSON--> usine/sensor/dht11              │
└──────────────┬──────────────────────────────────────────────────────┘
               │ MQTT (port 1884, pas d'auth)
               ▼
┌─────────────────────────────────────────────────────────────────────┐
│  Frontiere OT/IT                                                     │
│  Mosquitto Broker                                                    │
│    ├─ Port 1884: OT (Node-RED + ESP32, pas d'auth)                  │
│    ├─ Port 1883: IT (Telegraf + Dashboard, auth requise)            │
│    └─ Port 9001: WebSockets                                         │
└──────────────┬──────────────────────────────────────────────────────┘
               │
               ▼
┌─────────────────────────────────────────────────────────────────────┐
│  Zone IT (Reseau Informatique)                                       │
│                                                                     │
│  Telegraf ──collecte MQTT──> InfluxDB ──Flux──> Grafana             │
│                                                                     │
│  Client Web ──WebSocket──> MQTT (temps reel)                        │
│    └─ Dashboard: gauges, graphiques, console log, capteur DHT11     │
└─────────────────────────────────────────────────────────────────────┘
```

## Installation et Lancement

**Prerequis:** Docker et Docker Compose installes.

### 1. Cloner le depot

```bash
git clone https://github.com/<votre-nom>/iiot-stage-simulation.git
cd iiot-stage-simulation
```

### 2. Demarrer les services

```bash
docker compose up -d
```

Premier lancement: quelques minutes pour telecharger les images.

### 3. Configurer les secrets (`.env`)

```bash
cp .env.example .env
```

Remplir les valeurs dans `.env` (aucun fichier committe ne contient de secret).

| Variable | Description | Valeur par defaut |
|----------|-------------|-------------------|
| `MQTT_USER` / `MQTT_PASSWORD` | Compte MQTT zone IT (Telegraf) | telegraf / telegraf_password |
| `MQTT_OT_USER` / `MQTT_OT_PASSWORD` | Compte MQTT zone OT (Node-RED) | nodered / nodered_password |
| `INFLUXDB_ORG` / `INFLUXDB_BUCKET` | Org / bucket InfluxDB | docodify / production_data |
| `INFLUXDB_TOKEN` | Token ecriture InfluxDB | my-super-secret-auth-token-for-telegraf |
| `SMTP_USER` / `SMTP_PASSWORD` | Gmail + mot de passe d'application | - |
| `SMTP_FROM_ADDRESS` / `ALERT_EMAIL` | Expediteur / destinataire des alertes | - |

### 4. Auto-demarrage Windows (optionnel)

Copier `start-project.ps1` vers le dossier de demarrage Windows, ou executer:

```powershell
Copy-Item "start-project.ps1" "$env:APPDATA\Microsoft\Windows\Start Menu\Programs\Startup\iiot-start.bat"
```

### 5. Acces aux interfaces

| Interface | URL | Utilisateur |
|-----------|-----|-------------|
| Grafana | http://localhost:3000 | admin / admin |
| Node-RED | http://localhost:1880 | - |
| Dashboard Web | Ouvrir `mqtt-web-client/login.html` | Identifiants MQTT |
| InfluxDB | http://localhost:8086 | admin / adminpassword |
| MQTT (IT) | localhost:1883 | telegraf |
| MQTT (OT) | localhost:1884 | aucun |
| MQTT (WebSocket) | localhost:9001 | - |

## MQTT - Arborescence et Donnees

| Topic | Source | Format | Description |
|-------|--------|--------|-------------|
| `usine/ligne1/taux_piece_min` | Node-RED | Float | Taux Ligne 1 (max 60 pcs/min) |
| `usine/ligne2/taux_piece_min` | Node-RED | Float | Taux Ligne 2 (max 30 pcs/min) |
| `usine/ligne3/taux_piece_min` | Node-RED | Float | Taux Ligne 3 (max 18 pcs/min) |
| `usine/ligneX/cumul` | Node-RED | Entier | Nombre total de pieces avant QC |
| `usine/ligneX/Bonnes` | Node-RED | Entier | Pieces bonnes (apres QC) |
| `usine/ligneX/Mauvaises` | Node-RED | Entier | Pieces defectueuses (apres QC) |
| `usine/ligneX/status` | Node-RED | JSON | Heartbeat en ligne |
| `usine/ligne1/alerte` | Node-RED | String | Signal d'alerte (`ALERT_ACTIVE`) - ligne en panne/baisse |
| `usine/machine/temperature` | Node-RED | Float | Temperature machine |
| `usine/sensor/dht11` | ESP32 | JSON | `{"temperature":24.5,"humidity":62.3}` |

### Simulation des 3 lignes

| Ligne | Taux max | Interval principal | Pertes | Interval mauvaises |
|-------|----------|-------------------|--------|-------------------|
| Ligne 1 | 60 pcs/min | 1.5s | 15% | 14.17s |
| Ligne 2 | 30 pcs/min | 2.5s | 10% | 31.5s |
| Ligne 3 | 18 pcs/min | 3.5s | 5% | 85.5s |

Formule: `Tb = Tg x (100 - loss) / loss` ou Tg = interval bonnes, Tb = interval mauvaises.

- **Cumul** = compteur total avant separation QC (inject independant)
- **Bonnes/Mauvaises** = apres separation QC (independantes du cumul)
- **Taux** = taux de production en temps reel

## Systeme d'alerte et notification email

### Simulation d'une panne (Node-RED)

- Toutes les **10 minutes**, Ligne 1 a **70% de chance** de passer en mode alerte
- Pendant l'alerte (**5 minutes**), le taux est force a 15-25 pcs/min au lieu du taux normal
- Node-RED publie `ALERT_ACTIVE` sur `usine/ligne1/alerte` pendant toute la duree de l'alerte

### Detection (Grafana)

Deux regles d'alerte provisionnees dans `grafana/provisioning/alerting/rules.yml`, evaluees toutes les **30s** :

| Regle | Condition (requete Flux) | Etat sans donnee |
|-------|--------------------------|------------------|
| `ligne-down-alert` | points `alerte` sur 45s **> 0** → alerte | OK (normal) |
| `shutdown-alert` | points `production` sur 2 min **< 10** → alerte | Alerting |

### Envoi par email

1. La regle passe en etat `FIRING`
2. La notification policy (`notification-policies.yml`) attend **30s** puis route vers le contact point `email-alerts`
3. Grafana se connecte a `smtp.gmail.com:587` (STARTTLS obligatoire) et envoie l'email a `$ALERT_EMAIL`
4. Quand l'alerte se resout, Grafana envoie un email de resolution

### Configuration email (`.env`)

| Variable | Description |
|----------|-------------|
| `SMTP_USER` | Compte Gmail expediteur |
| `SMTP_PASSWORD` | **Mot de passe d'application** Gmail (generer dans les reglages Google) |
| `SMTP_FROM_ADDRESS` | Adresse "De:" (doit etre le compte authentifie) |
| `ALERT_EMAIL` | Destinataire des alertes |

> **Mot de passe d'application Gmail** : Google Compte → Securite → Verification en 2 etapes → Mots de passe d'application. Le mot de passe genere (16 caracteres) doit etre ecrit **sans espaces**.

> **Ne jamais committer `.env`** (deja dans `.gitignore`).

## Capteur DHT11 (ESP32-S3)

### Branchement

| ESP32-S3 | DHT11 |
|----------|-------|
| 3.3V | VCC |
| GPIO4 | DATA |
| GND | GND |
| - | NC (pin 3) |

Résistance 4.7kΩ entre VCC et DATA.

### Code Arduino

Voir `esp32-sensor/dht11_publisher/dht11_publisher.ino`

Librairies requises:
- DHT sensor library (Adafruit)
- Adafruit Unified Sensor

Parametres de la board:
- Board: ESP32S3 Dev Module
- Flash Size: 8MB (OPI)
- USB CDC On Boot: Enabled

## Stack technique

| Composant | Role | Port |
|-----------|------|------|
| Node-RED | Simulation production | 1880 |
| Mosquitto | Broker MQTT | 1883, 1884, 9001 |
| Telegraf | Collecte MQTT -> InfluxDB | - |
| InfluxDB 2.7 | Base time-series | 8086 |
| Grafana | Dashboards | 3000 |
| ESP32-S3 + DHT11 | Capteur temperature/humidite | WiFi |
| Dashboard Web | Monitoring temps reel | navigateur |

## Fichiers du projet

```
iiot-stage-simulation/
├── docker-compose.yml          # Orchestration Docker
├── start-project.ps1           # Auto-demarrage Docker
├── .env.example                # Modele de configuration (committe)
├── .env                        # Secrets reels (NON versionne)
├── README.md                   # Ce fichier
│
├── mosquitto/
│   └── mosquitto.conf          # Configuration broker (3 listeners)
│
├── nodered/
│   └── flows.json              # Flows simulation 3 lignes + alertes
│
├── telegraf/
│   └── telegraf.conf           # Collecte MQTT -> InfluxDB
│
├── influxdb/
│   └── init-scripts/           # Scripts d'initialisation
│
├── grafana/
│   └── provisioning/
│       ├── alerting/
│       │   ├── rules.yml                  # 2 regles d'alerte
│       │   ├── notification-policies.yml  # Politique de notification
│       │   └── contact-points.yml         # Contact point email
│       ├── dashboards/
│       │   ├── dashboards.yml
│       │   └── production_dashboard.json  # 10 panneaux
│       └── datasources/
│           └── influxdb.yml
│
├── mqtt-web-client/
│   ├── login.html              # Page de connexion
│   ├── dashboard.html          # Dashboard temps reel
│   └── js/
│       ├── tailwind.js
│       ├── chart.min.js
│       └── mqtt.min.js
│
└── esp32-sensor/
    ├── SETUP.md                # Guide branchement
    └── dht11_publisher/
        └── dht11_publisher.ino # Code Arduino ESP32-S3
```

## Dashboards Grafana (10 panneaux)

1. Taux Ligne 1 (gauge)
2. Taux Ligne 2 (gauge)
3. Taux Ligne 3 (gauge)
4. Temperature Machine (gauge)
5. Historique production (graphique)
6. Cumul Ligne 1
7. Cumul Ligne 2
8. Cumul Ligne 3
9. Temperature DHT11 (gauge)
10. Humidite DHT11 (gauge)

## Design

Style ClickHouse: fond noir (#0a0a0a), accent jaune electrique (#faff69), police Inter, bordures sharp 8px, pas d'ombres, teintes sourdes.
