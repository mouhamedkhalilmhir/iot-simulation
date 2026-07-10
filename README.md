# Projet Simulation IIoT (Docodify)

Bienvenue dans l'environnement de simulation IIoT de Docodify Technologies. Ce projet fournit une architecture complète modélisant le flux de données d'une usine, de la machine (OT) jusqu'au tableau de bord (IT).

## 🏗️ Architecture

```mermaid
graph LR
    subgraph "Zone OT (Réseau Industriel)"
        NR[Node-RED<br>Gateway IoT2050]
    end

    subgraph "Frontière OT / IT"
        MQ[Mosquitto<br>Broker MQTT]
    end

    subgraph "Zone IT (Réseau Informatique)"
        TEL[Telegraf<br>Collecteur]
        INFLUX[(InfluxDB<br>Base Timeseries)]
        GRAF[Grafana<br>Supervision]
        WEB[Client Web<br>HTML/JS]
    end

    NR -- Publie (MQTT) --> MQ
    TEL -- S'abonne (MQTT) --> MQ
    TEL -- Écrit (HTTP API) --> INFLUX
    GRAF -- Lit (Flux) --> INFLUX
    WEB -- S'abonne (WS) --> MQ
```

## 🚀 Installation & Lancement

**Prérequis :** Docker et Docker Compose installés sur votre machine.

1. **Forker puis Cloner le dépôt :**
   Ce dépôt est en lecture seule pour les stagiaires. Rendez-vous sur GitHub et cliquez sur **"Fork"** pour créer votre propre copie dans votre espace.
   Ensuite, clonez **votre fork** sur votre machine :
   ```bash
   git clone https://github.com/<votre-nom-utilisateur>/iiot-stage-simulation.git
   cd iiot-stage-simulation
   ```

2. **Configuration (optionnel) :**
   Un fichier `.env.example` est fourni. Les variables par défaut sont suffisantes pour l'environnement de développement.

3. **Démarrer les services :**
   ```bash
   docker compose up -d
   ```
   *(La première exécution peut prendre quelques minutes le temps de télécharger les images)*

4. **Accès aux interfaces :**
   - **Grafana :** [http://localhost:3000](http://localhost:3000) (User: `admin`, Pass: `admin` par défaut)
   - **Node-RED :** [http://localhost:1880](http://localhost:1880)
   - **Client Web MQTT :** Ouvrez le fichier `mqtt-web-client/index.html` dans votre navigateur.

## 📡 Convention MQTT & Données

Les données publiées par la zone OT respectent l'arborescence suivante :

| Topic | Description | Format |
|---|---|---|
| `usine/ligneX/taux_piece_min` | Taux de production par minute (Ligne X=1,2,3) | Numérique (Float) |
| `usine/ligneX/status` | Statut de la ligne (Heartbeat toutes les 10s) | JSON (`{"status":"online"}`) |

Telegraf stocke ces valeurs dans **InfluxDB** (Bucket `production_data`, Measurement `production`, Tag `ligne=ligneX`, Field `value`).

## 🎓 Guide du Stagiaire

- Lisez attentivement les documents dans le dossier `docs/` (`sujet-de-stage.md`, `calendrier.md`).
- **Travaillez exclusivement sur votre Fork.** Ne tentez pas de pousser directement sur le dépôt d'entreprise.
- Créez des branches pour vos fonctionnalités avant de coder (`git checkout -b feature/ma-fonctionnalite`).
- Documentez vos futurs ajouts ci-dessous.

---
*Fin du document.*
